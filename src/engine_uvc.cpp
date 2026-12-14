#include "engine_uvc.hpp"

#include <cerrno>
#include <cstdio>
#include <cstring>
#include <fcntl.h>
#include <linux/usb/ch9.h>
#include <linux/videodev2.h>
#include <poll.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <unistd.h>
#include <vector>

namespace {

constexpr uint32_t kUvcEventFirst = V4L2_EVENT_PRIVATE_START + 0;
constexpr uint32_t kUvcEventConnect = V4L2_EVENT_PRIVATE_START + 0;
constexpr uint32_t kUvcEventDisconnect = V4L2_EVENT_PRIVATE_START + 1;
constexpr uint32_t kUvcEventStreamOn = V4L2_EVENT_PRIVATE_START + 2;
constexpr uint32_t kUvcEventStreamOff = V4L2_EVENT_PRIVATE_START + 3;
constexpr uint32_t kUvcEventSetup = V4L2_EVENT_PRIVATE_START + 4;
constexpr uint32_t kUvcEventData = V4L2_EVENT_PRIVATE_START + 5;
constexpr uint32_t kUvcEventLast = V4L2_EVENT_PRIVATE_START + 5;

constexpr uint8_t kUvcSetCur = 0x01;
constexpr uint8_t kUvcGetCur = 0x81;
constexpr uint8_t kUvcGetMin = 0x82;
constexpr uint8_t kUvcGetMax = 0x83;
constexpr uint8_t kUvcGetDef = 0x87;
constexpr uint8_t kUvcGetInfo = 0x86;
constexpr uint8_t kUvcGetLen = 0x85;

constexpr uint8_t kVsProbeControl = 0x01;
constexpr uint8_t kVsCommitControl = 0x02;

struct __attribute__((packed)) UvcStreamingControl {
    uint16_t bmHint;
    uint8_t bFormatIndex;
    uint8_t bFrameIndex;
    uint32_t dwFrameInterval;
    uint16_t wKeyFrameRate;
    uint16_t wPFrameRate;
    uint16_t wCompQuality;
    uint16_t wCompWindowSize;
    uint16_t wDelay;
    uint32_t dwMaxVideoFrameSize;
    uint32_t dwMaxPayloadTransferSize;
};

struct UvcRequestData {
    int32_t length;
    uint8_t data[60];
};

struct UvcEvent {
    union {
        uint32_t type;
        struct usb_ctrlrequest req;
        UvcRequestData data;
        uint8_t raw[64];
    };
};

#define UVCIOC_SEND_RESPONSE _IOW('U', 1, UvcRequestData)

struct FrameDef {
    uint8_t idx;
    uint16_t w;
    uint16_t h;
};

constexpr FrameDef kFrames[] = {
    {1, 320, 240},
    {2, 640, 480},
    {3, 1280, 720},
    {4, 1920, 1080},
    {5, 2560, 1440},
    {6, 3840, 2160},
};

void frame_for_idx(uint8_t fidx, uint16_t& w, uint16_t& h) {
    for (const auto& f : kFrames) {
        if (f.idx == fidx) {
            w = f.w;
            h = f.h;
            return;
        }
    }
    w = 1920;
    h = 1080;
}

UvcStreamingControl make_ctrl(uint8_t fmt_idx, uint8_t frame_idx) {
    UvcStreamingControl c{};
    uint16_t w = 1920, h = 1080;
    frame_for_idx(frame_idx, w, h);
    c.bmHint = 1;
    c.bFormatIndex = fmt_idx;
    c.bFrameIndex = frame_idx;
    c.dwFrameInterval = 333333; // 30 fps
    c.dwMaxVideoFrameSize = static_cast<uint32_t>(w) * static_cast<uint32_t>(h);
    c.dwMaxPayloadTransferSize = 3072;
    return c;
}

UvcStreamingControl g_probe = make_ctrl(3, 4);
UvcStreamingControl g_commit = make_ctrl(3, 4);

} // namespace

NativeUvcStreamer::~NativeUvcStreamer() {
    stop();
}

