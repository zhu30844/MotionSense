/* The VI device, the ISP and the three pipelines: set up and torn down. */
#include <stdint.h>
#include <stdlib.h>

#include "motionsense/media.h"
#include "motionsense/config.h"

#include "log.h"
#include "media_internal.h"

#include "rk_mpi_ivs.h"
#include "rk_mpi_sys.h"
#include "rk_mpi_venc.h"
#include "rk_mpi_vi.h"
#include "rk_aiq_user_api2_sysctl.h"

/* ------------------------------------------------------------------ */
/* VI device                                                          */
/* ------------------------------------------------------------------ */
int vi_dev_init(void)
{
    VI_DEV_ATTR_S attr = {0};
    VI_DEV_BIND_PIPE_S bind_pipe = {0};

    int ret = RK_MPI_VI_GetDevAttr(VI_DEV_ID, &attr);
    if (ret == RK_ERR_VI_NOT_CONFIG)
    {
        ret = RK_MPI_VI_SetDevAttr(VI_DEV_ID, &attr);
        if (ret != RK_SUCCESS)
        {
            MS_LOG_ERROR("VI_SetDevAttr: %#x\n", ret);
            return -1;
        }
    }

    if (RK_MPI_VI_GetDevIsEnable(VI_DEV_ID) != RK_SUCCESS)
    {
        if (RK_MPI_VI_EnableDev(VI_DEV_ID) != RK_SUCCESS)
        {
            MS_LOG_ERROR("VI_EnableDev failed\n");
            return -1;
        }
        bind_pipe.u32Num = 1;
        bind_pipe.PipeId[0] = VI_PIPE_ID;
        if (RK_MPI_VI_SetDevBindPipe(VI_DEV_ID, &bind_pipe) != RK_SUCCESS)
        {
            MS_LOG_ERROR("VI_SetDevBindPipe failed\n");
            return -1;
        }
    }
    return 0;
}

void vi_dev_deinit(void)
{
    RK_MPI_VI_DisableDev(VI_DEV_ID);
}

/* ------------------------------------------------------------------ */
/* ISP (rkaiq) — direct uAPI2 calls                                   */
/* ------------------------------------------------------------------ */
static rk_aiq_sys_ctx_t *s_aiq_ctx;

int aiq_init(void)
{
    rk_aiq_working_mode_t mode = RK_AIQ_WORKING_MODE_NORMAL;
    setenv("HDR_MODE", "0", 1);

    rk_aiq_static_info_t info;
    if (rk_aiq_uapi2_sysctl_enumStaticMetasByPhyId(0, &info) != 0)
    {
        MS_LOG_ERROR("aiq enumStaticMetas failed\n");
        return -1;
    }
    rk_aiq_uapi2_sysctl_preInit_devBufCnt(info.sensor_info.sensor_name, "rkraw_rx", 2);

    s_aiq_ctx = rk_aiq_uapi2_sysctl_init(info.sensor_info.sensor_name,
                                         CFG_ISP_IQ_DIR, NULL, NULL);
    if (!s_aiq_ctx)
    {
        MS_LOG_ERROR("aiq sysctl_init failed\n");
        return -1;
    }
    if (rk_aiq_uapi2_sysctl_prepare(s_aiq_ctx, 0, 0, mode) != 0)
    {
        MS_LOG_ERROR("aiq sysctl_prepare failed\n");
        rk_aiq_uapi2_sysctl_deinit(s_aiq_ctx);
        s_aiq_ctx = NULL;
        return -1;
    }

    if (rk_aiq_uapi2_sysctl_start(s_aiq_ctx) != 0)
    {
        MS_LOG_ERROR("aiq sysctl_start failed\n");
        rk_aiq_uapi2_sysctl_deinit(s_aiq_ctx);
        s_aiq_ctx = NULL;
        return -1;
    }
    return 0;
}

void aiq_stop(void)
{
    if (!s_aiq_ctx)
        return;
    rk_aiq_uapi2_sysctl_stop(s_aiq_ctx, false);
    rk_aiq_uapi2_sysctl_deinit(s_aiq_ctx);
    s_aiq_ctx = NULL;
}

