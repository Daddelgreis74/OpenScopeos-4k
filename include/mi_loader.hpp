#pragma once

#include "mi_tiramisu.h"

#include <cstdio>
#include <dlfcn.h>
#include <vector>

class MiApi {
public:
    // MI_SYS
    Fn_MI_SYS_Init sys_init = nullptr;
    Fn_MI_SYS_Exit sys_exit = nullptr;
    Fn_MI_SYS_GetVersion sys_get_version = nullptr;
    Fn_MI_SYS_BindChnPort2 sys_bind2 = nullptr;
    Fn_MI_SYS_UnBindChnPort sys_unbind = nullptr;
    Fn_MI_SYS_SetChnOutputPortDepth sys_set_depth = nullptr;

    // MI_SNR
    Fn_MI_SNR_InitDev snr_init_dev = nullptr;
    Fn_MI_SNR_DeInitDev snr_deinit_dev = nullptr;
    Fn_MI_SNR_SetPlaneMode snr_set_plane_mode = nullptr;
    Fn_MI_SNR_QueryResCount snr_query_res_count = nullptr;
    Fn_MI_SNR_GetRes snr_get_res = nullptr;
    Fn_MI_SNR_SetRes snr_set_res = nullptr;
    Fn_MI_SNR_Enable snr_enable = nullptr;
    Fn_MI_SNR_Disable snr_disable = nullptr;
    Fn_MI_SNR_GetPadInfo snr_get_pad_info = nullptr;
    Fn_MI_SNR_GetPlaneInfo snr_get_plane_info = nullptr;
    Fn_MI_SNR_SetFps snr_set_fps = nullptr;

    // MI_VIF
    Fn_MI_VIF_CreateDevGroup vif_create_dev_group = nullptr;
    Fn_MI_VIF_DestroyDevGroup vif_destroy_dev_group = nullptr;
    Fn_MI_VIF_SetDevAttr vif_set_dev_attr = nullptr;
    Fn_MI_VIF_EnableDev vif_enable_dev = nullptr;
    Fn_MI_VIF_DisableDev vif_disable_dev = nullptr;
    Fn_MI_VIF_SetOutputPortAttr vif_set_out_attr = nullptr;
    Fn_MI_VIF_EnableOutputPort vif_enable_out = nullptr;
    Fn_MI_VIF_DisableOutputPort vif_disable_out = nullptr;

    // MI_ISP
    Fn_MI_ISP_CreateDevice isp_create_dev = nullptr;
    Fn_MI_ISP_DestoryDevice isp_destroy_dev = nullptr;
    Fn_MI_ISP_CreateChannel isp_create_chn = nullptr;
    Fn_MI_ISP_DestroyChannel isp_destroy_chn = nullptr;
    Fn_MI_ISP_SetChnParam isp_set_chn_param = nullptr;
    Fn_MI_ISP_StartChannel isp_start_chn = nullptr;
    Fn_MI_ISP_StopChannel isp_stop_chn = nullptr;
    Fn_MI_ISP_SetOutputPortParam isp_set_out_param = nullptr;
    Fn_MI_ISP_EnableOutputPort isp_enable_out = nullptr;
    Fn_MI_ISP_DisableOutputPort isp_disable_out = nullptr;
    Fn_MI_ISP_API_CmdLoadBinFile isp_load_bin = nullptr;
    Fn_MI_ISP_AE_SetEVComp isp_ae_set_ev = nullptr;
    Fn_MI_ISP_AE_SetExpoMode isp_ae_set_mode = nullptr;
    Fn_MI_ISP_AE_SetFlicker isp_ae_set_flicker = nullptr;
    Fn_MI_ISP_IQ_GetBrightness isp_iq_get_bri = nullptr;
    Fn_MI_ISP_IQ_SetBrightness isp_iq_set_bri = nullptr;
    Fn_MI_ISP_IQ_GetContrast isp_iq_get_con = nullptr;
    Fn_MI_ISP_IQ_SetContrast isp_iq_set_con = nullptr;
    Fn_MI_ISP_IQ_GetSaturation isp_iq_get_sat = nullptr;
    Fn_MI_ISP_IQ_SetSaturation isp_iq_set_sat = nullptr;
    Fn_MI_ISP_IQ_SetColorToGray isp_iq_set_gray = nullptr;

