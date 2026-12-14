#include "camera_ctrl.hpp"
#include "engine_pipeline.hpp"
#include "engine_recorder.hpp"
#include "engine_uvc.hpp"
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
    Noise,
    MirrorH,
    MirrorV,
    Flicker,
    Grayscale,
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
static const char* kGridNames[] = {"Aus", "Fadenkreuz", "Mess-Skala", "Vollraster"};
static const char* kProfileNames[] = {"Profil 1", "Profil 2", "Profil 3", "Profil 4"};

static void apply_direct_setting(const MenuItem& item, NativePipeline& pipe, const CameraSettings& cfg) {
    switch (item.id) {
        case SettingId::Brightness: pipe.set_brightness(*item.value); break;
        case SettingId::Contrast:   pipe.set_contrast(*item.value); break;
        case SettingId::Saturation: pipe.set_saturation(*item.value); break;
        case SettingId::Noise:      pipe.set_nr_level(*item.value); break;
        case SettingId::MirrorH:
        case SettingId::MirrorV:
            pipe.set_scl_view(cfg.zoom_idx, cfg.mirror_h != 0, cfg.mirror_v != 0);
            break;
        case SettingId::Flicker:    pipe.set_flicker_50hz(*item.value == 1); break;
        case SettingId::Grayscale:  pipe.set_grayscale(*item.value != 0); break;
        default: break;
    }
}

