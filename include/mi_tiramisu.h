#pragma once

#include <cstddef>
#include <cstdint>

// =============================================================================
// SigmaStar Mercury6 ("Tiramisu", SSC8836, MI SDK 20220606) 32-bit ARM ABI
// =============================================================================

using MI_S32 = int32_t;
using MI_U8 = uint8_t;
using MI_U16 = uint16_t;
using MI_U32 = uint32_t;
using MI_U64 = uint64_t;
using MI_BOOL = uint8_t;
using MI_PHY = uint64_t;
using MI_SNR_PADID = uint32_t;
using MI_VIF_GROUP = uint32_t;
using MI_VIF_DEV = uint32_t;
using MI_VIF_PORT = uint32_t;
using MI_ISP_DEV = uint32_t;
using MI_ISP_CHANNEL = uint32_t;
using MI_ISP_PORT = uint32_t;
using MI_SCL_DEV = uint32_t;
using MI_SCL_CHANNEL = uint32_t;
using MI_SCL_PORT = uint32_t;
using MI_DISP_DEV = int32_t;
using MI_DISP_LAYER = int32_t;
using MI_DISP_INPUTPORT = uint32_t;
using MI_HDMI_DeviceId_e = uint32_t;
using MI_VENC_DEV = uint32_t;
using MI_VENC_CHN = uint32_t;

enum MI_ModuleId_e : uint32_t {
    E_MI_MODULE_ID_VENC = 2,
    E_MI_MODULE_ID_VIF = 6,
    E_MI_MODULE_ID_DISP = 15,
    E_MI_MODULE_ID_ISP = 33,
    E_MI_MODULE_ID_SCL = 34,
};

enum MI_Constants_e : uint32_t {
    E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420 = 11,
    E_MI_SYS_PIXEL_FRAME_RGB_BAYER_BASE = 20,
    E_MI_SYS_PIXEL_BAYERID_MAX = 12,
    E_MI_SYS_COMPRESS_MODE_NONE = 0,
    E_MI_SYS_ROTATE_NONE = 0,
    E_MI_SYS_BIND_TYPE_FRAME_BASE = 1,
    E_MI_SYS_BIND_TYPE_REALTIME = 4,

    E_MI_VIF_MODE_MIPI = 4,
    E_MI_VIF_WORK_MODE_1MULTIPLEX = 0,
    E_MI_VIF_HDR_TYPE_OFF = 0,
    E_MI_VIF_CLK_EDGE_DOUBLE = 2,
    E_MI_VIF_FRAMERATE_FULL = 0,

    E_MI_DISP_INTF_HDMI = 5,
    E_MI_DISP_OUTPUT_1080P60 = 16,
    E_MI_DISP_SYNC_MODE_FREE_RUN = 2,

    E_MI_HDMI_ID_0 = 0,
    E_MI_HDMI_TIMING_1080_60P = 9,
    E_MI_HDMI_OUTPUT_MODE_HDMI = 0,
    E_MI_HDMI_COLOR_TYPE_YCBCR444 = 2,
    E_MI_HDMI_DEEP_COLOR_24BIT = 0,

    SS_AE_MODE_A = 0,
    SS_AE_MODE_M = 4,
    SS_AE_FLICKER_TYPE_60HZ = 1,
    SS_AE_FLICKER_TYPE_50HZ = 2,

    E_MI_VENC_MODTYPE_H264E = 2,
    E_MI_VENC_MODTYPE_JPEGE = 4,
    E_MI_VENC_RC_MODE_H264CBR = 1,
    E_MI_VENC_RC_MODE_MJPEGFIXQP = 7,
    E_MI_VENC_INPUT_MODE_NORMAL_FRMBASE = 0,
    MI_VENC_DEV_H26X = 0,
    MI_VENC_DEV_JPEG = 8,

    MI_IQ_USER_KEY = 0x4d2,
};

struct MI_SYS_Version_t {
    uint8_t u8Version[128];
};

struct MI_SYS_ChnPort_t {
    uint32_t eModId;
    uint32_t u32DevId;
    uint32_t u32ChnId;
    uint32_t u32PortId;
};

struct MI_SYS_WindowRect_t {
    uint16_t u16X;
    uint16_t u16Y;
    uint16_t u16Width;
    uint16_t u16Height;
};

struct MI_SYS_WindowSize_t {
    uint16_t u16Width;
    uint16_t u16Height;
};

struct MI_SNR_Res_t {
    MI_SYS_WindowRect_t stCropRect;
    MI_SYS_WindowSize_t stOutputSize;
    uint32_t u32MaxFps;
    uint32_t u32MinFps;
    char strResDesc[32];
};

struct MI_SNR_PADInfo_t {
    uint32_t eIntfMode;
    uint8_t _pad[48];
};