    // MI_SCL
    Fn_MI_SCL_CreateDevice scl_create_dev = nullptr;
    Fn_MI_SCL_DestroyDevice scl_destroy_dev = nullptr;
    Fn_MI_SCL_CreateChannel scl_create_chn = nullptr;
    Fn_MI_SCL_DestroyChannel scl_destroy_chn = nullptr;
    Fn_MI_SCL_SetChnParam scl_set_chn_param = nullptr;
    Fn_MI_SCL_StartChannel scl_start_chn = nullptr;
    Fn_MI_SCL_StopChannel scl_stop_chn = nullptr;
    Fn_MI_SCL_SetOutputPortParam scl_set_out_param = nullptr;
    Fn_MI_SCL_EnableOutputPort scl_enable_out = nullptr;
    Fn_MI_SCL_DisableOutputPort scl_disable_out = nullptr;

    // MI_DISP
    Fn_MI_DISP_InitDev disp_init_dev = nullptr;
    Fn_MI_DISP_SetPubAttr disp_set_pub_attr = nullptr;
    Fn_MI_DISP_Enable disp_enable = nullptr;
    Fn_MI_DISP_Disable disp_disable = nullptr;
    Fn_MI_DISP_BindVideoLayer disp_bind_layer = nullptr;
    Fn_MI_DISP_UnBindVideoLayer disp_unbind_layer = nullptr;
    Fn_MI_DISP_SetVideoLayerAttr disp_set_layer_attr = nullptr;
    Fn_MI_DISP_EnableVideoLayer disp_enable_layer = nullptr;
    Fn_MI_DISP_DisableVideoLayer disp_disable_layer = nullptr;
    Fn_MI_DISP_SetInputPortAttr disp_set_port_attr = nullptr;
    Fn_MI_DISP_EnableInputPort disp_enable_port = nullptr;
    Fn_MI_DISP_DisableInputPort disp_disable_port = nullptr;
    Fn_MI_DISP_PauseInputPort disp_pause_port = nullptr;
    Fn_MI_DISP_ResumeInputPort disp_resume_port = nullptr;
    Fn_MI_DISP_SetInputPortSyncMode disp_set_sync_mode = nullptr;

    // MI_HDMI
    Fn_MI_HDMI_Init hdmi_init = nullptr;
    Fn_MI_HDMI_Open hdmi_open = nullptr;
    Fn_MI_HDMI_Close hdmi_close = nullptr;
    Fn_MI_HDMI_GetAttr hdmi_get_attr = nullptr;
    Fn_MI_HDMI_SetAttr hdmi_set_attr = nullptr;
    Fn_MI_HDMI_Start hdmi_start = nullptr;
    Fn_MI_HDMI_Stop hdmi_stop = nullptr;

    // MI_VENC
    Fn_MI_VENC_CreateDev venc_create_dev = nullptr;
    Fn_MI_VENC_DestroyDev venc_destroy_dev = nullptr;
    Fn_MI_VENC_CreateChn venc_create_chn = nullptr;
    Fn_MI_VENC_DestroyChn venc_destroy_chn = nullptr;
    Fn_MI_VENC_SetInputSourceConfig venc_set_input_cfg = nullptr;
    Fn_MI_VENC_StartRecvPic venc_start_recv = nullptr;
    Fn_MI_VENC_StopRecvPic venc_stop_recv = nullptr;
    Fn_MI_VENC_Query venc_query = nullptr;
    Fn_MI_VENC_GetStream venc_get_stream = nullptr;
    Fn_MI_VENC_ReleaseStream venc_release_stream = nullptr;
    Fn_MI_VENC_RequestIdr venc_request_idr = nullptr;

    // CUS3A
    Fn_CUS3A_Init cus3a_init = nullptr;
    Fn_CUS3A_Release cus3a_release = nullptr;
    Fn_CUS3A_RegInterfaceEX cus3a_reg_ex = nullptr;
    Fn_CUS3A_GetAlgoStatus cus3a_get_status = nullptr;

