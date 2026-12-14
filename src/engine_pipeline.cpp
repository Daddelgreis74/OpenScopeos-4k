#include "engine_pipeline.hpp"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <unistd.h>

static bool mi_chk(const char* name, MI_S32 rc) {
    if (rc != 0) {
        std::printf("[ERR] %s failed: %d (0x%08x)\n", name, rc, static_cast<unsigned>(rc));
        return false;
    }
    return true;
}

static bool try_enable_sensor(MiApi& mi, int preferred_res) {
    if (mi.snr_disable) mi.snr_disable(0);
    if (mi.snr_set_plane_mode) mi.snr_set_plane_mode(0, 0);

    MI_U32 cnt = 0;
    if (!mi.snr_query_res_count || mi.snr_query_res_count(0, &cnt) != 0 || cnt == 0) {
        return false;
    }

    int chosen = -1;
    if (preferred_res >= 0 && static_cast<MI_U32>(preferred_res) < cnt) {
        chosen = preferred_res;
    } else {
        for (MI_U32 i = 0; i < cnt && i < 32; ++i) {
            MI_SNR_Res_t r{};
            if (mi.snr_get_res && mi.snr_get_res(0, static_cast<MI_U8>(i), &r) == 0) {
                if (r.stOutputSize.u16Width >= 3840 && r.u32MaxFps >= 30) {
                    chosen = static_cast<int>(i);
                    break;
                }
            }
        }
        if (chosen < 0) chosen = 0;
    }

    if (mi.snr_set_res(0, static_cast<MI_U8>(chosen)) == 0 && mi.snr_enable(0) == 0) {
        std::printf("[PIPE] MI_SNR enabled with Mode[%d] (total %u modes)\n", chosen, cnt);
        return true;
    }
    for (MI_U32 i = 0; i < cnt && i < 8; ++i) {
        if (static_cast<int>(i) == chosen) continue;
        if (mi.snr_set_res(0, static_cast<MI_U8>(i)) == 0 && mi.snr_enable(0) == 0) {
            std::printf("[PIPE] MI_SNR enabled with fallback Mode[%u]\n", i);
            return true;
        }
    }
    return false;
}

