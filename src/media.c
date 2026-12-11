// System headers
#include <pthread.h>
#include <stdatomic.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>
#include <unistd.h>

// App headers
#include "motionsense/media.h"
#include "motionsense/app_ctx.h"
#include "motionsense/config.h"
#include "motionsense/frame_queue.h"
#include "motionsense/utils.h"

#include "log.h"
#include "media_internal.h"

// Rockchip Media Process Interface (MPI) headers
#include "rk_mpi_ivs.h"
#include "rk_mpi_mb.h"
#include "rk_mpi_sys.h"
#include "rk_mpi_venc.h"
#include "rk_mpi_vi.h"

atomic_bool media_producers_run;
static pthread_t s_record_thr;
static pthread_t s_live_thr;
static pthread_t s_ivs_thr;
static pthread_t s_osd_thr;
static bool s_record_started, s_live_started, s_ivs_started, s_osd_started;
static bool s_osd_inited;

/* ------------------------------------------------------------------ */
/* Producer threads                                                   */
/* ------------------------------------------------------------------ */

static void *record_thread(void *arg)
{
    app_ctx_t *ctx = arg;
    VENC_STREAM_S venc_frame = {0};
    VIDEO_FRAME_INFO_S vi_frame = {0};
    venc_frame.pstPack = malloc(sizeof(VENC_PACK_S));
    if (!venc_frame.pstPack)
        return NULL;

    /* Variable-rate time-lapse: the sensor runs at a fixed rate; we downsample to
     * fps_high while moving / fps_low while idle, and rewrite each kept frame's PTS
     * so that:
     *   motion : timeline advances by the real elapsed time  → real-time playback
     *   idle   : advances by real_elapsed × fps_low/fps_high  → compressed by
     *            fps_high/fps_low (time-lapse); playback frame rate stays fps_high.
     * Everything is derived from the hardware PTS, so it stays correct even if the
     * sensor under-runs (e.g. 27 fps instead of 30). See docs/design/adaptive-timelapse-pts.md. */
    int64_t pts          = 0;    // synthesized timeline PTS (us), fed to the encoder
    int64_t last_kept_hw = -1;   // hw PTS (us) of the previous *kept* frame
    int64_t next_keep_hw = 0;    // hw PTS deadline for the next keep (rate limiter)
    int     prev_motion_state = -1;

    while (atomic_load(&media_producers_run))
    {
        if (RK_MPI_VI_GetChnFrame(VI_PIPE_ID, VENC_CHN_RECORD, &vi_frame, 2000) != RK_SUCCESS)
            continue;

        int64_t hw_pts = (int64_t)vi_frame.stVFrame.u64PTS;
        int motion_state = atomic_load(&ctx->motion_state);

        int fps_high = g_cfg.ivs.fps_high < 1 ? 1 : g_cfg.ivs.fps_high;
        int fps_low  = g_cfg.ivs.fps_low  < 1 ? 1 : g_cfg.ivs.fps_low;
        int target_fps = (motion_state == MOTION_DETECTED) ? fps_high : fps_low;
        int64_t keep_interval = 1000000 / target_fps;

        int transition = (motion_state != prev_motion_state);
        prev_motion_state = motion_state;

        /* The encoder's CBR SrcFrameRate is left constant at fps_high (set once at
         * startup): the rewritten PTS already presents fps_high to the rate control,
         * so it needs no per-transition retune. Experiment confirmed a lower declared
         * fps only inflates idle segments (~1.5x) with no benefit, and per-transition
         * SetChnAttr conflicts with the VENC guide §6.7. See docs/design/adaptive-timelapse-pts.md. */

        /* Keep gate: a hw-PTS rate limiter that downsamples the sensor to target_fps.
         * Always keep the first frame and the first frame after a mode switch. */
        if (last_kept_hw >= 0 && !transition)
        {
            if (hw_pts < next_keep_hw)
            {
                RK_MPI_VI_ReleaseChnFrame(VI_PIPE_ID, VENC_CHN_RECORD, &vi_frame);
                continue;   // drop — do not advance pts / last_kept_hw
            }
            next_keep_hw += keep_interval;
            if (next_keep_hw <= hw_pts)          // fell behind (long gap / rate change)
                next_keep_hw = hw_pts + keep_interval;
        }
        else
        {
            next_keep_hw = hw_pts + keep_interval;
        }

        /* Advance the synthesized timeline for this kept frame. */
        if (last_kept_hw < 0 || transition)
            pts += 1000000 / fps_high;                                   // nominal step, no boundary jump
        else if (motion_state == MOTION_DETECTED)
            pts += hw_pts - last_kept_hw;                                // real time
        else
            pts += (hw_pts - last_kept_hw) * fps_low / fps_high;         // time-lapse
        last_kept_hw = hw_pts;

        vi_frame.stVFrame.u64PTS = (uint64_t)pts;

        RK_MPI_VENC_SendFrame(VENC_CHN_RECORD, &vi_frame, -1);

        if (RK_MPI_VENC_GetStream(VENC_CHN_RECORD, &venc_frame, 2000) == RK_SUCCESS)
        {
            bool is_key = (venc_frame.pstPack->DataType.enH264EType == H264E_NALU_IDRSLICE) ||
                          (venc_frame.pstPack->DataType.enH264EType == H264E_NALU_ISLICE);
            void *p = RK_MPI_MB_Handle2VirAddr(venc_frame.pstPack->pMbBlk);
            fq_push(ctx->vq, p, venc_frame.pstPack->u32Len, is_key,
                    (int64_t)venc_frame.pstPack->u64PTS);
            RK_MPI_VENC_ReleaseStream(VENC_CHN_RECORD, &venc_frame);
        }

        RK_MPI_VI_ReleaseChnFrame(VI_PIPE_ID, VENC_CHN_RECORD, &vi_frame);
    }

    free(venc_frame.pstPack);
    return NULL;
}