struct MI_SNR_PlaneInfo_t {
    uint32_t u32PlaneID;
    char s8SensorName[32];
    MI_SYS_WindowRect_t stCapRect;
    uint32_t eBayerId;
    uint32_t ePixPrecision;
    uint32_t eHdrSrc;
    uint32_t u32ShutterUs;
    uint32_t u32SensorGainX1024;
    uint32_t u32CompGain;
    uint32_t ePixel;
};

struct MI_VIF_GroupAttr_t {
    uint32_t eIntfMode;
    uint32_t eWorkMode;
    uint32_t eHDRType;
    uint32_t eClkEdge;
    uint32_t _reserved[3];
};

struct MI_VIF_DevAttr_t {
    uint32_t eInputPixel;
    MI_SYS_WindowRect_t stInputRect;
    uint32_t eField;
    uint8_t bEnH2T1PMode;
    uint8_t _pad[3];
};

struct MI_VIF_OutputPortAttr_t {
    MI_SYS_WindowRect_t stCapRect;
    MI_SYS_WindowSize_t stDestSize;
    uint32_t ePixFormat;
    uint32_t eFrameRate;
};

struct MI_ISP_DevAttr_t {
    uint32_t u32DevStitchMask;
};

struct MI_ISP_ChannelAttr_t {
    uint32_t u32SensorBindId;
    uint8_t _reserved[76];
};

struct MI_ISP_ChnParam_t {
    uint32_t eHDRType;
    uint32_t e3DNRLevel;
    uint8_t bMirror;
    uint8_t bFlip;
    uint8_t _pad[2];
    uint32_t eRot;
};

struct MI_ISP_OutPortParam_t {
    MI_SYS_WindowRect_t stCropRect;
    uint32_t ePixelFormat;
};

struct MI_ISP_AE_EV_COMP_TYPE_t {
    int32_t s32EV;
    uint32_t u32Grad;
};

struct MI_ISP_IQ_BRIGHTNESS_TYPE_t {
    uint32_t bEnable;
    uint32_t eOpType;
    uint8_t stAuto[64];
    uint32_t u32Lev;
};

struct MI_ISP_IQ_CONTRAST_TYPE_t {
    uint32_t bEnable;
    uint32_t eOpType;
    uint8_t stAuto[64];
    uint32_t u32Lev;
};

struct MI_ISP_IQ_SATURATION_TYPE_t {
    uint32_t bEnable;
    uint32_t eOpType;
    uint8_t stAuto[384];
    uint8_t u8SatAllStr;
    uint8_t _manual_rest[23];
};

struct MI_ISP_IQ_COLORTOGRAY_TYPE_t {
    uint32_t bEnable;
};

struct MI_SCL_DevAttr_t {
    uint32_t u32NeedUseHWOutPortMask;
};

struct MI_SCL_ChannelAttr_t {
    uint32_t u32Reserved;
};

struct MI_SCL_ChnParam_t {
    uint32_t eRot;
};

struct MI_SCL_OutPortParam_t {
    MI_SYS_WindowRect_t stSCLOutCropRect;
    MI_SYS_WindowSize_t stSCLOutputSize;
    uint8_t bMirror;
    uint8_t bFlip;
    uint8_t _pad[2];
    uint32_t ePixelFormat;
    uint32_t eCompressMode;
};

struct MI_DISP_VidWinRect_t {
    uint16_t u16X;
    uint16_t u16Y;
    uint16_t u16Width;
    uint16_t u16Height;
};

struct MI_DISP_VideoLayerSize_t {
    uint16_t u16Width;
    uint16_t _pad0;
    uint16_t u16Height;
    uint16_t _pad1;
};

struct MI_DISP_PubAttr_t {
    uint32_t u32BgColor;
    uint32_t eIntfType;
    uint32_t eIntfSync;
    uint8_t _pad[40];
};

struct MI_DISP_VideoLayerAttr_t {
    MI_DISP_VidWinRect_t stVidLayerDispWin;
    MI_DISP_VideoLayerSize_t stVidLayerSize;
    uint32_t ePixFormat;
};

struct MI_DISP_InputPortAttr_t {
    MI_DISP_VidWinRect_t stDispWin;
    uint16_t u16SrcWidth;
    uint16_t u16SrcHeight;
};

struct MI_HDMI_InitParam_t {
    void* pfnHdmiEventCallback;
    void* pCallBackArgs;
};

struct MI_HDMI_VideoAttr_t {
    uint8_t bEnableVideo;
    uint8_t _p0[3];
    uint32_t eTimingType;
    uint32_t eOutputMode;
    uint32_t eColorType;
    uint32_t _p1;
    uint32_t eDeepColorMode;
};

struct MI_HDMI_AudioAttr_t {
    uint8_t bEnableAudio;
    uint8_t _pad[15];
};

struct MI_HDMI_Attr_t {
    uint8_t bConnect;
    uint8_t _p0[3];
    MI_HDMI_VideoAttr_t stVideoAttr;
    MI_HDMI_AudioAttr_t stAudioAttr;
    uint8_t _p1[4];
};