int venc_set_framerate(int chn, int fps)
{
    VENC_CHN_ATTR_S attr;
    int ret = RK_MPI_VENC_GetChnAttr(chn, &attr);
    if (ret != RK_SUCCESS)
    {
        MS_LOG_ERROR("VENC_GetChnAttr(%d) = %#x\n", chn, ret);
        return -1;
    }
    attr.stRcAttr.stH264Cbr.u32BitRate = g_cfg.record.bitrate_kbps;
    attr.stRcAttr.stH264Cbr.u32SrcFrameRateNum = (uint32_t)fps;
    attr.stRcAttr.stH264Cbr.u32SrcFrameRateDen = 1;
    attr.stRcAttr.stH264Cbr.u32Gop = (uint32_t)g_cfg.record.gop;
    ret = RK_MPI_VENC_SetChnAttr(chn, &attr);
    if (ret != RK_SUCCESS)
    {
        MS_LOG_ERROR("VENC_SetChnAttr(%d) = %#x\n", chn, ret);
        return -1;
    }
    return 0;
}

/* ------------------------------------------------------------------ */
/* Record stream: H264 for HLS                                        */
/* ------------------------------------------------------------------ */
int record_pipeline_init(void)
{
    VI_CHN_ATTR_S vi = {0};
    VENC_CHN_ATTR_S ve = {0};
    // vi configured
    {
        vi.stIspOpt.u32BufCount = 2;
        vi.stIspOpt.enMemoryType = VI_V4L2_MEMORY_TYPE_DMABUF;
        vi.stIspOpt.stMaxSize.u32Width = g_cfg.record.width;
        vi.stIspOpt.stMaxSize.u32Height = g_cfg.record.height;
        vi.stSize.u32Width = g_cfg.record.width;
        vi.stSize.u32Height = g_cfg.record.height;
        vi.enPixelFormat = RK_FMT_YUV420SP;
        vi.u32Depth = 1;
        vi.enCompressMode = COMPRESS_MODE_NONE;
        vi.stFrameRate.s32SrcFrameRate = g_cfg.record.fps;
        vi.stFrameRate.s32DstFrameRate = g_cfg.record.fps;
    }
    if (RK_MPI_VI_SetChnAttr(VI_DEV_ID, VENC_CHN_RECORD, &vi) != RK_SUCCESS ||
        RK_MPI_VI_EnableChn(VI_DEV_ID, VENC_CHN_RECORD) != RK_SUCCESS)
    {
        MS_LOG_ERROR("VI chn 0 failed\n");
        return -1;
    }

    // venc create
    {
        ve.stVencAttr.enType = RK_VIDEO_ID_AVC;
        ve.stVencAttr.u32Profile = 100;
        ve.stVencAttr.enPixelFormat = RK_FMT_YUV420SP;
        ve.stVencAttr.u32MaxPicWidth = g_cfg.record.width;
        ve.stVencAttr.u32MaxPicHeight = g_cfg.record.height;
        ve.stVencAttr.u32PicWidth = g_cfg.record.width;
        ve.stVencAttr.u32PicHeight = g_cfg.record.height;
        ve.stVencAttr.u32VirWidth = g_cfg.record.width;
        ve.stVencAttr.u32VirHeight = g_cfg.record.height;
        ve.stVencAttr.u32StreamBufCnt = 4;
        ve.stVencAttr.u32BufSize = g_cfg.record.width * g_cfg.record.height * 3 / 2;
        ve.stRcAttr.enRcMode = VENC_RC_MODE_H264CBR;
        ve.stRcAttr.stH264Cbr.u32Gop = (uint32_t)g_cfg.record.gop;
        ve.stRcAttr.stH264Cbr.u32BitRate = g_cfg.record.bitrate_kbps;
        ve.stRcAttr.stH264Cbr.u32SrcFrameRateNum = (uint32_t)g_cfg.record.fps;
        ve.stRcAttr.stH264Cbr.u32SrcFrameRateDen = 1;
        ve.stGopAttr.enGopMode = VENC_GOPMODE_NORMALP;
    }
    if (RK_MPI_VENC_CreateChn(VENC_CHN_RECORD, &ve) != RK_SUCCESS)
    {
        MS_LOG_ERROR("VENC 0 create failed\n");
        return -1;
    }

    RK_MPI_VENC_EnableMotionDeblur(VENC_CHN_RECORD, RK_TRUE);
    RK_MPI_VENC_SetMotionDeblurStrength(VENC_CHN_RECORD, 3);

    VENC_DEBREATHEFFECT_S debrth = {.bEnable = RK_TRUE, .s32Strength1 = 16};
    RK_MPI_VENC_SetDeBreathEffect(VENC_CHN_RECORD, &debrth);

    VENC_RC_PARAM_S rcp;
    RK_MPI_VENC_GetRcParam(VENC_CHN_RECORD, &rcp);
    {
        rcp.stParamH264.u32MinQp = 10;
        rcp.stParamH264.u32FrmMinIQp = 26;
        rcp.stParamH264.u32FrmMinQp = 28;
        rcp.stParamH264.u32FrmMaxIQp = 51;
        rcp.stParamH264.u32FrmMaxQp = 51;
    }
    RK_MPI_VENC_SetRcParam(VENC_CHN_RECORD, &rcp);

    VENC_ANTI_RING_S ring;
    RK_MPI_VENC_GetAntiRing(VENC_CHN_RECORD, &ring);
    ring.u32AntiRing = 2;
    RK_MPI_VENC_SetAntiRing(VENC_CHN_RECORD, &ring);
    VENC_ANTI_LINE_S line;
    RK_MPI_VENC_GetAntiLine(VENC_CHN_RECORD, &line);
    line.u32AntiLine = 2;
    RK_MPI_VENC_SetAntiLine(VENC_CHN_RECORD, &line);
    VENC_LAMBDA_S lambda;
    RK_MPI_VENC_GetLambda(VENC_CHN_RECORD, &lambda);
    lambda.u32Lambda = 4;
    RK_MPI_VENC_SetLambda(VENC_CHN_RECORD, &lambda);

    VENC_FILTER_S flt;
    RK_MPI_VENC_GetFilter(VENC_CHN_RECORD, &flt);
    flt.u32StrengthI = 0;
    flt.u32StrengthP = 0;
    RK_MPI_VENC_SetFilter(VENC_CHN_RECORD, &flt);

    VENC_RECV_PIC_PARAM_S recv = {.s32RecvPicNum = -1};
    RK_MPI_VENC_StartRecvFrame(VENC_CHN_RECORD, &recv);

    return 0;
}

