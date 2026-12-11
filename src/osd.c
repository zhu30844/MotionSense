#include <iconv.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
#include <wchar.h>

#include "motionsense/media.h"
#include "motionsense/board.h"
#include "motionsense/config.h"
#include "motionsense/utils.h"

#include "log.h"
#include "media_internal.h"

#include "rk_mpi_rgn.h"
#include "rk_mpi_sys.h"

// From Rockchip example 'project'
#include "font_factory.h"
#include "osd_common.h"

/* ------------------------------------------------------------------ */
/* OSD timestamp overlay                                               */
/*                                                                     */
/* One OVERLAY_RGN per VENC channel (record=0, live=1).               */
/* The osd_thread re-renders and uploads a new ARGB8888 bitmap once    */
/* per second. Region size is fixed to the rendered text width at      */
/* init time; width never changes for a HH:MM:SS string.              */
/* ------------------------------------------------------------------ */

/* Render "HH:MM:SS  YYYY-MM-DD" into wch[]. */
static void osd_get_time_wch(wchar_t *wch, int max_wch)
{
    char buf[64];
    time_t t = time(NULL);
    strftime(buf, sizeof(buf), "%H:%M:%S  %Y-%m-%d", localtime(&t));

    size_t src_len = strlen(buf);
    size_t dst_len = (size_t)max_wch * sizeof(wchar_t);
    char *src = buf;
    char *dst = (char *)wch;
    iconv_t cd = iconv_open("WCHAR_T", "UTF-8");
    if (cd == (iconv_t)-1)
        return;
    iconv(cd, &src, &src_len, &dst, &dst_len);
    iconv_close(cd);
    wch[(max_wch * sizeof(wchar_t) - dst_len) / sizeof(wchar_t)] = L'\0';
}

/* Create one OVERLAY_RGN and attach it to the given VENC channel. */
static int osd_rgn_create(RGN_HANDLE h, int venc_chn, int w, int height)
{
    RGN_ATTR_S attr = {0};
    {
        attr.enType = OVERLAY_RGN;
        attr.unAttr.stOverlay.enPixelFmt = RK_FMT_ARGB8888;
        attr.unAttr.stOverlay.u32CanvasNum = 2;
        attr.unAttr.stOverlay.stSize.u32Width = (RK_U32)w;
        attr.unAttr.stOverlay.stSize.u32Height = (RK_U32)height;
    }
    int ret = RK_MPI_RGN_Create(h, &attr);
    if (ret != RK_SUCCESS)
    {
        MS_LOG_ERROR("RGN_Create(%d) = %#x\n", h, ret);
        return -1;
    }

    int m = g_cfg.osd.margin;
    int x, y;
    switch (g_cfg.osd.position)
    {
    case OSD_POS_TOP_LEFT:
        x = UPALIGNTO16(m);
        y = UPALIGNTO16(m);
        break;
    case OSD_POS_TOP_RIGHT:
        x = UPALIGNTO16((int)g_cfg.record.width - w - m);
        y = UPALIGNTO16(m);
        break;
    case OSD_POS_BOTTOM_LEFT:
        x = UPALIGNTO16(m);
        y = UPALIGNTO16((int)g_cfg.record.height - height - m);
        break;
    case OSD_POS_BOTTOM_RIGHT:
    default:
        x = UPALIGNTO16((int)g_cfg.record.width - w - m);
        y = UPALIGNTO16((int)g_cfg.record.height - height - m);
        break;
    }

    MPP_CHN_S chn = {.enModId = RK_ID_VENC, .s32DevId = 0, .s32ChnId = venc_chn};
    RGN_CHN_ATTR_S cattr = {0};
    {
        cattr.bShow = RK_TRUE;
        cattr.enType = OVERLAY_RGN;
        cattr.unChnAttr.stOverlayChn.stPoint.s32X = x;
        cattr.unChnAttr.stOverlayChn.stPoint.s32Y = y;
        cattr.unChnAttr.stOverlayChn.u32BgAlpha = 0;
        cattr.unChnAttr.stOverlayChn.u32FgAlpha = 255;
        cattr.unChnAttr.stOverlayChn.u32Layer = h;
    }
    ret = RK_MPI_RGN_AttachToChn(h, &chn, &cattr);
    if (ret != RK_SUCCESS)
    {
        MS_LOG_ERROR("RGN_AttachToChn(%d->venc%d) = %#x\n", h, venc_chn, ret);
        RK_MPI_RGN_Destroy(h);
        return -1;
    }
    return 0;
}