struct MI_VENC_InitParam_t {
    uint32_t u32MaxWidth;
    uint32_t u32MaxHeight;
};

struct MI_VENC_AttrH264_t {
    uint32_t u32MaxPicWidth;
    uint32_t u32MaxPicHeight;
    uint32_t _r0;
    uint32_t u32Profile;
    uint8_t bByFrame;
    uint8_t _pad[3];
    uint32_t u32PicWidth;
    uint32_t u32PicHeight;
    uint32_t u32BFrameNum;
    uint32_t _r1;
};

struct MI_VENC_AttrJpeg_t {
    uint32_t u32MaxPicWidth;
    uint32_t u32MaxPicHeight;
    uint32_t u32BufSize;
    uint8_t bByFrame;
    uint8_t _pad[3];
    uint32_t u32PicWidth;
    uint32_t u32PicHeight;
    uint32_t _r0[2];
};

struct MI_VENC_Attr_t {
    uint32_t eType;
    union {
        MI_VENC_AttrH264_t stAttrH264e;
        MI_VENC_AttrJpeg_t stAttrJpeg;
        uint8_t _raw[0x24];
    };
};

struct MI_VENC_AttrH264Cbr_t {
    uint32_t u32Gop;
    uint32_t u32StatTime;
    uint32_t u32SrcFrmRateNum;
    uint32_t u32SrcFrmRateDen;
    uint32_t u32BitRate;
    uint32_t u32FluctuateLevel;
};

struct MI_VENC_AttrMjpegFixQp_t {
    uint32_t u32SrcFrmRateNum;
    uint32_t u32SrcFrmRateDen;
    uint32_t u32Qfactor;
};

struct MI_VENC_RcAttr_t {
    uint32_t eRcMode;
    union {
        MI_VENC_AttrH264Cbr_t stAttrH264Cbr;
        MI_VENC_AttrMjpegFixQp_t stAttrMjpegFixQp;
        uint8_t _raw[0x1c];
    };
    uint32_t _tail;
};

struct MI_VENC_ChnAttr_t {
    MI_VENC_Attr_t stVeAttr;
    MI_VENC_RcAttr_t stRcAttr;
};

struct MI_VENC_InputSourceConfig_t {
    uint32_t eInputSrcBufferMode;
};

struct MI_VENC_ChnStat_t {
    uint32_t _r0[2];
    uint32_t u32LeftStreamFrames;
    uint32_t _r1;
    uint32_t u32CurPacks;
    uint32_t _r2[5];
};

struct MI_VENC_Pack_t {
    uint64_t phyAddr;
    uint8_t* pu8Addr;
    uint32_t u32Len;
    uint64_t u64PTS;
    uint8_t _rest[0xb8 - 0x18];
};

struct MI_VENC_Stream_t {
    MI_VENC_Pack_t* pstPack;
    uint32_t u32PackCount;
    uint32_t u32Seq;
    uint32_t _r0;
    uint8_t _info[0x38];
};

// ABI layout verification (Mercury6 Tiramisu)
static_assert(sizeof(MI_SYS_Version_t) == 0x80, "MI_SYS_Version_t size");
static_assert(sizeof(MI_SYS_ChnPort_t) == 0x10, "MI_SYS_ChnPort_t size");
static_assert(offsetof(MI_SYS_ChnPort_t, u32PortId) == 0x0c, "MI_SYS_ChnPort_t.u32PortId");
static_assert(sizeof(MI_SYS_WindowRect_t) == 8, "MI_SYS_WindowRect_t size");
static_assert(sizeof(MI_SYS_WindowSize_t) == 4, "MI_SYS_WindowSize_t size");

static_assert(sizeof(MI_SNR_Res_t) == 0x34, "MI_SNR_Res_t size");
static_assert(offsetof(MI_SNR_Res_t, stOutputSize) == 8, "MI_SNR_Res_t.stOutputSize");
static_assert(offsetof(MI_SNR_Res_t, u32MaxFps) == 0x0c, "MI_SNR_Res_t.u32MaxFps");
static_assert(offsetof(MI_SNR_Res_t, strResDesc) == 0x14, "MI_SNR_Res_t.strResDesc");

static_assert(sizeof(MI_SNR_PADInfo_t) == 0x34, "MI_SNR_PADInfo_t size");
static_assert(sizeof(MI_SNR_PlaneInfo_t) == 0x48, "MI_SNR_PlaneInfo_t size");
static_assert(offsetof(MI_SNR_PlaneInfo_t, stCapRect) == 0x24, "MI_SNR_PlaneInfo_t.stCapRect");
static_assert(offsetof(MI_SNR_PlaneInfo_t, eBayerId) == 0x2c, "MI_SNR_PlaneInfo_t.eBayerId");
static_assert(offsetof(MI_SNR_PlaneInfo_t, ePixPrecision) == 0x30, "MI_SNR_PlaneInfo_t.ePixPrecision");
static_assert(offsetof(MI_SNR_PlaneInfo_t, ePixel) == 0x44, "MI_SNR_PlaneInfo_t.ePixel");