bool NativeUvcStreamer::start(MiApi& mi, uint16_t cap_w, uint16_t cap_h, const char* dev_path) {
    if (running_.load()) return true;
    int fd = open(dev_path, O_RDWR | O_NONBLOCK);
    if (fd < 0) {
        std::printf("[UVC] %s not present (%s), skipping USB-UVC\n", dev_path, std::strerror(errno));
        return false;
    }

    for (uint32_t ev = kUvcEventFirst; ev <= kUvcEventLast; ++ev) {
        v4l2_event_subscription sub{};
        sub.type = ev;
        ioctl(fd, VIDIOC_SUBSCRIBE_EVENT, &sub);
    }

    mi_ = &mi;
    fd_ = fd;
    cap_w_ = cap_w;
    cap_h_ = cap_h;
    stop_req_.store(false);
    running_.store(true);
    worker_ = std::thread(&NativeUvcStreamer::loop, this);
    std::printf("[UVC] Native V4L2 UVC streamer listening on %s\n", dev_path);
    return true;
}

void NativeUvcStreamer::stop() {
    if (!running_.load()) return;
    stop_req_.store(true);
    if (worker_.joinable()) worker_.join();
    stop_stream();
    if (fd_ >= 0) {
        close(fd_);
        fd_ = -1;
    }
    running_.store(false);
}

void NativeUvcStreamer::start_stream() {
    if (streaming_.load() || !mi_ || fd_ < 0) return;

    uint16_t w = 1920, h = 1080;
    frame_for_idx(g_commit.bFrameIndex, w, h);
    cur_w_.store(w);
    cur_h_.store(h);
    std::printf("[UVC] STREAMON %ux%u (frame=%u)\n", w, h, g_commit.bFrameIndex);

    // 1. Configure SCL Port 2 -> w x h NV12
    MI_SCL_OutPortParam_t soport{};
    soport.stSCLOutCropRect = {0, 0, cap_w_, cap_h_};
    soport.stSCLOutputSize = {w, h};
    soport.ePixelFormat = E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420;
    soport.eCompressMode = E_MI_SYS_COMPRESS_MODE_NONE;
    if (mi_->scl_set_out_param && mi_->scl_set_out_param(0, 0, 2, &soport) == 0 &&
        mi_->scl_enable_out && mi_->scl_enable_out(0, 0, 2) == 0) {
        scl_up_ = true;
        MI_SYS_ChnPort_t scl_p2{E_MI_MODULE_ID_SCL, 0, 0, 2};
        if (mi_->sys_set_depth) mi_->sys_set_depth(0, &scl_p2, 0, 3);
    } else {
        std::printf("[UVC] Failed to enable SCL Port 2\n");
        return;
    }

    // 2. Configure MI_VENC_DEV_JPEG Chn 1 (MJPEG)
    if (mi_->venc_create_dev) {
        MI_VENC_InitParam_t ip{3840, 2160};
        mi_->venc_create_dev(MI_VENC_DEV_JPEG, &ip);
    }
    uint32_t jbuf = static_cast<uint32_t>(w) * static_cast<uint32_t>(h);
    if (jbuf < 1024u * 1024u) jbuf = 1024u * 1024u;

    MI_VENC_ChnAttr_t attr{};
    attr.stVeAttr.eType = E_MI_VENC_MODTYPE_JPEGE;
    attr.stVeAttr.stAttrJpeg.u32MaxPicWidth = w;
    attr.stVeAttr.stAttrJpeg.u32MaxPicHeight = static_cast<uint32_t>((h + 15) & ~15);
    attr.stVeAttr.stAttrJpeg.u32BufSize = jbuf;
    attr.stVeAttr.stAttrJpeg.bByFrame = 1;
    attr.stVeAttr.stAttrJpeg.u32PicWidth = w;
    attr.stVeAttr.stAttrJpeg.u32PicHeight = h;
    attr.stRcAttr.eRcMode = E_MI_VENC_RC_MODE_MJPEGFIXQP;
    attr.stRcAttr.stAttrMjpegFixQp.u32SrcFrmRateNum = 30;
    attr.stRcAttr.stAttrMjpegFixQp.u32SrcFrmRateDen = 1;
    attr.stRcAttr.stAttrMjpegFixQp.u32Qfactor = 75;

    if (mi_->venc_create_chn && mi_->venc_create_chn(MI_VENC_DEV_JPEG, 1, &attr) == 0) {
        if (mi_->venc_set_input_cfg) {
            MI_VENC_InputSourceConfig_t sc{E_MI_VENC_INPUT_MODE_NORMAL_FRMBASE};
            mi_->venc_set_input_cfg(MI_VENC_DEV_JPEG, 1, &sc);
        }
        MI_SYS_ChnPort_t scl_p2{E_MI_MODULE_ID_SCL, 0, 0, 2};
        MI_SYS_ChnPort_t venc_in{E_MI_MODULE_ID_VENC, MI_VENC_DEV_JPEG, 1, 0};
        if (mi_->sys_bind2 && mi_->sys_bind2(0, &scl_p2, &venc_in, 30, 30, E_MI_SYS_BIND_TYPE_FRAME_BASE, 0) == 0 &&
            mi_->venc_start_recv && mi_->venc_start_recv(MI_VENC_DEV_JPEG, 1) == 0) {
            venc_up_ = true;
        }
    }
    if (!venc_up_) {
        stop_stream();
        return;
    }

    // 3. Configure V4L2 output format & mmap buffers
    v4l2_format fmt{};
    fmt.type = V4L2_BUF_TYPE_VIDEO_OUTPUT;
    fmt.fmt.pix.width = w;
    fmt.fmt.pix.height = h;
    fmt.fmt.pix.pixelformat = V4L2_PIX_FMT_MJPEG;
    fmt.fmt.pix.field = V4L2_FIELD_NONE;
    fmt.fmt.pix.sizeimage = jbuf;
    ioctl(fd_, VIDIOC_S_FMT, &fmt);

    v4l2_requestbuffers req{};
    req.count = 3;
    req.type = V4L2_BUF_TYPE_VIDEO_OUTPUT;
    req.memory = V4L2_MEMORY_MMAP;
    if (ioctl(fd_, VIDIOC_REQBUFS, &req) < 0 || req.count == 0) {
        stop_stream();
        return;
    }
    buf_count_ = (req.count > 3) ? 3 : req.count;
    for (uint32_t i = 0; i < buf_count_; ++i) {
        v4l2_buffer b{};
        b.type = V4L2_BUF_TYPE_VIDEO_OUTPUT;
        b.memory = V4L2_MEMORY_MMAP;
        b.index = i;
        if (ioctl(fd_, VIDIOC_QUERYBUF, &b) == 0) {
            void* p = mmap(nullptr, b.length, PROT_READ | PROT_WRITE, MAP_SHARED, fd_, b.m.offset);
            bufs_[i].addr = (p == MAP_FAILED) ? nullptr : p;
            bufs_[i].len = b.length;
            b.bytesused = 0;
            ioctl(fd_, VIDIOC_QBUF, &b);
        }
    }

    int type = V4L2_BUF_TYPE_VIDEO_OUTPUT;
    if (ioctl(fd_, VIDIOC_STREAMON, &type) == 0) {
        streaming_.store(true);
    } else {
        stop_stream();
    }
}