bool NativePipeline::start(MiApi& mi, int res_idx, const char* iq_path) {
    mi_ = &mi;
    if (!mi.sys_init || !mi.snr_set_res || !mi.snr_enable || !mi.snr_get_plane_info ||
        !mi.vif_create_dev_group || !mi.isp_create_dev || !mi.scl_create_dev ||
        !mi.disp_set_pub_attr || !mi.hdmi_open || !mi.sys_bind2) {
        std::printf("[ERR] NativePipeline: missing required MI symbols\n");
        return false;
    }

    if (!mi_chk("MI_SYS_Init", mi.sys_init(0))) return false;

    const char* active_iq = iq_path ? iq_path : "/bootconfig/iqfile/isp_api_415.bin";
    bool snr_ok = try_enable_sensor(mi, res_idx);
    if (!snr_ok) {
        struct SensorCand { const char* mod; const char* ko; const char* iq; };
        const SensorCand cands[] = {
            {"drv_ms_cus_gc8613_MIPI",  "/bootconfig/modules/4.9.227/gc8613_MIPI.ko",  "/bootconfig/iqfile/isp_api_8613.bin"},
            {"drv_ms_cus_imx317_MIPI",  "/bootconfig/modules/4.9.227/imx317_MIPI.ko",  "/bootconfig/iqfile/isp_api_317.bin"},
            {"drv_ms_cus_OS08A10_MIPI", "/bootconfig/modules/4.9.227/OS08A10_MIPI.ko", "/bootconfig/iqfile/isp_api_08A10.bin"},
        };
        const char* prev_mod = "drv_ms_cus_imx415_MIPI";
        for (const auto& c : cands) {
            char cmd[192];
            std::snprintf(cmd, sizeof(cmd), "rmmod %s 2>/dev/null; insmod %s chmap=1 lane_num=4", prev_mod, c.ko);
            std::printf("[PIPE] Probing sensor: %s\n", c.ko);
            int irc = std::system(cmd);
            prev_mod = c.mod;
            if (irc == 0) {
                usleep(100000);
                if (try_enable_sensor(mi, -1)) {
                    active_iq = c.iq;
                    snr_ok = true;
                    std::printf("[PIPE] Auto-detected %s -> IQ %s\n", c.ko, active_iq);
                    break;
                }
            }
        }
    }
    if (!snr_ok) {
        std::printf("[ERR] No supported MIPI sensor responded!\n");
        mi.sys_exit(0);
        return false;
    }

    MI_SNR_PADInfo_t pad{};
    if (mi.snr_get_pad_info) mi.snr_get_pad_info(0, &pad);

    MI_SNR_PlaneInfo_t plane{};
    if (!mi_chk("MI_SNR_GetPlaneInfo", mi.snr_get_plane_info(0, 0, &plane))) {
        stop();
        return false;
    }
    cap_w_ = plane.stCapRect.u16Width ? plane.stCapRect.u16Width : 3840;
    cap_h_ = plane.stCapRect.u16Height ? plane.stCapRect.u16Height : 2160;
    uint32_t bayer_pix = (plane.eBayerId < E_MI_SYS_PIXEL_BAYERID_MAX)
        ? (E_MI_SYS_PIXEL_FRAME_RGB_BAYER_BASE + plane.ePixPrecision * E_MI_SYS_PIXEL_BAYERID_MAX + plane.eBayerId)
        : plane.ePixel;

    std::printf("[PIPE] Sensor %s: %ux%u bayerPix=%u\n", plane.s8SensorName, cap_w_, cap_h_, bayer_pix);

    // Sensor-Anzeigename aus s8SensorName ableiten (z.B. "gc8613_MIPI" -> "GC8613")
    {
        const char* raw = reinterpret_cast<const char*>(plane.s8SensorName);
        size_t len = 0;
        while (raw[len] != '\0' && len < sizeof(sensor_name_) - 1) {
            char ch = raw[len];
            if (ch >= 'a' && ch <= 'z') ch = static_cast<char>(ch - 'a' + 'A');
            sensor_name_[len++] = ch;
        }
        sensor_name_[len] = '\0';
        char* mipi = std::strstr(sensor_name_, "_MIPI");
        if (mipi) *mipi = '\0';
        if (sensor_name_[0] == '\0') std::snprintf(sensor_name_, sizeof(sensor_name_), "4K");
    }

    // 1. VIF
    MI_VIF_GroupAttr_t vgrp{};
    vgrp.eIntfMode = E_MI_VIF_MODE_MIPI;
    vgrp.eWorkMode = E_MI_VIF_WORK_MODE_1MULTIPLEX;
    vgrp.eHDRType = E_MI_VIF_HDR_TYPE_OFF;
    vgrp.eClkEdge = E_MI_VIF_CLK_EDGE_DOUBLE;
    if (!mi_chk("MI_VIF_CreateDevGroup", mi.vif_create_dev_group(0, &vgrp))) { stop(); return false; }

    MI_VIF_DevAttr_t vdev{};
    vdev.eInputPixel = bayer_pix;
    vdev.stInputRect = plane.stCapRect;
    if (!mi_chk("MI_VIF_SetDevAttr", mi.vif_set_dev_attr(0, &vdev))) { stop(); return false; }
    if (!mi_chk("MI_VIF_EnableDev", mi.vif_enable_dev(0))) { stop(); return false; }

    MI_VIF_OutputPortAttr_t vport{};
    vport.stCapRect = plane.stCapRect;
    vport.stDestSize = {cap_w_, cap_h_};
    vport.ePixFormat = bayer_pix;
    vport.eFrameRate = E_MI_VIF_FRAMERATE_FULL;
    if (!mi_chk("MI_VIF_SetOutputPortAttr", mi.vif_set_out_attr(0, 0, &vport))) { stop(); return false; }
    if (!mi_chk("MI_VIF_EnableOutputPort", mi.vif_enable_out(0, 0))) { stop(); return false; }

    // 2. ISP
    MI_ISP_DevAttr_t idattr{1};
    if (!mi_chk("MI_ISP_CreateDevice", mi.isp_create_dev(0, &idattr))) { stop(); return false; }

    MI_ISP_ChannelAttr_t ichn{};
    ichn.u32SensorBindId = 1;
    if (!mi_chk("MI_ISP_CreateChannel", mi.isp_create_chn(0, 0, &ichn))) { stop(); return false; }

    MI_ISP_ChnParam_t iparam{};
    iparam.e3DNRLevel = static_cast<uint32_t>(nr_level_);
    if (!mi_chk("MI_ISP_SetChnParam", mi.isp_set_chn_param(0, 0, &iparam))) { stop(); return false; }
    if (!mi_chk("MI_ISP_StartChannel", mi.isp_start_chn(0, 0))) { stop(); return false; }

    MI_ISP_OutPortParam_t ioport{};
    ioport.ePixelFormat = E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420;
    if (!mi_chk("MI_ISP_SetOutputPortParam", mi.isp_set_out_param(0, 0, 0, &ioport))) { stop(); return false; }
    if (!mi_chk("MI_ISP_EnableOutputPort", mi.isp_enable_out(0, 0, 0))) { stop(); return false; }

    MI_SYS_ChnPort_t vif_port{E_MI_MODULE_ID_VIF, 0, 0, 0};
    MI_SYS_ChnPort_t isp_in{E_MI_MODULE_ID_ISP, 0, 0, 0};
    if (!mi_chk("Bind VIF->ISP", mi.sys_bind2(0, &vif_port, &isp_in, 30, 30, E_MI_SYS_BIND_TYPE_REALTIME, 0))) {
        stop(); return false;
    }

    // 3. SCL (Port 1 -> 1920x1080 HDMI)
    MI_SCL_DevAttr_t sdev{0x0f};
    if (!mi_chk("MI_SCL_CreateDevice", mi.scl_create_dev(0, &sdev))) { stop(); return false; }

    MI_SCL_ChannelAttr_t schn{};
    if (!mi_chk("MI_SCL_CreateChannel", mi.scl_create_chn(0, 0, &schn))) { stop(); return false; }

    MI_SCL_ChnParam_t sparam{E_MI_SYS_ROTATE_NONE};
    if (!mi_chk("MI_SCL_SetChnParam", mi.scl_set_chn_param(0, 0, &sparam))) { stop(); return false; }
    if (!mi_chk("MI_SCL_StartChannel", mi.scl_start_chn(0, 0))) { stop(); return false; }

    MI_SCL_OutPortParam_t soport0{};
    soport0.stSCLOutCropRect = {0, 0, cap_w_, cap_h_};
    soport0.stSCLOutputSize = {cap_w_, cap_h_};
    soport0.ePixelFormat = E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420;
    soport0.eCompressMode = E_MI_SYS_COMPRESS_MODE_NONE;
    if (!mi_chk("MI_SCL_SetOutputPortParam[0]", mi.scl_set_out_param(0, 0, 0, &soport0))) { stop(); return false; }
    if (!mi_chk("MI_SCL_EnableOutputPort[0]", mi.scl_enable_out(0, 0, 0))) { stop(); return false; }

    MI_SYS_ChnPort_t scl_port0{E_MI_MODULE_ID_SCL, 0, 0, 0};
    if (mi.sys_set_depth) mi.sys_set_depth(0, &scl_port0, 0, 4);

    MI_SCL_OutPortParam_t soport{};
    soport.stSCLOutCropRect = {0, 0, cap_w_, cap_h_};
    soport.stSCLOutputSize = {1920, 1080};
    soport.ePixelFormat = E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420;
    soport.eCompressMode = E_MI_SYS_COMPRESS_MODE_NONE;
    if (!mi_chk("MI_SCL_SetOutputPortParam[1]", mi.scl_set_out_param(0, 0, 1, &soport))) { stop(); return false; }
    if (!mi_chk("MI_SCL_EnableOutputPort[1]", mi.scl_enable_out(0, 0, 1))) { stop(); return false; }

    MI_SYS_ChnPort_t scl_port1{E_MI_MODULE_ID_SCL, 0, 0, 1};
    if (mi.sys_set_depth) mi.sys_set_depth(0, &scl_port1, 0, 4);

    MI_SYS_ChnPort_t isp_out{E_MI_MODULE_ID_ISP, 0, 0, 0};
    MI_SYS_ChnPort_t scl_in{E_MI_MODULE_ID_SCL, 0, 0, 0};
    if (!mi_chk("Bind ISP->SCL", mi.sys_bind2(0, &isp_out, &scl_in, 30, 30, E_MI_SYS_BIND_TYPE_REALTIME, 0))) {
        stop(); return false;
    }

    // 4. DISP (1080p60 HDMI)
    MI_DISP_PubAttr_t dpub{};
    dpub.u32BgColor = 0x800080;
    dpub.eIntfType = E_MI_DISP_INTF_HDMI;
    dpub.eIntfSync = E_MI_DISP_OUTPUT_1080P60;
    if (!mi_chk("MI_DISP_SetPubAttr", mi.disp_set_pub_attr(0, &dpub))) { stop(); return false; }
    if (!mi_chk("MI_DISP_Enable", mi.disp_enable(0))) { stop(); return false; }
    if (!mi_chk("MI_DISP_BindVideoLayer", mi.disp_bind_layer(0, 0))) { stop(); return false; }

    MI_DISP_VideoLayerAttr_t dlayer{};
    dlayer.stVidLayerDispWin = {0, 0, 1920, 1080};
    dlayer.stVidLayerSize = {1920, 0, 1080, 0};
    dlayer.ePixFormat = E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420;
    if (!mi_chk("MI_DISP_SetVideoLayerAttr", mi.disp_set_layer_attr(0, &dlayer))) { stop(); return false; }
    if (!mi_chk("MI_DISP_EnableVideoLayer", mi.disp_enable_layer(0))) { stop(); return false; }

    MI_DISP_InputPortAttr_t dport{};
    dport.stDispWin = {0, 0, 1920, 1080};
    dport.u16SrcWidth = 1920;
    dport.u16SrcHeight = 1080;
    if (!mi_chk("MI_DISP_SetInputPortAttr", mi.disp_set_port_attr(0, 0, &dport))) { stop(); return false; }
    if (!mi_chk("MI_DISP_EnableInputPort", mi.disp_enable_port(0, 0))) { stop(); return false; }
    if (mi.disp_set_sync_mode) mi.disp_set_sync_mode(0, 0, E_MI_DISP_SYNC_MODE_FREE_RUN);

    MI_SYS_ChnPort_t disp_in{E_MI_MODULE_ID_DISP, 0, 0, 0};
    if (!mi_chk("Bind SCL->DISP", mi.sys_bind2(0, &scl_port1, &disp_in, 30, 30, E_MI_SYS_BIND_TYPE_FRAME_BASE, 0))) {
        stop(); return false;
    }

    // 5. HDMI
    if (mi.hdmi_init) {
        MI_HDMI_InitParam_t hinit{};
        mi.hdmi_init(&hinit);
    }
    if (mi_chk("MI_HDMI_Open", mi.hdmi_open(E_MI_HDMI_ID_0))) {
        MI_HDMI_Attr_t hattr{};
        if (mi.hdmi_get_attr) mi.hdmi_get_attr(E_MI_HDMI_ID_0, &hattr);
        hattr.stVideoAttr.bEnableVideo = 1;
        hattr.stVideoAttr.eTimingType = E_MI_HDMI_TIMING_1080_60P;
        hattr.stVideoAttr.eOutputMode = E_MI_HDMI_OUTPUT_MODE_HDMI;
        hattr.stVideoAttr.eColorType = E_MI_HDMI_COLOR_TYPE_YCBCR444;
        hattr.stVideoAttr.eDeepColorMode = E_MI_HDMI_DEEP_COLOR_24BIT;
        hattr.stAudioAttr.bEnableAudio = 0;
        if (mi.hdmi_set_attr) mi_chk("MI_HDMI_SetAttr", mi.hdmi_set_attr(E_MI_HDMI_ID_0, &hattr));
        if (mi.hdmi_start) mi_chk("MI_HDMI_Start", mi.hdmi_start(E_MI_HDMI_ID_0));
    }

    // 6. 3A & IQ Tuning
    if (mi.cus3a_init) mi.cus3a_init();
    if (mi.cus3a_get_status) {
        uint32_t st[3] = {0, 0, 0};
        for (int i = 0; i < 80; ++i) {
            mi.cus3a_get_status(0, 0, st);
            if (st[0] == 1 && st[1] == 1) break;
            usleep(10000);
        }
    }
    if (mi.isp_load_bin && active_iq) {
        char path_buf[256];
        std::snprintf(path_buf, sizeof(path_buf), "%s", active_iq);
        mi_chk("MI_ISP_API_CmdLoadBinFile", mi.isp_load_bin(0, 0, path_buf, MI_IQ_USER_KEY));
    }

    started_ = true;
    std::printf("[PIPE] Native %s -> ISP -> SCL -> HDMI 1080p60 active!\n", sensor_name_);
    return true;
}