static_assert(sizeof(MI_VIF_GroupAttr_t) == 0x1c, "MI_VIF_GroupAttr_t size");
static_assert(sizeof(MI_VIF_DevAttr_t) == 0x14, "MI_VIF_DevAttr_t size");
static_assert(sizeof(MI_VIF_OutputPortAttr_t) == 0x14, "MI_VIF_OutputPortAttr_t size");

static_assert(sizeof(MI_ISP_DevAttr_t) == 4, "MI_ISP_DevAttr_t size");
static_assert(sizeof(MI_ISP_ChannelAttr_t) == 0x50, "MI_ISP_ChannelAttr_t size");
static_assert(sizeof(MI_ISP_ChnParam_t) == 0x10, "MI_ISP_ChnParam_t size");
static_assert(offsetof(MI_ISP_ChnParam_t, bMirror) == 8, "MI_ISP_ChnParam_t.bMirror");
static_assert(offsetof(MI_ISP_ChnParam_t, bFlip) == 9, "MI_ISP_ChnParam_t.bFlip");
static_assert(offsetof(MI_ISP_ChnParam_t, eRot) == 0x0c, "MI_ISP_ChnParam_t.eRot");
static_assert(sizeof(MI_ISP_OutPortParam_t) == 0x0c, "MI_ISP_OutPortParam_t size");
static_assert(sizeof(MI_ISP_AE_EV_COMP_TYPE_t) == 8, "MI_ISP_AE_EV_COMP_TYPE_t size");
static_assert(sizeof(MI_ISP_IQ_BRIGHTNESS_TYPE_t) == 0x4c, "MI_ISP_IQ_BRIGHTNESS_TYPE_t size");
static_assert(offsetof(MI_ISP_IQ_BRIGHTNESS_TYPE_t, u32Lev) == 0x48, "MI_ISP_IQ_BRIGHTNESS_TYPE_t.u32Lev");
static_assert(sizeof(MI_ISP_IQ_CONTRAST_TYPE_t) == 0x4c, "MI_ISP_IQ_CONTRAST_TYPE_t size");
static_assert(sizeof(MI_ISP_IQ_SATURATION_TYPE_t) == 0x1a0, "MI_ISP_IQ_SATURATION_TYPE_t size");
static_assert(offsetof(MI_ISP_IQ_SATURATION_TYPE_t, u8SatAllStr) == 0x188, "MI_ISP_IQ_SATURATION_TYPE_t.u8SatAllStr");
static_assert(sizeof(MI_ISP_IQ_COLORTOGRAY_TYPE_t) == 4, "MI_ISP_IQ_COLORTOGRAY_TYPE_t size");

static_assert(sizeof(MI_SCL_DevAttr_t) == 4, "MI_SCL_DevAttr_t size");
static_assert(sizeof(MI_SCL_ChannelAttr_t) == 4, "MI_SCL_ChannelAttr_t size");
static_assert(sizeof(MI_SCL_ChnParam_t) == 4, "MI_SCL_ChnParam_t size");
static_assert(sizeof(MI_SCL_OutPortParam_t) == 0x18, "MI_SCL_OutPortParam_t size");
static_assert(offsetof(MI_SCL_OutPortParam_t, bMirror) == 0x0c, "MI_SCL_OutPortParam_t.bMirror");
static_assert(offsetof(MI_SCL_OutPortParam_t, bFlip) == 0x0d, "MI_SCL_OutPortParam_t.bFlip");
static_assert(offsetof(MI_SCL_OutPortParam_t, ePixelFormat) == 0x10, "MI_SCL_OutPortParam_t.ePixelFormat");
static_assert(offsetof(MI_SCL_OutPortParam_t, eCompressMode) == 0x14, "MI_SCL_OutPortParam_t.eCompressMode");

static_assert(sizeof(MI_DISP_VidWinRect_t) == 8, "MI_DISP_VidWinRect_t size");
static_assert(sizeof(MI_DISP_VideoLayerSize_t) == 8, "MI_DISP_VideoLayerSize_t size");
static_assert(offsetof(MI_DISP_VideoLayerSize_t, u16Height) == 4, "MI_DISP_VideoLayerSize_t.u16Height");
static_assert(sizeof(MI_DISP_PubAttr_t) == 0x34, "MI_DISP_PubAttr_t size");
static_assert(sizeof(MI_DISP_VideoLayerAttr_t) == 0x14, "MI_DISP_VideoLayerAttr_t size");
static_assert(offsetof(MI_DISP_VideoLayerAttr_t, ePixFormat) == 0x10, "MI_DISP_VideoLayerAttr_t.ePixFormat");
static_assert(sizeof(MI_DISP_InputPortAttr_t) == 0x0c, "MI_DISP_InputPortAttr_t size");
static_assert(offsetof(MI_DISP_InputPortAttr_t, u16SrcWidth) == 8, "MI_DISP_InputPortAttr_t.u16SrcWidth");
static_assert(offsetof(MI_DISP_InputPortAttr_t, u16SrcHeight) == 0x0a, "MI_DISP_InputPortAttr_t.u16SrcHeight");

