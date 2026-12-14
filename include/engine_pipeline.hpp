#pragma once

#include "mi_loader.hpp"

class NativePipeline {
public:
    bool start(MiApi& mi, int res_idx = 7, const char* iq_path = "/bootconfig/iqfile/isp_api_415.bin");
    void stop();

    void set_scl_view(int zoom_idx, bool mirror_h, bool mirror_v);
    void set_nr_level(int nr);
    void set_brightness(int val);
    void set_contrast(int val);
    void set_saturation(int val);
    void set_ev(int ev);
    void set_ae_manual(bool manual);
    void set_flicker_50hz(bool is_50hz);
    void set_grayscale(bool gray);

    uint16_t cap_width() const { return cap_w_; }
    uint16_t cap_height() const { return cap_h_; }
    bool running() const { return started_; }

private:
    MiApi* mi_ = nullptr;
    bool started_ = false;
    uint16_t cap_w_ = 3840;
    uint16_t cap_h_ = 2160;
    int zoom_idx_ = 0;
    bool mirror_h_ = false;
    bool mirror_v_ = false;
    int nr_level_ = 1;
};