static void osd_rgn_destroy(RGN_HANDLE h, int venc_chn)
{
    MPP_CHN_S chn = {.enModId = RK_ID_VENC, .s32DevId = 0, .s32ChnId = venc_chn};
    RK_MPI_RGN_DetachFromChn(h, &chn);
    RK_MPI_RGN_Destroy(h);
}

/* Upload bitmap to both handles. */
static void osd_upload(RGN_HANDLE h, unsigned char *buf, int w, int height)
{
    BITMAP_S bmp = {
        .enPixelFormat = RK_FMT_ARGB8888,
        .u32Width = (RK_U32)w,
        .u32Height = (RK_U32)height,
        .pData = buf,
    };
    int ret = RK_MPI_RGN_SetBitMap(h, &bmp);
    if (ret != RK_SUCCESS)
        MS_LOG_ERROR("RGN_SetBitMap(%d) = %#x\n", h, ret);
}

static int s_osd_w;
static int s_osd_h;

void *osd_thread(void *arg)
{
    (void)arg;
    wchar_t wch[MAX_WCH_BYTE];
    int last_sec = -1;

    size_t bufsz = (size_t)(s_osd_w * s_osd_h * 4);
    unsigned char *buf = malloc(bufsz);
    if (!buf)
        return NULL;

    while (atomic_load(&media_producers_run))
    {
        time_t t = time(NULL);
        struct tm *tm = localtime(&t);
        if (tm->tm_sec == last_sec)
        {
            usleep(50 * 1000);
            continue;
        }
        last_sec = tm->tm_sec;

        osd_get_time_wch(wch, MAX_WCH_BYTE);
        memset(buf, 0, bufsz);
        draw_argb8888_text(buf, s_osd_w, s_osd_h, wch);

        osd_upload(OSD_RGN_RECORD, buf, s_osd_w, s_osd_h);
        osd_upload(OSD_RGN_LIVE, buf, s_osd_w, s_osd_h);
    }

    free(buf);
    return NULL;
}

int osd_init(void)
{
    char font[MS_PATH_MAX * 2];
    if (ms_install_path(font, sizeof(font), CFG_OSD_FONT_REL) != 0 ||
        create_font(font, g_cfg.osd.font_size) != 0)
    {
        MS_LOG_ERROR("create_font failed — OSD disabled\n");
        return -1;
    }
    set_font_color(0xFFFFFF); /* white */

    /* Measure width of the fixed-format timestamp string. */
    wchar_t wch[MAX_WCH_BYTE];
    osd_get_time_wch(wch, MAX_WCH_BYTE);
    s_osd_w = UPALIGNTO16(wstr_get_actual_advance_x(wch));
    s_osd_h = UPALIGNTO16(g_cfg.osd.font_size);

    if (osd_rgn_create(OSD_RGN_RECORD, VENC_CHN_RECORD, s_osd_w, s_osd_h) != 0)
        return -1;
    if (osd_rgn_create(OSD_RGN_LIVE, VENC_CHN_LIVE, s_osd_w, s_osd_h) != 0)
    {
        osd_rgn_destroy(OSD_RGN_RECORD, VENC_CHN_RECORD);
        return -1;
    }

    /* Render and upload the first frame before the thread starts. */
    size_t bufsz = (size_t)(s_osd_w * s_osd_h * 4);
    unsigned char *buf = calloc(1, bufsz);
    if (buf)
    {
        osd_get_time_wch(wch, MAX_WCH_BYTE);
        draw_argb8888_text(buf, s_osd_w, s_osd_h, wch);
        osd_upload(OSD_RGN_RECORD, buf, s_osd_w, s_osd_h);
        osd_upload(OSD_RGN_LIVE, buf, s_osd_w, s_osd_h);
        free(buf);
    }

    MS_LOG_INFO("OSD up (%dx%d)\n", s_osd_w, s_osd_h);
    return 0;
}

void osd_deinit(void)
{
    osd_rgn_destroy(OSD_RGN_RECORD, VENC_CHN_RECORD);
    osd_rgn_destroy(OSD_RGN_LIVE, VENC_CHN_LIVE);
    destroy_font();
    MS_LOG_INFO("OSD down\n");
}