void record_pipeline_deinit(void)
{
    RK_MPI_VENC_StopRecvFrame(VENC_CHN_RECORD);
    RK_MPI_VENC_DestroyChn(VENC_CHN_RECORD);
    RK_MPI_VI_DisableChn(VI_DEV_ID, VENC_CHN_RECORD);
}

/* ------------------------------------------------------------------ */
/* IVS motion detection                                               */
/* ------------------------------------------------------------------ */
int motion_pipeline_init(void)
{
    /* VI_PHY_CHN_BYPATH_SAMPLING (Chn:4) requires VI_PHY_CHN_BYPATH (Chn:2)
     * to be started first — kernel returns "no start" otherwise.
     * Bypass path runs at record/2 resolution; 4x4 sampling produces /4 of that. */
    VI_CHN_ATTR_S vi_bypass = {0};
    vi_bypass.stIspOpt.u32BufCount = 2;
    vi_bypass.stIspOpt.enMemoryType = VI_V4L2_MEMORY_TYPE_DMABUF;
    vi_bypass.stIspOpt.stMaxSize.u32Width = g_cfg.record.width / 2;
    vi_bypass.stIspOpt.stMaxSize.u32Height = g_cfg.record.height / 2;
    vi_bypass.stSize.u32Width = g_cfg.record.width / 2;
    vi_bypass.stSize.u32Height = g_cfg.record.height / 2;
    vi_bypass.enPixelFormat = RK_FMT_YUV420SP;
    vi_bypass.stFrameRate.s32SrcFrameRate = g_cfg.ivs.fps;
    vi_bypass.stFrameRate.s32DstFrameRate = g_cfg.ivs.fps;
    vi_bypass.enCompressMode = COMPRESS_MODE_NONE;
    if (RK_MPI_VI_SetChnAttr(VI_PIPE_ID, VI_PHY_CHN_BYPATH, &vi_bypass) != RK_SUCCESS ||
        RK_MPI_VI_EnableChn(VI_PIPE_ID, VI_PHY_CHN_BYPATH) != RK_SUCCESS)
    {
        MS_LOG_ERROR("VI VI_PHY_CHN_BYPATH failed\n");
        return -1;
    }

    VI_CHN_ATTR_S vi = {0};
    {
        vi.stIspOpt.u32BufCount = 3;
        vi.stIspOpt.enMemoryType = VI_V4L2_MEMORY_TYPE_DMABUF;
        vi.stIspOpt.stMaxSize.u32Width = g_cfg.ivs.width;
        vi.stIspOpt.stMaxSize.u32Height = g_cfg.ivs.height;
        vi.stSize.u32Width = g_cfg.ivs.width;
        vi.stSize.u32Height = g_cfg.ivs.height;
        vi.enPixelFormat = RK_FMT_YUV420SP;
        vi.stFrameRate.s32SrcFrameRate = g_cfg.ivs.fps;
        vi.stFrameRate.s32DstFrameRate = g_cfg.ivs.fps;
        vi.enCompressMode = COMPRESS_MODE_NONE;
    }
    if (RK_MPI_VI_SetChnAttr(VI_PIPE_ID, VI_PHY_CHN_BYPATH_SAMPLING, &vi) != RK_SUCCESS ||
        RK_MPI_VI_EnableChn(VI_PIPE_ID, VI_PHY_CHN_BYPATH_SAMPLING) != RK_SUCCESS)
    {
        RK_MPI_VI_DisableChn(VI_PIPE_ID, VI_PHY_CHN_BYPATH);
        MS_LOG_ERROR("VI VI_PHY_CHN_BYPATH_SAMPLING failed\n");
        return -1;
    }
    // IVS channel 0
    IVS_CHN_ATTR_S ivs = {0};
    {
        ivs.enMode = IVS_MODE_MD;
        ivs.u32PicWidth = g_cfg.record.width;
        ivs.u32PicHeight = g_cfg.record.height;
        ivs.enPixelFormat = RK_FMT_YUV420SP;
        ivs.bMDEnable = RK_TRUE;
        ivs.s32MDInterval = g_cfg.ivs.md_interval;
        // ivs.bMDNightMode     = g_cfg.ivs.md_night_mode ? RK_TRUE : RK_FALSE;
        ivs.u32MDSensibility = (uint32_t)g_cfg.ivs.md_sensibility;
    }
    if (RK_MPI_IVS_CreateChn(IVS_CHN_ID, &ivs) != RK_SUCCESS)
    {
        MS_LOG_ERROR("Create IVS_CHN_ID failed\n");
        return -1;
    }
    IVS_MD_ATTR_S md = {0};
    RK_MPI_IVS_GetMdAttr(IVS_CHN_ID, &md);
    {
        md.s32ThreshSad = g_cfg.ivs.thresh_sad;
        md.s32ThreshMove = g_cfg.ivs.thresh_move;
        md.s32SwitchSad = 0;
    }
    RK_MPI_IVS_SetMdAttr(IVS_CHN_ID, &md);

    // Bind VI to IVS
    if (RK_MPI_SYS_Bind(
            &(MPP_CHN_S){RK_ID_VI, VI_PIPE_ID, VI_PHY_CHN_BYPATH_SAMPLING},
            &(MPP_CHN_S){RK_ID_IVS, IVS_DEV_ID, IVS_CHN_ID}) != RK_SUCCESS)
    {
        MS_LOG_ERROR("bind VI-IVS failed\n");
        return -1;
    }
    return 0;
}