void NativePipeline::stop() {
    if (!mi_) return;
    if (mi_->hdmi_stop) mi_->hdmi_stop(E_MI_HDMI_ID_0);
    if (mi_->hdmi_close) mi_->hdmi_close(E_MI_HDMI_ID_0);

    MI_SYS_ChnPort_t vif_port{E_MI_MODULE_ID_VIF, 0, 0, 0};
    MI_SYS_ChnPort_t isp_in{E_MI_MODULE_ID_ISP, 0, 0, 0};
    MI_SYS_ChnPort_t isp_out{E_MI_MODULE_ID_ISP, 0, 0, 0};
    MI_SYS_ChnPort_t scl_in{E_MI_MODULE_ID_SCL, 0, 0, 0};
    MI_SYS_ChnPort_t scl_port1{E_MI_MODULE_ID_SCL, 0, 0, 1};
    MI_SYS_ChnPort_t disp_in{E_MI_MODULE_ID_DISP, 0, 0, 0};

    if (mi_->sys_unbind) {
        mi_->sys_unbind(0, &scl_port1, &disp_in);
        mi_->sys_unbind(0, &isp_out, &scl_in);
        mi_->sys_unbind(0, &vif_port, &isp_in);
    }

    if (mi_->disp_disable_port) mi_->disp_disable_port(0, 0);
    if (mi_->disp_disable_layer) mi_->disp_disable_layer(0);
    if (mi_->disp_unbind_layer) mi_->disp_unbind_layer(0, 0);
    if (mi_->disp_disable) mi_->disp_disable(0);

    if (mi_->scl_disable_out) {
        mi_->scl_disable_out(0, 0, 1);
        mi_->scl_disable_out(0, 0, 0);
    }
    if (mi_->scl_stop_chn) mi_->scl_stop_chn(0, 0);
    if (mi_->scl_destroy_chn) mi_->scl_destroy_chn(0, 0);
    if (mi_->scl_destroy_dev) mi_->scl_destroy_dev(0);

    if (mi_->isp_disable_out) mi_->isp_disable_out(0, 0, 0);
    if (mi_->isp_stop_chn) mi_->isp_stop_chn(0, 0);
    if (mi_->isp_destroy_chn) mi_->isp_destroy_chn(0, 0);
    if (mi_->isp_destroy_dev) mi_->isp_destroy_dev(0);

    if (mi_->vif_disable_out) mi_->vif_disable_out(0, 0);
    if (mi_->vif_disable_dev) mi_->vif_disable_dev(0);
    if (mi_->vif_destroy_dev_group) mi_->vif_destroy_dev_group(0);

    if (mi_->snr_disable) mi_->snr_disable(0);
    if (mi_->cus3a_release) mi_->cus3a_release();
    if (mi_->sys_exit) mi_->sys_exit(0);

    started_ = false;
    mi_ = nullptr;
}