static void *live_thread(void *arg)
{
    (void)arg;
    VENC_STREAM_S frame = {0};
    frame.pstPack = malloc(sizeof(VENC_PACK_S));
    if (!frame.pstPack)
        return NULL;

    while (atomic_load(&media_producers_run))
    {
        int ret = RK_MPI_VENC_GetStream(VENC_CHN_LIVE, &frame, 0);
        if (ret != RK_SUCCESS)
            continue;
        void *p = RK_MPI_MB_Handle2VirAddr(frame.pstPack->pMbBlk);
        web_sock_push(p, frame.pstPack->u32Len);
        RK_MPI_VENC_ReleaseStream(VENC_CHN_LIVE, &frame);
    }
    free(frame.pstPack);
    return NULL;
}

static void *ivs_thread(void *arg)
{
    app_ctx_t *ctx = arg;
    const long long cycle_ms = g_cfg.ivs.poll_ms;
    const uint32_t md_threshold =
        (uint32_t)((float)(g_cfg.ivs.width * g_cfg.ivs.height) * g_cfg.ivs.area_ratio);

    while (atomic_load(&media_producers_run))
    {
        long long t0 = now_ms();

        IVS_RESULT_INFO_S res = {0};
        if (RK_MPI_IVS_GetResults(0, &res, 1000) == RK_SUCCESS)
        {
            int state = MOTION_UNDETECTED;
            if (res.s32ResultNum == 1 &&
                res.pstResults->stMdInfo.u32Square > md_threshold)
            {
                state = MOTION_DETECTED;
            }
            int prev = atomic_load(&ctx->motion_state);
            if (state != prev)
            {
                int fps = state == MOTION_DETECTED ? g_cfg.ivs.fps_high : g_cfg.ivs.fps_low;
                atomic_store(&ctx->motion_state, state);
                atomic_store(&ctx->current_fps, fps);
                MS_LOG_INFO("motion %s, fps -> %d\n",
                         state == MOTION_DETECTED ? "START" : "STOP", fps);
            }
            RK_MPI_IVS_ReleaseResults(0, &res);
        }

        long long elapsed = now_ms() - t0;
        if (elapsed < cycle_ms)
            usleep((cycle_ms - elapsed) * 1000);
    }
    return NULL;
}