void NativeUvcStreamer::stop_stream() {
    if (fd_ >= 0 && streaming_.load()) {
        int type = V4L2_BUF_TYPE_VIDEO_OUTPUT;
        ioctl(fd_, VIDIOC_STREAMOFF, &type);
    }
    streaming_.store(false);

    for (uint32_t i = 0; i < buf_count_; ++i) {
        if (bufs_[i].addr) {
            munmap(bufs_[i].addr, bufs_[i].len);
            bufs_[i].addr = nullptr;
            bufs_[i].len = 0;
        }
    }
    buf_count_ = 0;
    if (fd_ >= 0) {
        v4l2_requestbuffers req{};
        req.count = 0;
        req.type = V4L2_BUF_TYPE_VIDEO_OUTPUT;
        req.memory = V4L2_MEMORY_MMAP;
        ioctl(fd_, VIDIOC_REQBUFS, &req);
    }

    if (mi_) {
        MI_SYS_ChnPort_t scl_p2{E_MI_MODULE_ID_SCL, 0, 0, 2};
        MI_SYS_ChnPort_t venc_in{E_MI_MODULE_ID_VENC, MI_VENC_DEV_JPEG, 1, 0};
        if (venc_up_) {
            if (mi_->venc_stop_recv) mi_->venc_stop_recv(MI_VENC_DEV_JPEG, 1);
            if (mi_->sys_unbind) mi_->sys_unbind(0, &scl_p2, &venc_in);
            if (mi_->venc_destroy_chn) mi_->venc_destroy_chn(MI_VENC_DEV_JPEG, 1);
            venc_up_ = false;
        }
        if (scl_up_) {
            if (mi_->scl_disable_out) mi_->scl_disable_out(0, 0, 2);
            scl_up_ = false;
        }
    }
}