void NativePipeline::set_scl_view(int zoom_idx, bool mirror_h, bool mirror_v) {
    if (!started_ || !mi_ || !mi_->scl_set_out_param) return;
    zoom_idx_ = (zoom_idx < 0) ? 0 : (zoom_idx > 3 ? 3 : zoom_idx);
    mirror_h_ = mirror_h;
    mirror_v_ = mirror_v;

    int div = zoom_idx_ + 1;
    uint16_t cw = static_cast<uint16_t>((cap_w_ / div) & ~1u);
    uint16_t ch = static_cast<uint16_t>((cap_h_ / div) & ~1u);
    uint16_t cx = static_cast<uint16_t>(((cap_w_ - cw) / 2) & ~1u);
    uint16_t cy = static_cast<uint16_t>(((cap_h_ - ch) / 2) & ~1u);

    MI_SCL_OutPortParam_t soport{};
    soport.stSCLOutCropRect = {cx, cy, cw, ch};
    soport.stSCLOutputSize = {1920, 1080};
    soport.bMirror = mirror_h_ ? 1 : 0;
    soport.bFlip = mirror_v_ ? 1 : 0;
    soport.ePixelFormat = E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420;
    soport.eCompressMode = E_MI_SYS_COMPRESS_MODE_NONE;
    mi_->scl_set_out_param(0, 0, 1, &soport);
}

