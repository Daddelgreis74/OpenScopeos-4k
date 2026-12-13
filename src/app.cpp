#include "camera_ctrl.hpp"
#include "fb.hpp"
#include "keymap.h"

#include <cerrno>
#include <csignal>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <fcntl.h>
#include <linux/input.h>
#include <poll.h>
#include <string>
#include <unistd.h>
#include <vector>

static volatile sig_atomic_t g_running = 1;
static void on_signal(int) { g_running = 0; }

enum class SettingId {
    Brightness,
    Contrast,
    Saturation,
    Sharpness,
    Noise,
    MirrorH,
    MirrorV,
    Flicker,
    Effect,
    Grid,
    CalibProfile,
    PxPerMm,
    StatusBar
};

struct MenuItem {
    SettingId id;
    const char* label;
    int* value;
    int min_v;
    int max_v;
    int step;
    const char* const* enum_labels;
    int enum_count;
};

static const char* kOnOff[] = {"Aus", "Ein"};
static const char* kFlicker[] = {"60 Hz", "50 Hz"};
static const char* kEffects[] = {"Normal", "Schwarz/Weiß", "Negativ"};
static const char* kGridNames[] = {"Aus", "Fadenkreuz", "Mess-Skala", "Vollraster"};
static const char* kProfileNames[] = {"Profil 1", "Profil 2", "Profil 3", "Profil 4"};
static const char* kFreezeNames[] = {"", "STANDBILD", "SPLIT LINKS", "SPLIT RECHTS"};

static void apply_setting(const MenuItem& item) {
    char cmd[96];
    switch (item.id) {
        case SettingId::Brightness:
            std::snprintf(cmd, sizeof(cmd), "bri %d", *item.value);
            send_fifo(cmd);
            break;
        case SettingId::Contrast:
            std::snprintf(cmd, sizeof(cmd), "con %d", *item.value);
            send_fifo(cmd);
            break;
        case SettingId::Saturation:
            std::snprintf(cmd, sizeof(cmd), "sat %d", *item.value);
            send_fifo(cmd);
            break;
        case SettingId::Sharpness:
            std::snprintf(cmd, sizeof(cmd), "sha %d", *item.value);
            send_fifo(cmd);
            break;
        case SettingId::Noise:
            std::snprintf(cmd, sizeof(cmd), "Noise %d", *item.value);
            send_fifo(cmd);
            break;
        case SettingId::MirrorH:
            std::snprintf(cmd, sizeof(cmd), "Mirror %d", *item.value);
            send_fifo(cmd);
            break;
        case SettingId::MirrorV:
            std::snprintf(cmd, sizeof(cmd), "Flip %d", *item.value);
            send_fifo(cmd);
            break;
        case SettingId::Flicker:
            std::snprintf(cmd, sizeof(cmd), "flicker %d", (*item.value == 1) ? 50 : 60);
            send_fifo(cmd);
            break;
        case SettingId::Effect:
            if (*item.value == 0) {
                send_fifo("BlackWhite 0");
                send_fifo("NegativeFile 0");
            } else if (*item.value == 1) {
                send_fifo("NegativeFile 0");
                send_fifo("BlackWhite 1");
            } else {
                send_fifo("BlackWhite 0");
                send_fifo("NegativeFile 1");
            }
            break;
        default:
            break;
    }
}