static void render_ui(Framebuffer& fb, const CameraSettings& cfg, bool menu_open, int menu_idx,
                      const std::vector<MenuItem>& items, const char* toast, time_t rec_start,
                      const char* sensor_name, bool frozen) {
    fb.clear(0x00000000);
    int w = static_cast<int>(fb.width());
    int h = static_cast<int>(fb.height());
    int cx = w / 2;
    int cy = h / 2;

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

    if (cfg.show_statusbar) {
        fb.fill_rect(24, 20, w - 48, 56, 0xCC101824);
        fb.fill_rect(24, 20, w - 48, 3, 0xFF00D4FF);
        char top[200];
        std::snprintf(top, sizeof(top),
                      "YIZHAN 4K NATIVE | %s | %s EV:%+d | Zoom:%d.0x | P%d:%s",
                      sensor_name ? sensor_name : "4K",
                      cfg.ae_manual ? "ME" : "AE",
                      cfg.ev,
                      cfg.zoom_idx + 1,
                      cfg.calib_profile + 1,
                      kGridNames[cfg.grid_mode % 4]);
        fb.draw_text(42, 38, top, 2, 0xFFFFFFFF);
        if (frozen) {
            int fx = cfg.recording ? (w - 460) : (w - 250);
            fb.fill_rect(fx, 28, 196, 40, 0xE00284C7);
            fb.draw_text(fx + 20, 38, "STANDBILD", 2, 0xFFFFFFFF);
        }
        if (cfg.recording) {
            int sec = static_cast<int>(std::time(nullptr) - rec_start);
            char rbuf[48];
            std::snprintf(rbuf, sizeof(rbuf), "REC %02d:%02d", sec / 60, sec % 60);
            fb.fill_rect(w - 250, 28, 200, 40, 0xE0C81D25);
            fb.draw_text(w - 234, 38, rbuf, 2, 0xFFFFFFFF);
        }
    }

    if (menu_open) {
        int mx = 36, my = 96, mw = 680, row_h = 40;
        int mh = 72 + static_cast<int>(items.size()) * row_h + 44;
        fb.fill_rect(mx, my, mw, mh, 0xE6101824);
        fb.draw_rect_border(mx, my, mw, mh, 2, 0xFF00D4FF);
        fb.draw_text(mx + 20, my + 18, "Mikroskop-Engine (Nativ)", 3, 0xFFFFD166);
        for (size_t i = 0; i < items.size(); ++i) {
            int ry = my + 64 + static_cast<int>(i) * row_h;
            bool sel = (static_cast<int>(i) == menu_idx);
            if (sel) fb.fill_rect(mx + 12, ry - 4, mw - 24, row_h - 4, 0xCC1E3A5F);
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
        fb.draw_text(mx + 20, my + mh - 32, "Hoch/Runter: Wählen | -/+: Ändern | Menü: Schließen", 2, 0xFF94A3B8);
    }

    if (toast && toast[0] != '\0') {
        int tw = 640, tx = (w - tw) / 2, ty = h - 96;
        fb.fill_rect(tx, ty, tw, 48, 0xDD0F172A);
        fb.draw_rect_border(tx, ty, tw, 48, 2, 0xFFFFD166);
        fb.draw_text(tx + 24, ty + 14, toast, 2, 0xFFFFD166);
    }
    fb.present();
}

static int run_probe() {
    std::printf("=== YIZHAN 4K Native Engine (Option A - Probe) ===\n");
    MiApi mi;
    mi.load_all(true);
    std::printf("Symbols resolved: %d/%d\n", mi.resolved_count(), mi.total_count());
    if (!mi.sys_init || !mi.sys_exit || !mi.snr_query_res_count || !mi.snr_get_res) return 1;

    if (mi.sys_init(0) != 0) return 2;
    if (mi.sys_get_version) {
        MI_SYS_Version_t ver{};
        if (mi.sys_get_version(0, &ver) == 0) {
            ver.u8Version[sizeof(ver.u8Version) - 1] = '\0';
            std::printf("MI_SYS Version: %s\n", reinterpret_cast<const char*>(ver.u8Version));
        }
    }
    if (mi.snr_set_plane_mode) mi.snr_set_plane_mode(0, 0);

    MI_U32 res_count = 0;
    MI_S32 rc = mi.snr_query_res_count(0, &res_count);
    std::printf("MI_SNR_QueryResCount(0): rc=%d count=%u\n", rc, res_count);
    for (MI_U32 i = 0; i < res_count && i < 32; ++i) {
        MI_SNR_Res_t res{};
        if (mi.snr_get_res(0, static_cast<MI_U8>(i), &res) == 0) {
            res.strResDesc[sizeof(res.strResDesc) - 1] = '\0';
            std::printf("  Mode[%2u]: %ux%u @ %u..%u fps | %s\n",
                        i, res.stOutputSize.u16Width, res.stOutputSize.u16Height,
                        res.u32MinFps, res.u32MaxFps, res.strResDesc);
        }
    }
    mi.sys_exit(0);
    return 0;
}

static int run_live(int res_idx, int duration_sec, bool enable_uvc) {
    std::signal(SIGINT, on_signal);
    std::signal(SIGTERM, on_signal);

    std::printf("=== YIZHAN 4K Native Engine (Option A - Meilenstein 2) ===\n");
    MiApi mi;
    mi.load_all(false);
    std::printf("Symbols resolved: %d/%d\n", mi.resolved_count(), mi.total_count());

    NativePipeline pipe;
    if (!pipe.start(mi, res_idx)) {
        std::printf("ERROR: NativePipeline failed to start\n");
        return 1;
    }
    NativeRecorder recorder;
    NativeUvcStreamer uvc;
    if (enable_uvc) {
        uvc.start(mi, pipe.cap_width(), pipe.cap_height(), "/dev/video0");
    }

    CameraSettings cfg;
    cfg.load();
    pipe.set_scl_view(cfg.zoom_idx, cfg.mirror_h != 0, cfg.mirror_v != 0);
    pipe.set_nr_level(cfg.nr_level);
    pipe.set_flicker_50hz(cfg.flicker_50hz == 1);
    pipe.set_grayscale(cfg.effect_mode == 1);

    Framebuffer fb;
    bool fb_ok = fb.open_fb("/dev/fb0");

    struct InputDev { int fd; bool is_ir; };
    std::vector<InputDev> devs;
    std::vector<pollfd> pfds;
    for (int i = 0; i < 6; ++i) {
        char path[32];
        std::snprintf(path, sizeof(path), "/dev/input/event%d", i);
        int fd = open(path, O_RDONLY | O_NONBLOCK);
        if (fd >= 0) {
            char name[128] = "unknown";
            ioctl(fd, EVIOCGNAME(sizeof(name)), name);
            devs.push_back({fd, std::strstr(name, "ir") != nullptr});
            pfds.push_back({fd, POLLIN, 0});
        }
    }

    int gray_flag = (cfg.effect_mode == 1) ? 1 : 0;
    std::vector<MenuItem> menu_items = {
        {SettingId::Brightness,   "Helligkeit",      &cfg.brightness,     0, 100, 5, nullptr,       0},
        {SettingId::Contrast,     "Kontrast",        &cfg.contrast,       0, 100, 5, nullptr,       0},
        {SettingId::Saturation,   "Sättigung",       &cfg.saturation,     0, 127, 5, nullptr,       0},
        {SettingId::Noise,        "Rauschminderung", &cfg.nr_level,       0, 3,   1, nullptr,       0},
        {SettingId::MirrorH,      "Spiegeln H",      &cfg.mirror_h,       0, 1,   1, kOnOff,        2},
        {SettingId::MirrorV,      "Spiegeln V",      &cfg.mirror_v,       0, 1,   1, kOnOff,        2},
        {SettingId::Flicker,      "Netzfrequenz",    &cfg.flicker_50hz,   0, 1,   1, kFlicker,      2},
        {SettingId::Grayscale,    "Schwarz/Weiß",    &gray_flag,          0, 1,   1, kOnOff,        2},
        {SettingId::Grid,         "Overlay-Raster",  &cfg.grid_mode,      0, 3,   1, kGridNames,    4},
        {SettingId::CalibProfile, "Kalibr.-Profil",  &cfg.calib_profile,  0, 3,   1, kProfileNames, 4},
        {SettingId::PxPerMm,      "Profil px/mm",    &cfg.calib_px_mm[cfg.calib_profile], 20, 1200, 10, nullptr, 0},
        {SettingId::StatusBar,    "Statusleiste",    &cfg.show_statusbar, 0, 1,   1, kOnOff,        2},
    };

    bool menu_open = false;
    int menu_idx = 0;
    time_t rec_start = 0;
    char toast[96] = "Native Engine aktiv (ohne cardv)";
    time_t start_time = std::time(nullptr);
    time_t toast_until = start_time + 3;
    time_t last_sec = start_time;

    if (fb_ok) render_ui(fb, cfg, menu_open, menu_idx, menu_items, toast, rec_start, pipe.sensor_name(), pipe.frozen());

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
                    // Im Live-Bild lösen ◀/🎥 und OK/📷/▶ auf den Gehäusetasten Video bzw. Foto aus
                    if (!menu_open && !devs[i].is_ir) {
                        if (act == Action::LeftMinus) act = Action::Video;
                        else if (act == Action::RightPlusOk) act = Action::Photo;
                    }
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
                            int nv = *it.value + ((act == Action::RightPlusOk) ? it.step : -it.step);
                            if (nv < it.min_v) nv = it.min_v;
                            if (nv > it.max_v) nv = it.max_v;
                            *it.value = nv;
                            if (it.id == SettingId::Grayscale) cfg.effect_mode = gray_flag ? 1 : 0;
                            if (it.id == SettingId::CalibProfile) {
                                for (auto& m : menu_items) {
                                    if (m.id == SettingId::PxPerMm) m.value = &cfg.calib_px_mm[cfg.calib_profile];
                                }
                            }
                            apply_direct_setting(it, pipe, cfg);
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
                            case Action::Photo: {
                                std::string path;
                                bool ok = recorder.capture_photo(mi, pipe.cap_width(), pipe.cap_height(), "/mnt/mmc/DCIM", &path);
                                std::snprintf(toast, sizeof(toast), ok ? "4K Foto gespeichert" : "Foto fehlgeschlagen");
                                break;
                            }
                            case Action::Video:
                                if (!recorder.is_recording()) {
                                    std::string path;
                                    if (recorder.start_recording(mi, pipe.cap_width(), pipe.cap_height(), 20000000, "/mnt/mmc/DCIM", &path)) {
                                        cfg.recording = true;
                                        rec_start = now;
                                        std::snprintf(toast, sizeof(toast), "4K Aufnahme gestartet");
                                    } else {
                                        std::snprintf(toast, sizeof(toast), "Aufnahme-Fehler");
                                    }
                                } else {
                                    recorder.stop_recording();
                                    cfg.recording = false;
                                    std::snprintf(toast, sizeof(toast), "Aufnahme gespeichert");
                                }
                                break;
                            case Action::FreezeToggle: {
                                bool next = !pipe.frozen();
                                bool ok = pipe.set_freeze(next);
                                std::snprintf(toast, sizeof(toast),
                                              ok ? (next ? "Standbild EIN" : "Standbild AUS")
                                                 : "Standbild nicht verfügbar");
                                break;
                            }
                            case Action::ExposureAuto:
                                cfg.ae_manual = 0;
                                pipe.set_ae_manual(false);
                                std::snprintf(toast, sizeof(toast), "Belichtung: Auto (AE)");
                                break;
                            case Action::ExposureManual:
                                cfg.ae_manual = 1;
                                pipe.set_ae_manual(true);
                                std::snprintf(toast, sizeof(toast), "Belichtung: Manuell (ME)");
                                break;
                            case Action::UpZoomIn:
                                if (cfg.zoom_idx < 3) cfg.zoom_idx++;
                                pipe.set_scl_view(cfg.zoom_idx, cfg.mirror_h != 0, cfg.mirror_v != 0);
                                std::snprintf(toast, sizeof(toast), "Zoom: %d.0x", cfg.zoom_idx + 1);
                                break;
                            case Action::DownZoomOut:
                                if (cfg.zoom_idx > 0) cfg.zoom_idx--;
                                pipe.set_scl_view(cfg.zoom_idx, cfg.mirror_h != 0, cfg.mirror_v != 0);
                                std::snprintf(toast, sizeof(toast), "Zoom: %d.0x", cfg.zoom_idx + 1);
                                break;
                            case Action::LeftMinus:
                            case Action::RightPlusOk:
                                cfg.ev += (act == Action::RightPlusOk) ? 1 : -1;
                                if (cfg.ev < -6) cfg.ev = -6;
                                if (cfg.ev > 6) cfg.ev = 6;
                                pipe.set_ev(cfg.ev);
                                cfg.save();
                                std::snprintf(toast, sizeof(toast), "Belichtung (EV): %+d", cfg.ev);
                                break;
                            default:
                                std::snprintf(toast, sizeof(toast), "%s", action_name(act));
                                break;
                        }
                    }
                }
            }
        }

        if (dirty && fb_ok) render_ui(fb, cfg, menu_open, menu_idx, menu_items, toast, rec_start, pipe.sensor_name(), pipe.frozen());
    }

    uvc.stop();
    recorder.stop_recording();
    if (fb_ok) { fb.clear(0x00000000); fb.present(); }
    for (auto& d : devs) close(d.fd);
    pipe.stop();
    std::printf("yizhan_engine exited cleanly.\n");
    return 0;
}

int main(int argc, char** argv) {
    std::setvbuf(stdout, nullptr, _IONBF, 0);
    bool probe_only = false;
    bool enable_uvc = true;
    int res_idx = -1;
    int duration_sec = 0;
    for (int i = 1; i < argc; ++i) {
        if (std::strcmp(argv[i], "--probe") == 0) probe_only = true;
        else if (std::strcmp(argv[i], "--no-uvc") == 0) enable_uvc = false;
        else if (std::strcmp(argv[i], "--res") == 0 && i + 1 < argc) res_idx = std::atoi(argv[++i]);
        else if (std::strcmp(argv[i], "--duration") == 0 && i + 1 < argc) duration_sec = std::atoi(argv[++i]);
        else if (std::strcmp(argv[i], "--help") == 0) {
            std::printf("Usage: yizhan_engine [--probe | --run] [--no-uvc] [--res N] [--duration SEC]\n");
            return 0;
        }
    }
    return probe_only ? run_probe() : run_live(res_idx, duration_sec, enable_uvc);
}