int media_init(app_ctx_t *ctx)
{
    if (RK_MPI_SYS_Init() != RK_SUCCESS)
    {
        MS_LOG_ERROR("RK_MPI_SYS_Init failed\n");
        return -1;
    }
    if (vi_dev_init() != 0)
        goto fail_sys;
    if (aiq_init() != 0)
        goto fail_vi;
    if (record_pipeline_init() != 0)
        goto fail_aiq;
    if (live_pipeline_init() != 0)
        goto fail_pipe0;
    if (motion_pipeline_init() != 0)
        goto fail_pipe1;

    /* Encoder CBR SrcFrameRate is fixed at fps_high for the whole run: the rewritten
     * PTS always presents fps_high to the rate control regardless of motion state,
     * so this is set once and never retuned (see record_thread). */
    venc_set_framerate(VENC_CHN_RECORD, g_cfg.ivs.fps_high < 1 ? 1 : g_cfg.ivs.fps_high);

    atomic_store(&media_producers_run, true);

    web_sock_srv_init();

    /* OSD: non-fatal — log and continue if font file missing. */
    if (osd_init() == 0)
    {
        s_osd_inited = true;
        if (pthread_create(&s_osd_thr, NULL, osd_thread, NULL) == 0)
            s_osd_started = true;
    }

    if (pthread_create(&s_record_thr, NULL, record_thread, ctx) != 0)
        goto fail_threads;
    s_record_started = true;
    if (pthread_create(&s_live_thr, NULL, live_thread, ctx) != 0)
        goto fail_threads;
    s_live_started = true;
    if (pthread_create(&s_ivs_thr, NULL, ivs_thread, ctx) != 0)
        goto fail_threads;
    s_ivs_started = true;

    MS_LOG_INFO("media up\n");
    return 0;

fail_threads:
    atomic_store(&media_producers_run, false);
    if (s_record_started)
        pthread_join(s_record_thr, NULL);
    if (s_live_started)
        pthread_join(s_live_thr, NULL);
    if (s_ivs_started)
        pthread_join(s_ivs_thr, NULL);
    s_record_started = s_live_started = s_ivs_started = false;
    motion_pipeline_deinit();
fail_pipe1:
    live_pipeline_deinit();
fail_pipe0:
    record_pipeline_deinit();
fail_aiq:
    aiq_stop();
fail_vi:
    vi_dev_deinit();
fail_sys:
    RK_MPI_SYS_Exit();
    return -1;
}

void media_stop(app_ctx_t *ctx)
{
    (void)ctx;
    if (!atomic_load(&media_producers_run))
        return;

    atomic_store(&media_producers_run, false);

    /* Unblock any GetStream call still parked in VENC. */
    RK_MPI_VENC_StopRecvFrame(VENC_CHN_RECORD);
    RK_MPI_VENC_StopRecvFrame(VENC_CHN_LIVE);

    if (s_osd_started)
    {
        pthread_join(s_osd_thr, NULL);
        s_osd_started = false;
    }
    if (s_record_started)
    {
        pthread_join(s_record_thr, NULL);
        s_record_started = false;
    }
    if (s_live_started)
    {
        pthread_join(s_live_thr, NULL);
        s_live_started = false;
    }
    if (s_ivs_started)
    {
        pthread_join(s_ivs_thr, NULL);
        s_ivs_started = false;
    }
    MS_LOG_INFO("media producers joined\n");

    web_sock_close();
}

void media_deinit(app_ctx_t *ctx)
{
    (void)ctx;
    media_stop(ctx);
    if (s_osd_inited)
    {
        osd_deinit();
        s_osd_inited = false;
    }
    motion_pipeline_deinit();
    live_pipeline_deinit();
    record_pipeline_deinit();
    aiq_stop();
    vi_dev_deinit();
    RK_MPI_SYS_Exit();
    MS_LOG_INFO("media down\n");
}