    bool load_all(bool verbose = true) {
        const char* libs[] = {
            "libcam_os_wrapper.so",
            "libcam_fs_wrapper.so",
            "libispalgo.so",
            "libcus3a.so",
            "libsigma3a.so",
            "libmi_common.so",
            "libmi_sys.so",
            "libmi_sensor.so",
            "libmi_vif.so",
            "libmi_isp.so",
            "libmi_scl.so",
            "libmi_disp.so",
            "libmi_hdmi.so",
            "libmi_venc.so"
        };
        for (const char* lib : libs) {
            void* h = dlopen(lib, RTLD_LAZY | RTLD_GLOBAL);
            if (verbose) std::printf("  dlopen(%-22s): %s\n", lib, h ? "OK" : dlerror());
            if (h) handles_.push_back(h);
        }

        resolved_ = 0;
        total_ = 0;

        resolve(sys_init, "MI_SYS_Init", verbose);
        resolve(sys_exit, "MI_SYS_Exit", verbose);
        resolve(sys_get_version, "MI_SYS_GetVersion", verbose);
        resolve(sys_bind2, "MI_SYS_BindChnPort2", verbose);
        resolve(sys_unbind, "MI_SYS_UnBindChnPort", verbose);
        resolve(sys_set_depth, "MI_SYS_SetChnOutputPortDepth", verbose);

        resolve(snr_init_dev, "MI_SNR_InitDev", verbose);
        resolve(snr_deinit_dev, "MI_SNR_DeInitDev", verbose);
        resolve(snr_set_plane_mode, "MI_SNR_SetPlaneMode", verbose);
        resolve(snr_query_res_count, "MI_SNR_QueryResCount", verbose);
        resolve(snr_get_res, "MI_SNR_GetRes", verbose);
        resolve(snr_set_res, "MI_SNR_SetRes", verbose);
        resolve(snr_enable, "MI_SNR_Enable", verbose);
        resolve(snr_disable, "MI_SNR_Disable", verbose);
        resolve(snr_get_pad_info, "MI_SNR_GetPadInfo", verbose);
        resolve(snr_get_plane_info, "MI_SNR_GetPlaneInfo", verbose);
        resolve(snr_set_fps, "MI_SNR_SetFps", verbose);

        resolve(vif_create_dev_group, "MI_VIF_CreateDevGroup", verbose);
        resolve(vif_destroy_dev_group, "MI_VIF_DestroyDevGroup", verbose);
        resolve(vif_set_dev_attr, "MI_VIF_SetDevAttr", verbose);
        resolve(vif_enable_dev, "MI_VIF_EnableDev", verbose);
        resolve(vif_disable_dev, "MI_VIF_DisableDev", verbose);
        resolve(vif_set_out_attr, "MI_VIF_SetOutputPortAttr", verbose);
        resolve(vif_enable_out, "MI_VIF_EnableOutputPort", verbose);
        resolve(vif_disable_out, "MI_VIF_DisableOutputPort", verbose);

        resolve(isp_create_dev, "MI_ISP_CreateDevice", verbose);
        resolve(isp_destroy_dev, "MI_ISP_DestoryDevice", verbose);
        resolve(isp_create_chn, "MI_ISP_CreateChannel", verbose);
        resolve(isp_destroy_chn, "MI_ISP_DestroyChannel", verbose);
        resolve(isp_set_chn_param, "MI_ISP_SetChnParam", verbose);
        resolve(isp_start_chn, "MI_ISP_StartChannel", verbose);
        resolve(isp_stop_chn, "MI_ISP_StopChannel", verbose);
        resolve(isp_set_out_param, "MI_ISP_SetOutputPortParam", verbose);
        resolve(isp_enable_out, "MI_ISP_EnableOutputPort", verbose);
        resolve(isp_disable_out, "MI_ISP_DisableOutputPort", verbose);
        resolve(isp_load_bin, "MI_ISP_API_CmdLoadBinFile", verbose);
        resolve(isp_ae_set_ev, "MI_ISP_AE_SetEVComp", verbose);
        resolve(isp_ae_set_mode, "MI_ISP_AE_SetExpoMode", verbose);
        resolve(isp_ae_set_flicker, "MI_ISP_AE_SetFlicker", verbose);
        resolve(isp_iq_get_bri, "MI_ISP_IQ_GetBrightness", verbose);
        resolve(isp_iq_set_bri, "MI_ISP_IQ_SetBrightness", verbose);
        resolve(isp_iq_get_con, "MI_ISP_IQ_GetContrast", verbose);
        resolve(isp_iq_set_con, "MI_ISP_IQ_SetContrast", verbose);
        resolve(isp_iq_get_sat, "MI_ISP_IQ_GetSaturation", verbose);
        resolve(isp_iq_set_sat, "MI_ISP_IQ_SetSaturation", verbose);
        resolve(isp_iq_set_gray, "MI_ISP_IQ_SetColorToGray", false);

        resolve(scl_create_dev, "MI_SCL_CreateDevice", verbose);
        resolve(scl_destroy_dev, "MI_SCL_DestroyDevice", verbose);
        resolve(scl_create_chn, "MI_SCL_CreateChannel", verbose);
        resolve(scl_destroy_chn, "MI_SCL_DestroyChannel", verbose);
        resolve(scl_set_chn_param, "MI_SCL_SetChnParam", verbose);
        resolve(scl_start_chn, "MI_SCL_StartChannel", verbose);
        resolve(scl_stop_chn, "MI_SCL_StopChannel", verbose);
        resolve(scl_set_out_param, "MI_SCL_SetOutputPortParam", verbose);
        resolve(scl_enable_out, "MI_SCL_EnableOutputPort", verbose);
        resolve(scl_disable_out, "MI_SCL_DisableOutputPort", verbose);

        resolve(disp_init_dev, "MI_DISP_InitDev", verbose);
        resolve(disp_set_pub_attr, "MI_DISP_SetPubAttr", verbose);
        resolve(disp_enable, "MI_DISP_Enable", verbose);
        resolve(disp_disable, "MI_DISP_Disable", verbose);
        resolve(disp_bind_layer, "MI_DISP_BindVideoLayer", verbose);
        resolve(disp_unbind_layer, "MI_DISP_UnBindVideoLayer", verbose);
        resolve(disp_set_layer_attr, "MI_DISP_SetVideoLayerAttr", verbose);
        resolve(disp_enable_layer, "MI_DISP_EnableVideoLayer", verbose);
        resolve(disp_disable_layer, "MI_DISP_DisableVideoLayer", verbose);
        resolve(disp_set_port_attr, "MI_DISP_SetInputPortAttr", verbose);
        resolve(disp_enable_port, "MI_DISP_EnableInputPort", verbose);
        resolve(disp_disable_port, "MI_DISP_DisableInputPort", verbose);
        resolve(disp_pause_port, "MI_DISP_PauseInputPort", false);
        resolve(disp_resume_port, "MI_DISP_ResumeInputPort", false);
        resolve(disp_set_sync_mode, "MI_DISP_SetInputPortSyncMode", verbose);

        resolve(hdmi_init, "MI_HDMI_Init", verbose);
        resolve(hdmi_open, "MI_HDMI_Open", verbose);
        resolve(hdmi_close, "MI_HDMI_Close", verbose);
        resolve(hdmi_get_attr, "MI_HDMI_GetAttr", verbose);
        resolve(hdmi_set_attr, "MI_HDMI_SetAttr", verbose);
        resolve(hdmi_start, "MI_HDMI_Start", verbose);
        resolve(hdmi_stop, "MI_HDMI_Stop", verbose);

        resolve(venc_create_dev, "MI_VENC_CreateDev", verbose);
        resolve(venc_destroy_dev, "MI_VENC_DestroyDev", false);
        resolve(venc_create_chn, "MI_VENC_CreateChn", verbose);
        resolve(venc_destroy_chn, "MI_VENC_DestroyChn", verbose);
        resolve(venc_set_input_cfg, "MI_VENC_SetInputSourceConfig", verbose);
        resolve(venc_start_recv, "MI_VENC_StartRecvPic", verbose);
        resolve(venc_stop_recv, "MI_VENC_StopRecvPic", verbose);
        resolve(venc_query, "MI_VENC_Query", verbose);
        resolve(venc_get_stream, "MI_VENC_GetStream", verbose);
        resolve(venc_release_stream, "MI_VENC_ReleaseStream", verbose);
        resolve(venc_request_idr, "MI_VENC_RequestIdr", false);

        resolve(cus3a_init, "CUS3A_Init", false);
        resolve(cus3a_release, "CUS3A_Release", false);
        resolve(cus3a_reg_ex, "CUS3A_RegInterfaceEX", verbose);
        resolve(cus3a_get_status, "CUS3A_GetAlgoStatus", false);

        return resolved_ == total_;
    }

    int resolved_count() const { return resolved_; }
    int total_count() const { return total_; }

    ~MiApi() {
        for (void* h : handles_) dlclose(h);
    }

private:
    template <typename Fn>
    void resolve(Fn& fn, const char* sym, bool verbose) {
        total_++;
        void* p = dlsym(RTLD_DEFAULT, sym);
        fn = reinterpret_cast<Fn>(p);
        if (fn) {
            resolved_++;
        } else if (verbose) {
            std::printf("  [MISSING] %s\n", sym);
        }
    }

    std::vector<void*> handles_;
    int resolved_ = 0;
    int total_ = 0;
};
