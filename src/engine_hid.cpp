#include "engine_hid.hpp"

#include <algorithm>
#include <cerrno>
#include <cstdio>
#include <cstring>
#include <dirent.h>
#include <fcntl.h>
#include <linux/usb/ch9.h>
#include <linux/usbdevice_fs.h>
#include <memory>
#include <poll.h>
#include <string>
#include <sys/ioctl.h>
#include <unistd.h>
#include <vector>

namespace {

struct HidDevice {
    std::string path;
    int fd = -1;
    int iface = 0;
    uint8_t ep_in = 0;
    uint16_t max_pkt = 8;
    bool is_mouse = false;
    bool is_kbd = false;
    uint8_t prev_buttons = 0;
    uint8_t prev_keys[6] = {};
    uint8_t buf[64] = {};
    usbdevfs_urb urb = {};
    bool urb_pending = false;
};

static bool parse_hid_interfaces(const uint8_t* desc, ssize_t len,
                                 std::vector<HidDevice>& out, const std::string& dev_path) {
    // Skip device descriptor (18 bytes) and walk configuration descriptor(s)
    ssize_t pos = 0;
    int cur_iface = -1;
    uint8_t cur_proto = 0;
    bool cur_is_hid = false;
    bool found_ep_for_cur = false;

    while (pos + 2 <= len) {
        uint8_t blen = desc[pos];
        uint8_t btype = desc[pos + 1];
        if (blen < 2 || pos + blen > len) break;

        if (btype == USB_DT_INTERFACE && blen >= 9) {
            cur_iface = desc[pos + 2];
            uint8_t iclass = desc[pos + 5];
            cur_proto = desc[pos + 7]; // 1 = Keyboard, 2 = Mouse (Boot)
            cur_is_hid = (iclass == USB_CLASS_HID) && (cur_proto == 1 || cur_proto == 2);
            found_ep_for_cur = false;
        } else if (btype == USB_DT_ENDPOINT && blen >= 7 && cur_is_hid && !found_ep_for_cur) {
            uint8_t ep_addr = desc[pos + 2];
            uint8_t attrs = desc[pos + 3];
            uint16_t mps = static_cast<uint16_t>(desc[pos + 4] | (desc[pos + 5] << 8));
            if ((ep_addr & USB_DIR_IN) && (attrs & USB_ENDPOINT_XFERTYPE_MASK) == USB_ENDPOINT_XFER_INT) {
                HidDevice d;
                d.path = dev_path;
                d.iface = cur_iface;
                d.ep_in = ep_addr;
                d.max_pkt = (mps >= 3 && mps <= 64) ? mps : 8;
                d.is_kbd = (cur_proto == 1);
                d.is_mouse = (cur_proto == 2);
                out.push_back(d);
                found_ep_for_cur = true;
            }
        }
        pos += blen;
    }
    return !out.empty();
}

static bool setup_hid_device(HidDevice& d) {
    d.fd = open(d.path.c_str(), O_RDWR | O_NONBLOCK);
    if (d.fd < 0) return false;

    usbdevfs_ioctl dis{};
    dis.ifno = d.iface;
    dis.ioctl_code = USBDEVFS_DISCONNECT;
    ioctl(d.fd, USBDEVFS_IOCTL, &dis);

    int ifno = d.iface;
    if (ioctl(d.fd, USBDEVFS_CLAIMINTERFACE, &ifno) < 0) {
        close(d.fd);
        d.fd = -1;
        return false;
    }

    // HID SET_PROTOCOL (Boot = 0)
    usbdevfs_ctrltransfer ctrl{};
    ctrl.bRequestType = 0x21; // Host->Dev, Class, Interface
    ctrl.bRequest = 0x0B;     // SET_PROTOCOL
    ctrl.wValue = 0;          // Boot Protocol
    ctrl.wIndex = static_cast<uint16_t>(d.iface);
    ctrl.wLength = 0;
    ctrl.timeout = 300;
    ioctl(d.fd, USBDEVFS_CONTROL, &ctrl);

    // HID SET_IDLE (0)
    ctrl.bRequest = 0x0A;     // SET_IDLE
    ctrl.wValue = 0;
    ioctl(d.fd, USBDEVFS_CONTROL, &ctrl);

    std::memset(&d.urb, 0, sizeof(d.urb));
    d.urb.type = USBDEVFS_URB_TYPE_INTERRUPT;
    d.urb.endpoint = d.ep_in;
    d.urb.buffer = d.buf;
    d.urb.buffer_length = d.max_pkt;
    d.urb.usercontext = &d;

    if (ioctl(d.fd, USBDEVFS_SUBMITURB, &d.urb) < 0) {
        ioctl(d.fd, USBDEVFS_RELEASEINTERFACE, &ifno);
        close(d.fd);
        d.fd = -1;
        return false;
    }
    d.urb_pending = true;
    return true;
}

static void close_hid_device(HidDevice& d) {
    if (d.fd >= 0) {
        if (d.urb_pending) {
            ioctl(d.fd, USBDEVFS_DISCARDURB, &d.urb);
            d.urb_pending = false;
        }
        int ifno = d.iface;
        ioctl(d.fd, USBDEVFS_RELEASEINTERFACE, &ifno);
        close(d.fd);
        d.fd = -1;
    }
}

} // namespace