void NativeUvcStreamer::handle_events() {
    v4l2_event ev{};
    while (ioctl(fd_, VIDIOC_DQEVENT, &ev) == 0) {
        UvcEvent ue{};
        std::memcpy(&ue, ev.u.data, sizeof(ue));

        if (ev.type == kUvcEventSetup) {
            UvcRequestData resp{};
            uint8_t cs = static_cast<uint8_t>(ue.req.wValue >> 8);
            uint8_t intf = static_cast<uint8_t>(ue.req.wIndex & 0xFF);
            if ((ue.req.bRequestType & USB_RECIP_MASK) == USB_RECIP_INTERFACE && intf >= 1 &&
                (cs == kVsProbeControl || cs == kVsCommitControl)) {
                cur_cs_ = cs;
                if (ue.req.bRequest == kUvcSetCur) {
                    resp.length = ue.req.wLength;
                } else if (ue.req.bRequest == kUvcGetLen) {
                    resp.length = 2;
                    resp.data[0] = sizeof(UvcStreamingControl);
                } else if (ue.req.bRequest == kUvcGetInfo) {
                    resp.length = 1;
                    resp.data[0] = 0x03; // GET + SET
                } else if (ue.req.bRequest == kUvcGetCur || ue.req.bRequest == kUvcGetMin ||
                           ue.req.bRequest == kUvcGetMax || ue.req.bRequest == kUvcGetDef) {
                    resp.length = sizeof(UvcStreamingControl);
                    const UvcStreamingControl& src = (cs == kVsCommitControl) ? g_commit : g_probe;
                    std::memcpy(resp.data, &src, sizeof(src));
                } else {
                    resp.length = -EL2HLT;
                }
            } else {
                resp.length = -EL2HLT;
            }
            ioctl(fd_, UVCIOC_SEND_RESPONSE, &resp);
        } else if (ev.type == kUvcEventData) {
            if (ue.data.length >= static_cast<int32_t>(sizeof(UvcStreamingControl))) {
                UvcStreamingControl ctrl{};
                std::memcpy(&ctrl, ue.data.data, sizeof(ctrl));
                uint16_t w = 1920, h = 1080;
                frame_for_idx(ctrl.bFrameIndex, w, h);
                ctrl.dwMaxVideoFrameSize = static_cast<uint32_t>(w) * static_cast<uint32_t>(h);
                ctrl.dwMaxPayloadTransferSize = 3072;
                if (cur_cs_ == kVsCommitControl) g_commit = ctrl;
                else g_probe = ctrl;
            }
        } else if (ev.type == kUvcEventStreamOn) {
            start_stream();
        } else if (ev.type == kUvcEventStreamOff || ev.type == kUvcEventDisconnect) {
            stop_stream();
        }
    }
}

void NativeUvcStreamer::pump_frame() {
    if (!streaming_.load() || !mi_ || !mi_->venc_query || !mi_->venc_get_stream || !mi_->venc_release_stream) return;

    v4l2_buffer b{};
    b.type = V4L2_BUF_TYPE_VIDEO_OUTPUT;
    b.memory = V4L2_MEMORY_MMAP;
    if (ioctl(fd_, VIDIOC_DQBUF, &b) < 0) return;

    MI_VENC_ChnStat_t stat{};
    uint32_t written = 0;
    if (mi_->venc_query(MI_VENC_DEV_JPEG, 1, &stat) == 0 && stat.u32CurPacks > 0) {
        std::vector<MI_VENC_Pack_t> packs(stat.u32CurPacks);
        MI_VENC_Stream_t stream{};
        stream.pstPack = packs.data();
        stream.u32PackCount = stat.u32CurPacks;
        if (mi_->venc_get_stream(MI_VENC_DEV_JPEG, 1, &stream, 20) == 0) {
            uint8_t* dst = static_cast<uint8_t*>(bufs_[b.index].addr);
            uint32_t cap = bufs_[b.index].len;
            for (uint32_t i = 0; i < stream.u32PackCount; ++i) {
                if (dst && packs[i].pu8Addr && packs[i].u32Len > 0 && written + packs[i].u32Len <= cap) {
                    std::memcpy(dst + written, packs[i].pu8Addr, packs[i].u32Len);
                    written += packs[i].u32Len;
                }
            }
            mi_->venc_release_stream(MI_VENC_DEV_JPEG, 1, &stream);
        }
    }
    b.bytesused = written;
    ioctl(fd_, VIDIOC_QBUF, &b);
}

void NativeUvcStreamer::loop() {
    while (!stop_req_.load()) {
        pollfd pfd{};
        pfd.fd = fd_;
        pfd.events = POLLPRI | (streaming_.load() ? POLLOUT : 0);
        int rc = poll(&pfd, 1, 20);
        if (rc > 0) {
            if (pfd.revents & POLLPRI) handle_events();
            if (streaming_.load() && (pfd.revents & POLLOUT)) pump_frame();
        }
    }
}