static void render_ui(Framebuffer& fb, const CameraSettings& cfg, int mi_ok,
                      bool menu_open, int menu_idx, const std::vector<MenuItem>& items,
                      const char* toast, time_t rec_start) {
    fb.clear(0x00000000);
    int w = static_cast<int>(fb.width());
    int h = static_cast<int>(fb.height());
    int cx = w / 2;
    int cy = h / 2;

    // 1. Fadenkreuz / Mess-Skala / Vollraster
    int step_px = cfg.active_px_per_mm();
    if (cfg.grid_mode >= 1) {
        fb.fill_rect(0, cy, w, 2, 0xCC00FF88);
        fb.fill_rect(cx, 0, 2, h, 0xCC00FF88);

        if (cfg.grid_mode >= 2) {
            for (int mm = 1; mm * step_px < w / 2; ++mm) {
                int dx = mm * step_px;
                fb.fill_rect(cx - dx, cy - 14, 2, 28, 0xEE00FF88);
                fb.fill_rect(cx + dx, cy - 14, 2, 28, 0xEE00FF88);
                int half_dx = dx - step_px / 2;
                fb.fill_rect(cx - half_dx, cy - 7, 1, 14, 0xAA00FF88);
                fb.fill_rect(cx + half_dx, cy - 7, 1, 14, 0xAA00FF88);
            }
            for (int mm = 1; mm * step_px < h / 2; ++mm) {
                int dy = mm * step_px;
                fb.fill_rect(cx - 14, cy - dy, 28, 2, 0xEE00FF88);
                fb.fill_rect(cx - 14, cy + dy, 28, 2, 0xEE00FF88);
                int half_dy = dy - step_px / 2;
                fb.fill_rect(cx - 7, cy - half_dy, 14, 1, 0xAA00FF88);
                fb.fill_rect(cx - 7, cy + half_dy, 14, 1, 0xAA00FF88);
            }
            int bar_w = (step_px > 400) ? (step_px / 2) : step_px;
            const char* bar_lbl = (step_px > 400) ? "500 µm" : "1.0 mm";
            int bar_x = w - 80 - bar_w;
            int bar_y = h - 64;
            fb.fill_rect(bar_x - 16, bar_y - 36, bar_w + 36, 54, 0xB0101824);
            fb.fill_rect(bar_x, bar_y, bar_w, 4, 0xFF00FF88);
            fb.fill_rect(bar_x, bar_y - 8, 3, 20, 0xFF00FF88);
            fb.fill_rect(bar_x + bar_w - 3, bar_y - 8, 3, 20, 0xFF00FF88);
            char lbl[32];
            std::snprintf(lbl, sizeof(lbl), "P%d: %s", cfg.calib_profile + 1, bar_lbl);
            fb.draw_text(bar_x + 4, bar_y - 28, lbl, 2, 0xFF00FF88);
        }
    }
    if (cfg.grid_mode == 3) {
        for (int gx = cx % step_px; gx < w; gx += step_px) fb.draw_vline(gx, 0, h, 0x4400D4FF);
        for (int gy = cy % step_px; gy < h; gy += step_px) fb.draw_hline(0, gy, w, 0x4400D4FF);
    }

    // 2. Statusleiste oben
    if (cfg.show_statusbar) {
        fb.fill_rect(24, 20, w - 48, 56, 0xCC101824);
        fb.fill_rect(24, 20, w - 48, 3, 0xFF00D4FF);

        char top[200];
        std::snprintf(top, sizeof(top),
                      "YIZHAN 4K | MI:%d/5 | %s EV:%+d | WB:%s | Zoom:%d.0x | P%d:%s",
                      mi_ok,
                      cfg.ae_manual ? "ME" : "AE",
                      cfg.ev,
                      cfg.wb_mode == 0 ? "Auto" : "Once",
                      cfg.zoom_idx + 1,
                      cfg.calib_profile + 1,
                      kGridNames[cfg.grid_mode % 4]);
        fb.draw_text(42, 38, top, 2, 0xFFFFFFFF);

        if (cfg.recording) {
            int sec = static_cast<int>(std::time(nullptr) - rec_start);
            char rbuf[48];
            std::snprintf(rbuf, sizeof(rbuf), "REC %02d:%02d", sec / 60, sec % 60);
            fb.fill_rect(w - 250, 28, 200, 40, 0xE0C81D25);
            fb.draw_text(w - 234, 38, rbuf, 2, 0xFFFFFFFF);
        } else if (cfg.freeze_mode > 0 && cfg.freeze_mode < 4) {
            fb.fill_rect(w - 270, 28, 220, 40, 0xE02563EB);
            fb.draw_text(w - 256, 38, kFreezeNames[cfg.freeze_mode], 2, 0xFFFFFFFF);
        }
    }

    // 3. Deutsches Einstellungs-Menü (Taste M)
    if (menu_open) {
        int mx = 36;
        int my = 96;
        int mw = 680;
        int row_h = 40;
        int mh = 72 + static_cast<int>(items.size()) * row_h + 44;

        fb.fill_rect(mx, my, mw, mh, 0xE6101824);
        fb.draw_rect_border(mx, my, mw, mh, 2, 0xFF00D4FF);
        fb.draw_text(mx + 20, my + 18, "Mikroskop-Einstellungen", 3, 0xFFFFD166);

        for (size_t i = 0; i < items.size(); ++i) {
            int ry = my + 64 + static_cast<int>(i) * row_h;
            bool sel = (static_cast<int>(i) == menu_idx);
            if (sel) {
                fb.fill_rect(mx + 12, ry - 4, mw - 24, row_h - 4, 0xCC1E3A5F);
            }
            fb.draw_text(mx + 24, ry + 6, items[i].label, 2, sel ? 0xFFFFD166 : 0xFFE2E8F0);

            char vbuf[64];
            int val = *items[i].value;
            if (items[i].enum_labels && val >= 0 && val < items[i].enum_count) {
                std::snprintf(vbuf, sizeof(vbuf), "< %s >", items[i].enum_labels[val]);
            } else {
                std::snprintf(vbuf, sizeof(vbuf), "< %d >", val);
            }
            fb.draw_text(mx + 420, ry + 6, vbuf, 2, sel ? 0xFF00FF88 : 0xFF94A3B8);
        }
        fb.draw_text(mx + 20, my + mh - 32, "Hoch/Runter: Wählen | -/+: Ändern | M: Schließen", 2, 0xFF94A3B8);
    }

    // 4. Toast-Benachrichtigung unten mittig
    if (toast && toast[0] != '\0') {
        int tw = 640;
        int tx = (w - tw) / 2;
        int ty = h - 96;
        fb.fill_rect(tx, ty, tw, 48, 0xDD0F172A);
        fb.draw_rect_border(tx, ty, tw, 48, 2, 0xFFFFD166);
        fb.draw_text(tx + 24, ty + 14, toast, 2, 0xFFFFD166);
    }

    fb.present();
}