bool UsbHidHost::start() {
    if (running_.load()) return true;
    running_.store(true);
    thread_ = std::thread(&UsbHidHost::worker_loop, this);
    return true;
}

void UsbHidHost::stop() {
    if (!running_.exchange(false)) return;
    if (thread_.joinable()) thread_.join();
    std::lock_guard<std::mutex> lk(mtx_);
    queue_.clear();
}

void UsbHidHost::push_event(const HidEvent& ev) {
    std::lock_guard<std::mutex> lk(mtx_);
    if (queue_.size() > 256) queue_.pop_front();
    queue_.push_back(ev);
}

bool UsbHidHost::poll_event(HidEvent& out) {
    std::lock_guard<std::mutex> lk(mtx_);
    if (queue_.empty()) return false;
    out = queue_.front();
    queue_.pop_front();
    return true;
}

void UsbHidHost::worker_loop() {
    std::vector<std::unique_ptr<HidDevice>> devices;
    int scan_tick = 30; // scan immediately on startup
    int mouse_log_cnt = 0;

    while (running_.load()) {
        if (++scan_tick >= 30) {
            scan_tick = 0;
            DIR* bus_dir = opendir("/dev/bus/usb");
            if (bus_dir) {
                dirent* bus_ent = nullptr;
                while ((bus_ent = readdir(bus_dir)) != nullptr) {
                    if (bus_ent->d_name[0] == '.') continue;
                    std::string bus_path = std::string("/dev/bus/usb/") + bus_ent->d_name;
                    DIR* dev_dir = opendir(bus_path.c_str());
                    if (!dev_dir) continue;
                    dirent* dev_ent = nullptr;
                    while ((dev_ent = readdir(dev_dir)) != nullptr) {
                        if (dev_ent->d_name[0] == '.' || std::strcmp(dev_ent->d_name, "001") == 0) continue;
                        std::string dev_path = bus_path + "/" + dev_ent->d_name;
                        int rfd = open(dev_path.c_str(), O_RDONLY);
                        if (rfd < 0) continue;
                        uint8_t desc[2048];
                        ssize_t rlen = read(rfd, desc, sizeof(desc));
                        close(rfd);
                        if (rlen <= 18) continue;

                        std::vector<HidDevice> found;
                        if (!parse_hid_interfaces(desc, rlen, found, dev_path)) continue;
                        for (const auto& cand : found) {
                            bool already = false;
                            for (const auto& ex : devices) {
                                if (ex->path == cand.path && ex->iface == cand.iface) {
                                    already = true;
                                    break;
                                }
                            }
                            if (already) continue;
                            std::unique_ptr<HidDevice> dev(new HidDevice(cand));
                            if (setup_hid_device(*dev)) {
                                std::printf("[HID] Attached USB %s on %s iface=%d ep=0x%02x (mps=%u)\n",
                                            dev->is_mouse ? "Mouse" : "Keyboard",
                                            dev->path.c_str(), dev->iface, dev->ep_in, dev->max_pkt);
                                devices.push_back(std::move(dev));
                            }
                        }
                    }
                    closedir(dev_dir);
                }
                closedir(bus_dir);
            }

            int mc = 0, kc = 0;
            for (const auto& d : devices) {
                if (d->is_mouse) mc++;
                if (d->is_kbd) kc++;
            }
            mouse_count_.store(mc);
            kbd_count_.store(kc);
        }

        if (devices.empty()) {
            usleep(50000);
            continue;
        }

        std::vector<pollfd> pfds(devices.size());
        for (size_t i = 0; i < devices.size(); ++i) {
            pfds[i].fd = devices[i]->fd;
            pfds[i].events = POLLOUT;
            pfds[i].revents = 0;
        }

        int rc = poll(pfds.data(), pfds.size(), 50);
        if (rc <= 0) continue;

        bool removed = false;
        for (size_t i = 0; i < devices.size(); ++i) {
            HidDevice& d = *devices[i];
            if (pfds[i].revents & (POLLERR | POLLHUP | POLLNVAL)) {
                std::printf("[HID] Detached %s iface=%d\n", d.path.c_str(), d.iface);
                close_hid_device(d);
                removed = true;
                continue;
            }
            if (!(pfds[i].revents & POLLOUT)) continue;

            usbdevfs_urb* reaped = nullptr;
            while (ioctl(d.fd, USBDEVFS_REAPURBNDELAY, &reaped) == 0 && reaped != nullptr) {
                d.urb_pending = false;
                if (reaped->status == 0 && reaped->actual_length > 0) {
                    int n = reaped->actual_length;
                    if (d.is_mouse && n >= 3) {
                        uint8_t btn = d.buf[0] & 0x07;
                        int dx = static_cast<int8_t>(d.buf[1]);
                        int dy = static_cast<int8_t>(d.buf[2]);
                        int wheel = (n >= 4) ? static_cast<int8_t>(d.buf[3]) : 0;
                        if (mouse_log_cnt < 3) {
                            mouse_log_cnt++;
                            std::printf("[HID] Mouse report len=%d btn=0x%02x dx=%d dy=%d wh=%d\n", n, btn, dx, dy, wheel);
                        }
                        if (dx != 0 || dy != 0) {
                            HidEvent ev;
                            ev.type = HidEventType::MouseMove;
                            ev.dx = dx;
                            ev.dy = dy;
                            ev.buttons = btn;
                            push_event(ev);
                        }
                        if (btn != d.prev_buttons) {
                            d.prev_buttons = btn;
                            HidEvent ev;
                            ev.type = HidEventType::MouseButton;
                            ev.buttons = btn;
                            push_event(ev);
                        }
                        if (wheel != 0) {
                            HidEvent ev;
                            ev.type = HidEventType::MouseWheel;
                            ev.wheel = wheel;
                            push_event(ev);
                        }
                    } else if (d.is_kbd && n >= 8) {
                        uint8_t mods = d.buf[0];
                        for (int k = 2; k < 8; ++k) {
                            uint8_t code = d.buf[k];
                            if (code < 4) continue;
                            bool was_down = false;
                            for (int p = 0; p < 6; ++p) {
                                if (d.prev_keys[p] == code) {
                                    was_down = true;
                                    break;
                                }
                            }
                            if (!was_down) {
                                std::printf("[HID] KeyDown usage=0x%02x mods=0x%02x\n", code, mods);
                                HidEvent ev;
                                ev.type = HidEventType::KeyDown;
                                ev.key = code;
                                ev.mods = mods;
                                push_event(ev);
                            }
                        }
                        std::memcpy(d.prev_keys, &d.buf[2], 6);
                    }
                } else if (reaped->status == -ENODEV || reaped->status == -ESHUTDOWN ||
                           reaped->status == -EPROTO || reaped->status == -EPIPE) {
                    std::printf("[HID] Device error %d on %s iface=%d, detaching\n",
                                reaped->status, d.path.c_str(), d.iface);
                    close_hid_device(d);
                    removed = true;
                    break;
                }

                if (d.fd >= 0) {
                    d.urb.actual_length = 0;
                    d.urb.status = 0;
                    if (ioctl(d.fd, USBDEVFS_SUBMITURB, &d.urb) < 0) {
                        close_hid_device(d);
                        removed = true;
                        break;
                    }
                    d.urb_pending = true;
                }
            }
        }

        if (removed) {
            devices.erase(std::remove_if(devices.begin(), devices.end(),
                                         [](const std::unique_ptr<HidDevice>& d) { return d->fd < 0; }),
                          devices.end());
            int mc = 0, kc = 0;
            for (const auto& d : devices) {
                if (d->is_mouse) mc++;
                if (d->is_kbd) kc++;
            }
            mouse_count_.store(mc);
            kbd_count_.store(kc);
        }
    }

    for (auto& d : devices) close_hid_device(*d);
}