#if defined(__arm__)
static_assert(sizeof(MI_HDMI_InitParam_t) == 8, "MI_HDMI_InitParam_t size");
#endif
static_assert(sizeof(MI_HDMI_VideoAttr_t) == 0x18, "MI_HDMI_VideoAttr_t size");
static_assert(offsetof(MI_HDMI_VideoAttr_t, eDeepColorMode) == 0x14, "MI_HDMI_VideoAttr_t.eDeepColorMode");
static_assert(sizeof(MI_HDMI_AudioAttr_t) == 0x10, "MI_HDMI_AudioAttr_t size");
static_assert(sizeof(MI_HDMI_Attr_t) == 0x30, "MI_HDMI_Attr_t size");
static_assert(offsetof(MI_HDMI_Attr_t, stVideoAttr) == 4, "MI_HDMI_Attr_t.stVideoAttr");
static_assert(offsetof(MI_HDMI_Attr_t, stAudioAttr) == 0x1c, "MI_HDMI_Attr_t.stAudioAttr");

static_assert(sizeof(MI_VENC_InitParam_t) == 8, "MI_VENC_InitParam_t size");
static_assert(sizeof(MI_VENC_AttrH264_t) == 0x24, "MI_VENC_AttrH264_t size");
static_assert(sizeof(MI_VENC_AttrJpeg_t) == 0x20, "MI_VENC_AttrJpeg_t size");
static_assert(sizeof(MI_VENC_Attr_t) == 0x28, "MI_VENC_Attr_t size");
static_assert(sizeof(MI_VENC_AttrH264Cbr_t) == 0x18, "MI_VENC_AttrH264Cbr_t size");
static_assert(sizeof(MI_VENC_AttrMjpegFixQp_t) == 0x0c, "MI_VENC_AttrMjpegFixQp_t size");
static_assert(sizeof(MI_VENC_RcAttr_t) == 0x24, "MI_VENC_RcAttr_t size");
static_assert(sizeof(MI_VENC_ChnAttr_t) == 0x4c, "MI_VENC_ChnAttr_t size");
static_assert(offsetof(MI_VENC_ChnAttr_t, stRcAttr) == 0x28, "MI_VENC_ChnAttr_t.stRcAttr");
static_assert(sizeof(MI_VENC_InputSourceConfig_t) == 4, "MI_VENC_InputSourceConfig_t size");
static_assert(sizeof(MI_VENC_ChnStat_t) == 0x28, "MI_VENC_ChnStat_t size");
static_assert(offsetof(MI_VENC_ChnStat_t, u32CurPacks) == 0x10, "MI_VENC_ChnStat_t.u32CurPacks");
#if defined(__arm__)
static_assert(sizeof(MI_VENC_Pack_t) == 0xb8, "MI_VENC_Pack_t size");
static_assert(offsetof(MI_VENC_Pack_t, pu8Addr) == 8, "MI_VENC_Pack_t.pu8Addr");
static_assert(offsetof(MI_VENC_Pack_t, u32Len) == 0x0c, "MI_VENC_Pack_t.u32Len");
static_assert(offsetof(MI_VENC_Pack_t, u64PTS) == 0x10, "MI_VENC_Pack_t.u64PTS");
static_assert(sizeof(MI_VENC_Stream_t) == 0x48, "MI_VENC_Stream_t size");
static_assert(offsetof(MI_VENC_Stream_t, u32PackCount) == 4, "MI_VENC_Stream_t.u32PackCount");
#endif