void NativePipeline::set_nr_level(int nr) {
    if (!started_ || !mi_ || !mi_->isp_set_chn_param) return;
    nr_level_ = (nr < 0) ? 0 : (nr > 3 ? 3 : nr);
    MI_ISP_ChnParam_t p{};
    p.e3DNRLevel = static_cast<uint32_t>(nr_level_);
    mi_->isp_set_chn_param(0, 0, &p);
}

void NativePipeline::set_brightness(int val) {
    if (!started_ || !mi_ || !mi_->isp_iq_get_bri || !mi_->isp_iq_set_bri) return;
    MI_ISP_IQ_BRIGHTNESS_TYPE_t a{};
    if (mi_->isp_iq_get_bri(0, 0, &a) == 0) {
        a.bEnable = 1;
        a.eOpType = 1;
        a.u32Lev = static_cast<uint32_t>(val < 0 ? 0 : (val > 100 ? 100 : val));
        mi_->isp_iq_set_bri(0, 0, &a);
    }
}

void NativePipeline::set_contrast(int val) {
    if (!started_ || !mi_ || !mi_->isp_iq_get_con || !mi_->isp_iq_set_con) return;
    MI_ISP_IQ_CONTRAST_TYPE_t a{};
    if (mi_->isp_iq_get_con(0, 0, &a) == 0) {
        a.bEnable = 1;
        a.eOpType = 1;
        a.u32Lev = static_cast<uint32_t>(val < 0 ? 0 : (val > 100 ? 100 : val));
        mi_->isp_iq_set_con(0, 0, &a);
    }
}

