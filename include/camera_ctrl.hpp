#pragma once

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <dlfcn.h>
#include <fcntl.h>
#include <unistd.h>
#include <vector>

class MiLibLoader {
public:
    int load_all(bool verbose = true) {
        const char* preloads[] = {
            "libcam_os_wrapper.so",
            "libcam_fs_wrapper.so",
            "libispalgo.so",
            "libcus3a.so",
            "libsigma3a.so",
            "libmi_common.so"
        };
        for (const char* lib : preloads) {
            void* h = dlopen(lib, RTLD_LAZY | RTLD_GLOBAL);
            if (verbose) std::printf("  preload(%s): %s\n", lib, h ? "OK" : dlerror());
            if (h) handles_.push_back(h);
        }

        const char* mi_libs[] = {
            "libmi_sys.so",
            "libmi_sensor.so",
            "libmi_isp.so",
            "libmi_disp.so",
            "libmi_venc.so"
        };
        int ok = 0;
        for (const char* lib : mi_libs) {
            void* h = dlopen(lib, RTLD_LAZY | RTLD_GLOBAL);
            if (verbose) std::printf("  dlopen(%s): %s\n", lib, h ? "OK" : dlerror());
            if (h) {
                ok++;
                handles_.push_back(h);
            }
        }
        return ok;
    }

    ~MiLibLoader() {
        for (void* h : handles_) dlclose(h);
    }

private:
    std::vector<void*> handles_;
};

struct CameraSettings {
    int brightness = 50;     // 0..100
    int contrast = 50;       // 0..100
    int saturation = 50;     // 0..127
    int sharpness = 60;      // 0..1000
    int ev = 0;              // -6..+6
    int nr_level = 1;        // 0..3
    int mirror_h = 0;        // 0=Aus, 1=Ein (Mirror 0/1)
    int mirror_v = 0;        // 0=Aus, 1=Ein (Flip 0/1)
    int flicker_50hz = 1;    // 1=50Hz, 0=60Hz
    int effect_mode = 0;     // 0=Normal, 1=S/W, 2=Negativ
    int wb_mode = 0;         // 0=Auto, 1=Once
    int ae_manual = 0;       // 0=Auto (AE), 1=Manuell (ME)
    int zoom_idx = 0;        // 0=1.0x, 1=2.0x, 2=3.0x, 3=4.0x
    int grid_mode = 1;       // 0=Aus, 1=Fadenkreuz, 2=Mess-Skala, 3=Vollraster
    int calib_profile = 1;   // 0..3 -> Profil 1..4
    int calib_px_mm[4] = {80, 120, 240, 480}; // px pro mm je Profil
    int show_statusbar = 1;  // 0=Aus, 1=Ein

    int active_px_per_mm() const {
        int idx = (calib_profile >= 0 && calib_profile < 4) ? calib_profile : 0;
        return calib_px_mm[idx] > 10 ? calib_px_mm[idx] : 120;
    }

    // Laufzeit-Status (nicht gespeichert)
    bool recording = false;
    int freeze_mode = 0;     // 0=Aus, 1=Standbild, 2=Links, 3=Rechts

    void load(const char* path = "/customer/yizhan_app.cfg") {
        FILE* f = std::fopen(path, "r");
        if (!f && std::strcmp(path, "/customer/yizhan_app.cfg") == 0) {
            f = std::fopen("/mnt/mmc/custom/yizhan_app.cfg", "r");
        }
        if (!f) return;
        char line[128];
        while (std::fgets(line, sizeof(line), f)) {
            char k[64];
            int v = 0;
            if (std::sscanf(line, "%63[^=]=%d", k, &v) == 2) {
                if (std::strcmp(k, "brightness") == 0) brightness = v;
                else if (std::strcmp(k, "contrast") == 0) contrast = v;
                else if (std::strcmp(k, "saturation") == 0) saturation = v;
                else if (std::strcmp(k, "sharpness") == 0) sharpness = v;
                else if (std::strcmp(k, "ev") == 0) ev = v;
                else if (std::strcmp(k, "nr_level") == 0) nr_level = v;
                else if (std::strcmp(k, "mirror_h") == 0) mirror_h = v;
                else if (std::strcmp(k, "mirror_v") == 0) mirror_v = v;
                else if (std::strcmp(k, "flicker_50hz") == 0) flicker_50hz = v;
                else if (std::strcmp(k, "effect_mode") == 0) effect_mode = v;
                else if (std::strcmp(k, "calib_profile") == 0 && v >= 0 && v < 4) calib_profile = v;
                else if (std::strcmp(k, "calib_px_mm0") == 0) calib_px_mm[0] = v;
                else if (std::strcmp(k, "calib_px_mm1") == 0) calib_px_mm[1] = v;
                else if (std::strcmp(k, "calib_px_mm2") == 0) calib_px_mm[2] = v;
                else if (std::strcmp(k, "calib_px_mm3") == 0) calib_px_mm[3] = v;
                else if (std::strcmp(k, "px_per_mm") == 0) calib_px_mm[1] = v;
                else if (std::strcmp(k, "grid_mode") == 0) grid_mode = v;
                else if (std::strcmp(k, "show_statusbar") == 0) show_statusbar = v;
            }
        }
        std::fclose(f);
    }

    void save(const char* path = "/customer/yizhan_app.cfg") const {
        FILE* f = std::fopen(path, "w");
        if (!f) return;
        std::fprintf(f, "brightness=%d\n", brightness);
        std::fprintf(f, "contrast=%d\n", contrast);
        std::fprintf(f, "saturation=%d\n", saturation);
        std::fprintf(f, "sharpness=%d\n", sharpness);
        std::fprintf(f, "ev=%d\n", ev);
        std::fprintf(f, "nr_level=%d\n", nr_level);
        std::fprintf(f, "mirror_h=%d\n", mirror_h);
        std::fprintf(f, "mirror_v=%d\n", mirror_v);
        std::fprintf(f, "flicker_50hz=%d\n", flicker_50hz);
        std::fprintf(f, "effect_mode=%d\n", effect_mode);
        std::fprintf(f, "calib_profile=%d\n", calib_profile);
        std::fprintf(f, "calib_px_mm0=%d\n", calib_px_mm[0]);
        std::fprintf(f, "calib_px_mm1=%d\n", calib_px_mm[1]);
        std::fprintf(f, "calib_px_mm2=%d\n", calib_px_mm[2]);
        std::fprintf(f, "calib_px_mm3=%d\n", calib_px_mm[3]);
        std::fprintf(f, "grid_mode=%d\n", grid_mode);
        std::fprintf(f, "show_statusbar=%d\n", show_statusbar);
        std::fclose(f);
    }
};

inline bool send_fifo(const char* cmd) {
    int fd = open("/tmp/cardv_fifo", O_WRONLY | O_NONBLOCK);
    if (fd < 0) return false;
    char buf[192];
    int len = std::snprintf(buf, sizeof(buf), "%s\n", cmd);
    ssize_t w = write(fd, buf, static_cast<size_t>(len));
    close(fd);
    return w == len;
}