extern "C" {
// MI_SYS
using Fn_MI_SYS_Init = MI_S32 (*)(MI_U16 u16SocId);
using Fn_MI_SYS_Exit = MI_S32 (*)(MI_U16 u16SocId);
using Fn_MI_SYS_GetVersion = MI_S32 (*)(MI_U16 u16SocId, MI_SYS_Version_t* pstVersion);
using Fn_MI_SYS_BindChnPort2 = MI_S32 (*)(MI_U16 u16SocId, MI_SYS_ChnPort_t* pstSrc, MI_SYS_ChnPort_t* pstDst,
                                          MI_U32 u32SrcFrmrate, MI_U32 u32DstFrmrate, uint32_t eBindType, MI_U32 u32BindParam);
using Fn_MI_SYS_UnBindChnPort = MI_S32 (*)(MI_U16 u16SocId, MI_SYS_ChnPort_t* pstSrc, MI_SYS_ChnPort_t* pstDst);
using Fn_MI_SYS_SetChnOutputPortDepth = MI_S32 (*)(MI_U16 u16SocId, MI_SYS_ChnPort_t* pstChnPort,
                                                   MI_U32 u32UserFrameDepth, MI_U32 u32BufQueueDepth);

// MI_SNR
using Fn_MI_SNR_InitDev = MI_S32 (*)(void* pstInitParam);
using Fn_MI_SNR_DeInitDev = MI_S32 (*)(void);
using Fn_MI_SNR_SetPlaneMode = MI_S32 (*)(MI_SNR_PADID ePADId, MI_BOOL bEnable);
using Fn_MI_SNR_QueryResCount = MI_S32 (*)(MI_SNR_PADID ePADId, MI_U32* pu32ResCount);
using Fn_MI_SNR_GetRes = MI_S32 (*)(MI_SNR_PADID ePADId, MI_U8 u8ResIdx, MI_SNR_Res_t* pstRes);
using Fn_MI_SNR_SetRes = MI_S32 (*)(MI_SNR_PADID ePADId, MI_U8 u8ResIdx);
using Fn_MI_SNR_Enable = MI_S32 (*)(MI_SNR_PADID ePADId);
using Fn_MI_SNR_Disable = MI_S32 (*)(MI_SNR_PADID ePADId);
using Fn_MI_SNR_GetPadInfo = MI_S32 (*)(MI_SNR_PADID ePADId, MI_SNR_PADInfo_t* pstPadInfo);
using Fn_MI_SNR_GetPlaneInfo = MI_S32 (*)(MI_SNR_PADID ePADId, MI_U32 u32PlaneID, MI_SNR_PlaneInfo_t* pstPlaneInfo);
using Fn_MI_SNR_SetFps = MI_S32 (*)(MI_SNR_PADID ePADId, MI_U32 u32Fps);

// MI_VIF
using Fn_MI_VIF_CreateDevGroup = MI_S32 (*)(MI_VIF_GROUP GroupId, MI_VIF_GroupAttr_t* pstGroupAttr);
using Fn_MI_VIF_DestroyDevGroup = MI_S32 (*)(MI_VIF_GROUP GroupId);
using Fn_MI_VIF_SetDevAttr = MI_S32 (*)(MI_VIF_DEV DevId, MI_VIF_DevAttr_t* pstDevAttr);
using Fn_MI_VIF_EnableDev = MI_S32 (*)(MI_VIF_DEV DevId);
using Fn_MI_VIF_DisableDev = MI_S32 (*)(MI_VIF_DEV DevId);
using Fn_MI_VIF_SetOutputPortAttr = MI_S32 (*)(MI_VIF_DEV DevId, MI_VIF_PORT PortId, MI_VIF_OutputPortAttr_t* pstAttr);
using Fn_MI_VIF_EnableOutputPort = MI_S32 (*)(MI_VIF_DEV DevId, MI_VIF_PORT PortId);
using Fn_MI_VIF_DisableOutputPort = MI_S32 (*)(MI_VIF_DEV DevId, MI_VIF_PORT PortId);

// MI_ISP
using Fn_MI_ISP_CreateDevice = MI_S32 (*)(MI_ISP_DEV DevId, MI_ISP_DevAttr_t* pstDevAttr);
using Fn_MI_ISP_DestoryDevice = MI_S32 (*)(MI_ISP_DEV DevId);
using Fn_MI_ISP_CreateChannel = MI_S32 (*)(MI_ISP_DEV DevId, MI_ISP_CHANNEL ChnId, MI_ISP_ChannelAttr_t* pstAttr);
using Fn_MI_ISP_DestroyChannel = MI_S32 (*)(MI_ISP_DEV DevId, MI_ISP_CHANNEL ChnId);
using Fn_MI_ISP_SetChnParam = MI_S32 (*)(MI_ISP_DEV DevId, MI_ISP_CHANNEL ChnId, MI_ISP_ChnParam_t* pstParam);
using Fn_MI_ISP_StartChannel = MI_S32 (*)(MI_ISP_DEV DevId, MI_ISP_CHANNEL ChnId);
using Fn_MI_ISP_StopChannel = MI_S32 (*)(MI_ISP_DEV DevId, MI_ISP_CHANNEL ChnId);
using Fn_MI_ISP_SetOutputPortParam = MI_S32 (*)(MI_ISP_DEV DevId, MI_ISP_CHANNEL ChnId, MI_ISP_PORT PortId, MI_ISP_OutPortParam_t* pstParam);
using Fn_MI_ISP_EnableOutputPort = MI_S32 (*)(MI_ISP_DEV DevId, MI_ISP_CHANNEL ChnId, MI_ISP_PORT PortId);
using Fn_MI_ISP_DisableOutputPort = MI_S32 (*)(MI_ISP_DEV DevId, MI_ISP_CHANNEL ChnId, MI_ISP_PORT PortId);
using Fn_MI_ISP_API_CmdLoadBinFile = MI_S32 (*)(MI_ISP_DEV DevId, MI_ISP_CHANNEL ChnId, char* filepath, MI_U32 user_key);

// MI_ISP AE / IQ
using Fn_MI_ISP_AE_SetEVComp = MI_S32 (*)(MI_ISP_DEV DevId, MI_ISP_CHANNEL ChnId, MI_ISP_AE_EV_COMP_TYPE_t* pstEv);
using Fn_MI_ISP_AE_SetExpoMode = MI_S32 (*)(MI_ISP_DEV DevId, MI_ISP_CHANNEL ChnId, uint32_t* peExpoMode);
using Fn_MI_ISP_AE_SetFlicker = MI_S32 (*)(MI_ISP_DEV DevId, MI_ISP_CHANNEL ChnId, uint32_t* peFlicker);
using Fn_MI_ISP_IQ_GetBrightness = MI_S32 (*)(MI_ISP_DEV DevId, MI_ISP_CHANNEL ChnId, MI_ISP_IQ_BRIGHTNESS_TYPE_t* pstAttr);
using Fn_MI_ISP_IQ_SetBrightness = MI_S32 (*)(MI_ISP_DEV DevId, MI_ISP_CHANNEL ChnId, MI_ISP_IQ_BRIGHTNESS_TYPE_t* pstAttr);
using Fn_MI_ISP_IQ_GetContrast = MI_S32 (*)(MI_ISP_DEV DevId, MI_ISP_CHANNEL ChnId, MI_ISP_IQ_CONTRAST_TYPE_t* pstAttr);
using Fn_MI_ISP_IQ_SetContrast = MI_S32 (*)(MI_ISP_DEV DevId, MI_ISP_CHANNEL ChnId, MI_ISP_IQ_CONTRAST_TYPE_t* pstAttr);
using Fn_MI_ISP_IQ_GetSaturation = MI_S32 (*)(MI_ISP_DEV DevId, MI_ISP_CHANNEL ChnId, MI_ISP_IQ_SATURATION_TYPE_t* pstAttr);
using Fn_MI_ISP_IQ_SetSaturation = MI_S32 (*)(MI_ISP_DEV DevId, MI_ISP_CHANNEL ChnId, MI_ISP_IQ_SATURATION_TYPE_t* pstAttr);
using Fn_MI_ISP_IQ_SetColorToGray = MI_S32 (*)(MI_ISP_DEV DevId, MI_ISP_CHANNEL ChnId, MI_ISP_IQ_COLORTOGRAY_TYPE_t* pstAttr);

// MI_SCL
using Fn_MI_SCL_CreateDevice = MI_S32 (*)(MI_SCL_DEV DevId, MI_SCL_DevAttr_t* pstDevAttr);
using Fn_MI_SCL_DestroyDevice = MI_S32 (*)(MI_SCL_DEV DevId);
using Fn_MI_SCL_CreateChannel = MI_S32 (*)(MI_SCL_DEV DevId, MI_SCL_CHANNEL ChnId, MI_SCL_ChannelAttr_t* pstAttr);
using Fn_MI_SCL_DestroyChannel = MI_S32 (*)(MI_SCL_DEV DevId, MI_SCL_CHANNEL ChnId);
using Fn_MI_SCL_SetChnParam = MI_S32 (*)(MI_SCL_DEV DevId, MI_SCL_CHANNEL ChnId, MI_SCL_ChnParam_t* pstParam);
using Fn_MI_SCL_StartChannel = MI_S32 (*)(MI_SCL_DEV DevId, MI_SCL_CHANNEL ChnId);
using Fn_MI_SCL_StopChannel = MI_S32 (*)(MI_SCL_DEV DevId, MI_SCL_CHANNEL ChnId);
using Fn_MI_SCL_SetOutputPortParam = MI_S32 (*)(MI_SCL_DEV DevId, MI_SCL_CHANNEL ChnId, MI_SCL_PORT PortId, MI_SCL_OutPortParam_t* pstParam);
using Fn_MI_SCL_EnableOutputPort = MI_S32 (*)(MI_SCL_DEV DevId, MI_SCL_CHANNEL ChnId, MI_SCL_PORT PortId);
using Fn_MI_SCL_DisableOutputPort = MI_S32 (*)(MI_SCL_DEV DevId, MI_SCL_CHANNEL ChnId, MI_SCL_PORT PortId);

// MI_DISP
using Fn_MI_DISP_InitDev = MI_S32 (*)(void* pstInitParam);
using Fn_MI_DISP_SetPubAttr = MI_S32 (*)(MI_DISP_DEV DispDev, MI_DISP_PubAttr_t* pstPubAttr);
using Fn_MI_DISP_Enable = MI_S32 (*)(MI_DISP_DEV DispDev);
using Fn_MI_DISP_Disable = MI_S32 (*)(MI_DISP_DEV DispDev);
using Fn_MI_DISP_BindVideoLayer = MI_S32 (*)(MI_DISP_LAYER DispLayer, MI_DISP_DEV DispDev);
using Fn_MI_DISP_UnBindVideoLayer = MI_S32 (*)(MI_DISP_LAYER DispLayer, MI_DISP_DEV DispDev);
using Fn_MI_DISP_SetVideoLayerAttr = MI_S32 (*)(MI_DISP_LAYER DispLayer, MI_DISP_VideoLayerAttr_t* pstLayerAttr);
using Fn_MI_DISP_EnableVideoLayer = MI_S32 (*)(MI_DISP_LAYER DispLayer);
using Fn_MI_DISP_DisableVideoLayer = MI_S32 (*)(MI_DISP_LAYER DispLayer);
using Fn_MI_DISP_SetInputPortAttr = MI_S32 (*)(MI_DISP_LAYER DispLayer, MI_DISP_INPUTPORT PortId, MI_DISP_InputPortAttr_t* pstPortAttr);
using Fn_MI_DISP_EnableInputPort = MI_S32 (*)(MI_DISP_LAYER DispLayer, MI_DISP_INPUTPORT PortId);
using Fn_MI_DISP_DisableInputPort = MI_S32 (*)(MI_DISP_LAYER DispLayer, MI_DISP_INPUTPORT PortId);
using Fn_MI_DISP_PauseInputPort = MI_S32 (*)(MI_DISP_LAYER DispLayer, MI_DISP_INPUTPORT PortId);
using Fn_MI_DISP_ResumeInputPort = MI_S32 (*)(MI_DISP_LAYER DispLayer, MI_DISP_INPUTPORT PortId);
using Fn_MI_DISP_SetInputPortSyncMode = MI_S32 (*)(MI_DISP_LAYER DispLayer, MI_DISP_INPUTPORT PortId, uint32_t eMode);

// MI_HDMI
using Fn_MI_HDMI_Init = MI_S32 (*)(MI_HDMI_InitParam_t* pstInitParam);
using Fn_MI_HDMI_Open = MI_S32 (*)(MI_HDMI_DeviceId_e eHdmi);
using Fn_MI_HDMI_Close = MI_S32 (*)(MI_HDMI_DeviceId_e eHdmi);
using Fn_MI_HDMI_GetAttr = MI_S32 (*)(MI_HDMI_DeviceId_e eHdmi, MI_HDMI_Attr_t* pstAttr);
using Fn_MI_HDMI_SetAttr = MI_S32 (*)(MI_HDMI_DeviceId_e eHdmi, MI_HDMI_Attr_t* pstAttr);
using Fn_MI_HDMI_Start = MI_S32 (*)(MI_HDMI_DeviceId_e eHdmi);
using Fn_MI_HDMI_Stop = MI_S32 (*)(MI_HDMI_DeviceId_e eHdmi);

// MI_VENC
using Fn_MI_VENC_CreateDev = MI_S32 (*)(MI_VENC_DEV VeDev, MI_VENC_InitParam_t* pstInitParam);
using Fn_MI_VENC_DestroyDev = MI_S32 (*)(MI_VENC_DEV VeDev);
using Fn_MI_VENC_CreateChn = MI_S32 (*)(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ChnAttr_t* pstAttr);
using Fn_MI_VENC_DestroyChn = MI_S32 (*)(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn);
using Fn_MI_VENC_SetInputSourceConfig = MI_S32 (*)(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_InputSourceConfig_t* pstInputSourceConfig);
using Fn_MI_VENC_StartRecvPic = MI_S32 (*)(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn);
using Fn_MI_VENC_StopRecvPic = MI_S32 (*)(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn);
using Fn_MI_VENC_Query = MI_S32 (*)(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ChnStat_t* pstStat);
using Fn_MI_VENC_GetStream = MI_S32 (*)(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_Stream_t* pstStream, MI_S32 s32MilliSec);
using Fn_MI_VENC_ReleaseStream = MI_S32 (*)(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_Stream_t* pstStream);
using Fn_MI_VENC_RequestIdr = MI_S32 (*)(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_BOOL bInstant);

// CUS3A
using Fn_CUS3A_Init = int (*)(void);
using Fn_CUS3A_Release = int (*)(void);
using Fn_CUS3A_RegInterfaceEX = int (*)(MI_ISP_DEV DevId, MI_ISP_CHANNEL ChnId, int eType, void* pIspAdapter);
using Fn_CUS3A_GetAlgoStatus = void (*)(MI_ISP_DEV DevId, MI_ISP_CHANNEL ChnId, uint32_t* status);
}
