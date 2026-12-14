#include "mi_loader.hpp"

#include <cstdio>
#include <cstring>

static int run_probe() {
    std::printf("=== YIZHAN 4K Native Engine (Option A - Meilenstein 1) ===\n");

    MiApi mi;
    mi.load_all(true);
    std::printf("Symbols resolved: %d/%d\n", mi.resolved_count(), mi.total_count());

    if (!mi.sys_init || !mi.sys_exit || !mi.snr_query_res_count || !mi.snr_get_res) {
        std::printf("ERROR: Essential MI_SYS / MI_SNR symbols missing!\n");
        return 1;
    }

    MI_S32 rc = mi.sys_init(0);
    std::printf("MI_SYS_Init(0): %d (0x%08x)\n", rc, static_cast<unsigned>(rc));
    if (rc != 0) return 2;

    if (mi.sys_get_version) {
        MI_SYS_Version_t ver{};
        if (mi.sys_get_version(0, &ver) == 0) {
            ver.u8Version[sizeof(ver.u8Version) - 1] = '\0';
            std::printf("MI_SYS Version: %s\n", reinterpret_cast<const char*>(ver.u8Version));
        }
    }

    if (mi.snr_init_dev) {
        rc = mi.snr_init_dev(nullptr);
        std::printf("MI_SNR_InitDev(NULL): %d\n", rc);
    }

    if (mi.snr_set_plane_mode) {
        rc = mi.snr_set_plane_mode(0, 0);
        std::printf("MI_SNR_SetPlaneMode(0, 0): %d\n", rc);
    }

    MI_U32 res_count = 0;
    rc = mi.snr_query_res_count(0, &res_count);
    std::printf("MI_SNR_QueryResCount(0): rc=%d count=%u\n", rc, res_count);

    for (MI_U32 i = 0; i < res_count && i < 32; ++i) {
        MI_SNR_Res_t res{};
        if (mi.snr_get_res(0, static_cast<MI_U8>(i), &res) == 0) {
            res.strResDesc[sizeof(res.strResDesc) - 1] = '\0';
            std::printf("  Mode[%2u]: %ux%u (crop %u,%u %ux%u) @ %u..%u fps | %s\n",
                        i,
                        res.stOutputSize.u16Width, res.stOutputSize.u16Height,
                        res.stCropRect.u16X, res.stCropRect.u16Y,
                        res.stCropRect.u16Width, res.stCropRect.u16Height,
                        res.u32MinFps, res.u32MaxFps,
                        res.strResDesc);
        }
    }

    if (mi.snr_get_pad_info) {
        MI_SNR_PADInfo_t pad{};
        if (mi.snr_get_pad_info(0, &pad) == 0) {
            std::printf("PadInfo[0]: intfMode=%u\n", pad.eIntfMode);
        }
    }

    if (mi.snr_get_plane_info) {
        MI_SNR_PlaneInfo_t plane{};
        if (mi.snr_get_plane_info(0, 0, &plane) == 0) {
            plane.s8SensorName[sizeof(plane.s8SensorName) - 1] = '\0';
            std::printf("PlaneInfo[0]: sensor=%s cap=%ux%u bayer=%u prec=%u pixel=%u\n",
                        plane.s8SensorName,
                        plane.stCapRect.u16Width, plane.stCapRect.u16Height,
                        plane.eBayerId, plane.ePixPrecision, plane.ePixel);
        }
    }

    rc = mi.sys_exit(0);
    std::printf("MI_SYS_Exit(0): %d\n", rc);
    return 0;
}

int main(int argc, char** argv) {
    for (int i = 1; i < argc; ++i) {
        if (std::strcmp(argv[i], "--help") == 0) {
            std::printf("Usage: yizhan_engine [--probe]\n");
            return 0;
        }
    }
    return run_probe();
}