void motion_pipeline_deinit(void)
{
    RK_MPI_SYS_UnBind(
        &(MPP_CHN_S){RK_ID_VI, VI_PIPE_ID, VI_PHY_CHN_BYPATH_SAMPLING},
        &(MPP_CHN_S){RK_ID_IVS, IVS_DEV_ID, IVS_CHN_ID});
    RK_MPI_IVS_DestroyChn(IVS_CHN_ID);
    RK_MPI_VI_DisableChn(VI_PIPE_ID, VI_PHY_CHN_BYPATH_SAMPLING);
    RK_MPI_VI_DisableChn(VI_PIPE_ID, VI_PHY_CHN_BYPATH);
}

/* ------------------------------------------------------------------ */
/* Live view: H264 for WebRTC                                         */
/* ------------------------------------------------------------------ */
int live_pipeline_init(void)
{
    VI_CHN_ATTR_S vi = {0};
    VENC_CHN_ATTR_S ve = {0};

    {
        vi.stIspOpt.u32BufCount = 2;
        vi.stIspOpt.enMemoryType = VI_V4L2_MEMORY_TYPE_DMABUF;
        vi.stIspOpt.stMaxSize.u32Width = g_cfg.live.width;
        vi.stIspOpt.stMaxSize.u32Height = g_cfg.live.height;
        vi.stSize.u32Width = g_cfg.live.width;
        vi.stSize.u32Height = g_cfg.live.height;
        vi.enPixelFormat = RK_FMT_YUV420SP;
        vi.enCompressMode = COMPRESS_MODE_NONE;
        vi.u32Depth = 1;
        vi.stFrameRate.s32SrcFrameRate = g_cfg.record.fps;
        vi.stFrameRate.s32DstFrameRate = g_cfg.record.fps;
    }
    if (RK_MPI_VI_SetChnAttr(VI_PIPE_ID, VI_PHY_CHN_SELF, &vi) != RK_SUCCESS ||
        RK_MPI_VI_EnableChn(VI_PIPE_ID, VI_PHY_CHN_SELF) != RK_SUCCESS)
    {
        MS_LOG_ERROR("VI VI_PHY_CHN_SELF failed\n");
        return -1;
    }

    {
        ve.stVencAttr.enType = RK_VIDEO_ID_AVC;
        ve.stVencAttr.u32Profile = 100;
        ve.stVencAttr.enPixelFormat = RK_FMT_YUV420SP;
        ve.stVencAttr.u32MaxPicWidth = g_cfg.live.width;
        ve.stVencAttr.u32MaxPicHeight = g_cfg.live.height;
        ve.stVencAttr.u32PicWidth = g_cfg.live.width;
        ve.stVencAttr.u32PicHeight = g_cfg.live.height;
        ve.stVencAttr.u32VirWidth = g_cfg.live.width;
        ve.stVencAttr.u32VirHeight = g_cfg.live.height;
        ve.stVencAttr.u32StreamBufCnt = 3;
        ve.stVencAttr.u32BufSize = g_cfg.live.width * g_cfg.live.height;
        ve.stRcAttr.enRcMode = VENC_RC_MODE_H264CBR;
        ve.stRcAttr.stH264Cbr.u32Gop = (uint32_t)g_cfg.live.gop;
        ve.stRcAttr.stH264Cbr.u32BitRate = g_cfg.live.bitrate_kbps;
        ve.stRcAttr.stH264Cbr.u32SrcFrameRateNum = (uint32_t)g_cfg.record.fps;
        ve.stRcAttr.stH264Cbr.u32SrcFrameRateDen = 1;
        ve.stRcAttr.stH264Cbr.fr32DstFrameRateNum = (uint32_t)g_cfg.live.fps;
        ve.stRcAttr.stH264Cbr.fr32DstFrameRateDen = 1;
        ve.stGopAttr.enGopMode = VENC_GOPMODE_NORMALP;
    }

    VENC_CHN_PARAM_S param = {0};
    {
        param.stFrameRate.bEnable = RK_TRUE;
        param.stFrameRate.s32SrcFrmRateNum = g_cfg.record.fps;
        param.stFrameRate.s32SrcFrmRateDen = 1;
        param.stFrameRate.s32DstFrmRateNum = g_cfg.live.fps;
        param.stFrameRate.s32DstFrmRateDen = 1;
    }
    RK_MPI_VENC_SetChnParam(VENC_CHN_LIVE, &param);

    if (RK_MPI_VENC_CreateChn(VENC_CHN_LIVE, &ve) != RK_SUCCESS)
    {
        MS_LOG_ERROR("VENC live create failed\n");
        return -1;
    }

    VENC_RECV_PIC_PARAM_S recv = {.s32RecvPicNum = -1};
    RK_MPI_VENC_StartRecvFrame(VENC_CHN_LIVE, &recv);

    if (RK_MPI_SYS_Bind(
            &(MPP_CHN_S){RK_ID_VI, VI_PIPE_ID, VI_PHY_CHN_SELF},
            &(MPP_CHN_S){RK_ID_VENC, VENC_DEV_ID, VENC_CHN_LIVE}) != RK_SUCCESS)
    {
        MS_LOG_ERROR("bind VI-VENC failed\n");
        return -1;
    }
    return 0;
}

void live_pipeline_deinit(void)
{
    RK_MPI_SYS_UnBind(
        &(MPP_CHN_S){RK_ID_VI, VI_PIPE_ID, VI_PHY_CHN_SELF},
        &(MPP_CHN_S){RK_ID_VENC, VENC_DEV_ID, VENC_CHN_LIVE});
    RK_MPI_VENC_StopRecvFrame(VENC_CHN_LIVE);
    RK_MPI_VENC_DestroyChn(VENC_CHN_LIVE);
    RK_MPI_VI_DisableChn(VI_PIPE_ID, VI_PHY_CHN_SELF);
}