void NativePipeline::set_saturation(int val) {
    if (!started_ || !mi_ || !mi_->isp_iq_get_sat || !mi_->isp_iq_set_sat) return;
    MI_ISP_IQ_SATURATION_TYPE_t a{};
    if (mi_->isp_iq_get_sat(0, 0, &a) == 0) {
        a.bEnable = 1;
        a.eOpType = 1;
        a.u8SatAllStr = static_cast<uint8_t>(val < 0 ? 0 : (val > 127 ? 127 : val));
        mi_->isp_iq_set_sat(0, 0, &a);
    }
}

void NativePipeline::set_ev(int ev) {
    if (!started_ || !mi_ || !mi_->isp_ae_set_ev) return;
    MI_ISP_AE_EV_COMP_TYPE_t e{};
    e.s32EV = ev;
    e.u32Grad = 100;
    mi_->isp_ae_set_ev(0, 0, &e);
}

void NativePipeline::set_ae_manual(bool manual) {
    if (!started_ || !mi_ || !mi_->isp_ae_set_mode) return;
    uint32_t m = manual ? SS_AE_MODE_M : SS_AE_MODE_A;
    mi_->isp_ae_set_mode(0, 0, &m);
}

void NativePipeline::set_flicker_50hz(bool is_50hz) {
    if (!started_ || !mi_ || !mi_->isp_ae_set_flicker) return;
    uint32_t f = is_50hz ? SS_AE_FLICKER_TYPE_50HZ : SS_AE_FLICKER_TYPE_60HZ;
    mi_->isp_ae_set_flicker(0, 0, &f);
}

void NativePipeline::set_grayscale(bool gray) {
    if (!started_ || !mi_ || !mi_->isp_iq_set_gray) return;
    MI_ISP_IQ_COLORTOGRAY_TYPE_t g{};
    g.bEnable = gray ? 1 : 0;
    mi_->isp_iq_set_gray(0, 0, &g);
}

bool NativePipeline::set_freeze(bool freeze) {
    if (!started_ || !mi_) return false;
    Fn_MI_DISP_PauseInputPort fn = freeze ? mi_->disp_pause_port : mi_->disp_resume_port;
    if (!fn) return false;
    if (fn(0, 0) != 0) return false;
    frozen_ = freeze;
    return true;
}