int main(int argc, char** argv) {
    std::signal(SIGINT, on_signal);
    std::signal(SIGTERM, on_signal);

    int duration_sec = 0;
    bool keep_zkgui = false;
    for (int i = 1; i < argc; ++i) {
        if (std::strcmp(argv[i], "--duration") == 0 && i + 1 < argc) {
            duration_sec = std::atoi(argv[++i]);
        } else if (std::strcmp(argv[i], "--keep-zkgui") == 0) {
            keep_zkgui = true;
        }
    }

    if (!keep_zkgui) {
        std::system("killall zkgui 2>/dev/null");
        usleep(150000);
    }

    std::printf("=== YIZHAN 4K Microscope App (Meilenstein 2) ===\n");

    MiLibLoader mi;
    int mi_ok = mi.load_all(true);
    std::printf("  MI-Libs geladen: %d/5\n", mi_ok);

    CameraSettings cfg;
    cfg.load();

    Framebuffer fb;
    bool fb_ok = fb.open_fb("/dev/fb0");
    if (fb_ok) {
        std::printf("  /dev/fb0: %ux%u @ %u bpp (Double-Buffered)\n", fb.width(), fb.height(), fb.bpp());
    } else {
        std::printf("  /dev/fb0 open failed: %s\n", std::strerror(errno));
    }

    struct InputDev { int fd; bool is_ir; std::string path; };
    std::vector<InputDev> devs;
    std::vector<pollfd> pfds;
    for (int i = 0; i < 6; ++i) {
        char path[32];
        std::snprintf(path, sizeof(path), "/dev/input/event%d", i);
        int fd = open(path, O_RDONLY | O_NONBLOCK);
        if (fd >= 0) {
            char name[128] = "unknown";
            ioctl(fd, EVIOCGNAME(sizeof(name)), name);
            bool is_ir = (std::strstr(name, "ir") != nullptr);
            std::printf("  Input %s: %s (%s)\n", path, name, is_ir ? "IR" : "ADC/Key");
            devs.push_back({fd, is_ir, path});
            pfds.push_back({fd, POLLIN, 0});
        }
    }

    std::vector<MenuItem> menu_items = {
        {SettingId::Brightness, "Helligkeit",      &cfg.brightness,     0, 100,  5,  nullptr,    0},
        {SettingId::Contrast,   "Kontrast",        &cfg.contrast,       0, 100,  5,  nullptr,    0},
        {SettingId::Saturation, "Sättigung",       &cfg.saturation,     0, 127,  5,  nullptr,    0},
        {SettingId::Sharpness,  "Schärfe",         &cfg.sharpness,      0, 1000, 20, nullptr,    0},
        {SettingId::Noise,      "Rauschminderung", &cfg.nr_level,       0, 3,    1,  nullptr,    0},
        {SettingId::MirrorH,    "Spiegeln H",      &cfg.mirror_h,       0, 1,    1,  kOnOff,     2},
        {SettingId::MirrorV,    "Spiegeln V",      &cfg.mirror_v,       0, 1,    1,  kOnOff,     2},
        {SettingId::Flicker,    "Netzfrequenz",    &cfg.flicker_50hz,   0, 1,    1,  kFlicker,   2},
        {SettingId::Effect,     "Farbeffekt",      &cfg.effect_mode,    0, 2,    1,  kEffects,   3},
        {SettingId::Grid,         "Overlay-Raster",  &cfg.grid_mode,      0, 3,    1,  kGridNames,    4},
        {SettingId::CalibProfile, "Kalibr.-Profil",  &cfg.calib_profile,  0, 3,    1,  kProfileNames, 4},
        {SettingId::PxPerMm,      "Profil px/mm",    &cfg.calib_px_mm[cfg.calib_profile], 20, 1200, 10, nullptr, 0},
        {SettingId::StatusBar,    "Statusleiste",    &cfg.show_statusbar, 0, 1,    1,  kOnOff,        2},
    };

    bool menu_open = false;
    int menu_idx = 0;
    time_t rec_start = 0;
    time_t toast_until = 0;
    char toast[96] = "YIZHAN 4K bereit (Menü: Taste M)";
    toast_until = std::time(nullptr) + 3;

    if (fb_ok) render_ui(fb, cfg, mi_ok, menu_open, menu_idx, menu_items, toast, rec_start);

    time_t start_time = std::time(nullptr);
    time_t last_sec = start_time;

    while (g_running) {
        time_t now = std::time(nullptr);
        if (duration_sec > 0 && (now - start_time) >= duration_sec) break;

        bool dirty = false;
        if (now != last_sec) {
            last_sec = now;
            if (cfg.recording || (toast[0] != '\0' && now >= toast_until)) {
                if (now >= toast_until) toast[0] = '\0';
                dirty = true;
            }
        }

        int rc = pfds.empty() ? (usleep(100000), 0) : poll(pfds.data(), pfds.size(), 100);
        if (rc > 0) {
            for (size_t i = 0; i < pfds.size(); ++i) {
                if (!(pfds[i].revents & POLLIN)) continue;
                input_event ev{};
                while (read(devs[i].fd, &ev, sizeof(ev)) == sizeof(ev)) {
                    if (ev.type != EV_KEY || ev.value != 1) continue;
                    Action act = devs[i].is_ir ? map_ir_key(ev.code) : map_adc_key(ev.code);
                    if (act == Action::None) continue;

                    std::printf("  [Action] %s\n", action_name(act));
                    dirty = true;
                    toast_until = now + 2;

                    if (act == Action::Menu) {
                        menu_open = !menu_open;
                        std::snprintf(toast, sizeof(toast), menu_open ? "Menü geöffnet" : "Einstellungen gespeichert");
                        if (!menu_open) cfg.save();
                    } else if (menu_open && (act == Action::UpZoomIn || act == Action::DownZoomOut ||
                                             act == Action::LeftMinus || act == Action::RightPlusOk ||
                                             act == Action::PowerBack)) {
                        if (act == Action::UpZoomIn) {
                            menu_idx = (menu_idx - 1 + static_cast<int>(menu_items.size())) % static_cast<int>(menu_items.size());
                        } else if (act == Action::DownZoomOut) {
                            menu_idx = (menu_idx + 1) % static_cast<int>(menu_items.size());
                        } else if (act == Action::LeftMinus || act == Action::RightPlusOk) {
                            MenuItem& it = menu_items[menu_idx];
                            int delta = (act == Action::RightPlusOk) ? it.step : -it.step;
                            int nv = *it.value + delta;
                            if (nv < it.min_v) nv = it.min_v;
                            if (nv > it.max_v) nv = it.max_v;
                            *it.value = nv;
                            if (it.id == SettingId::CalibProfile) {
                                for (auto& m : menu_items) {
                                    if (m.id == SettingId::PxPerMm) {
                                        m.value = &cfg.calib_px_mm[cfg.calib_profile];
                                    }
                                }
                            }
                            apply_setting(it);
                            cfg.save();
                            if (it.enum_labels && nv >= 0 && nv < it.enum_count) {
                                std::snprintf(toast, sizeof(toast), "%s: %s", it.label, it.enum_labels[nv]);
                            } else {
                                std::snprintf(toast, sizeof(toast), "%s: %d", it.label, nv);
                            }
                        } else if (act == Action::PowerBack) {
                            menu_open = false;
                            cfg.save();
                            std::snprintf(toast, sizeof(toast), "Menü geschlossen");
                        }
                    } else {
                        switch (act) {
                            case Action::GridToggle:
                                cfg.grid_mode = (cfg.grid_mode + 1) % 4;
                                cfg.save();
                                std::snprintf(toast, sizeof(toast), "Raster: %s", kGridNames[cfg.grid_mode]);
                                break;
                            case Action::Photo:
                                send_fifo("capture");
                                std::snprintf(toast, sizeof(toast), "Foto ausgelöst");
                                break;
                            case Action::Video:
                                cfg.recording = !cfg.recording;
                                rec_start = now;
                                send_fifo(cfg.recording ? "rec 1" : "rec 0");
                                std::snprintf(toast, sizeof(toast), cfg.recording ? "Aufnahme gestartet" : "Aufnahme gestoppt");
                                break;
                            case Action::FreezeToggle: {
                                cfg.freeze_mode = (cfg.freeze_mode + 1) % 4;
                                char fcmd[32];
                                std::snprintf(fcmd, sizeof(fcmd), "testfreeze %d", cfg.freeze_mode);
                                send_fifo(fcmd);
                                std::snprintf(toast, sizeof(toast), "Standbild: %s",
                                              cfg.freeze_mode == 0 ? "Aus" : kFreezeNames[cfg.freeze_mode]);
                                break;
                            }
                            case Action::WbAuto:
                                cfg.wb_mode = 0;
                                send_fifo("wb 0");
                                std::snprintf(toast, sizeof(toast), "Weißabgleich: Auto");
                                break;
                            case Action::WbOnce:
                                cfg.wb_mode = 1;
                                send_fifo("onepushawb");
                                std::snprintf(toast, sizeof(toast), "Weißabgleich: Einzel-Abgleich");
                                break;
                            case Action::ExposureAuto:
                                cfg.ae_manual = 0;
                                send_fifo("3a 1");
                                std::snprintf(toast, sizeof(toast), "Belichtung: Auto (AE)");
                                break;
                            case Action::ExposureManual:
                                cfg.ae_manual = 1;
                                send_fifo("3a 0");
                                std::snprintf(toast, sizeof(toast), "Belichtung: Manuell (ME)");
                                break;
                            case Action::UpZoomIn: {
                                if (cfg.zoom_idx < 3) cfg.zoom_idx++;
                                char zcmd[32];
                                std::snprintf(zcmd, sizeof(zcmd), "zoom %d", cfg.zoom_idx);
                                send_fifo(zcmd);
                                std::snprintf(toast, sizeof(toast), "Zoom: %d.0x", cfg.zoom_idx + 1);
                                break;
                            }
                            case Action::DownZoomOut: {
                                if (cfg.zoom_idx > 0) cfg.zoom_idx--;
                                char zcmd[32];
                                std::snprintf(zcmd, sizeof(zcmd), "zoom %d", cfg.zoom_idx);
                                send_fifo(zcmd);
                                std::snprintf(toast, sizeof(toast), "Zoom: %d.0x", cfg.zoom_idx + 1);
                                break;
                            }
                            case Action::LeftMinus:
                            case Action::RightPlusOk: {
                                int nev = cfg.ev + ((act == Action::RightPlusOk) ? 1 : -1);
                                if (nev < -6) nev = -6;
                                if (nev > 6) nev = 6;
                                cfg.ev = nev;
                                char ecmd[32];
                                std::snprintf(ecmd, sizeof(ecmd), "ev %d", cfg.ev);
                                send_fifo(ecmd);
                                cfg.save();
                                std::snprintf(toast, sizeof(toast), "Belichtung (EV): %+d", cfg.ev);
                                break;
                            }
                            default:
                                std::snprintf(toast, sizeof(toast), "%s", action_name(act));
                                break;
                        }
                    }
                }
            }
        }

        if (dirty && fb_ok) {
            render_ui(fb, cfg, mi_ok, menu_open, menu_idx, menu_items, toast, rec_start);
        }
    }

    if (fb_ok) {
        fb.clear(0x00000000);
        fb.present();
    }
    for (auto& d : devs) close(d.fd);
    std::printf("yizhan_app exited cleanly.\n");
    return 0;
}
