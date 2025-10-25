#include <stdint.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <errno.h>
#include <pthread.h>
#include <ap_hal_fb.h>

#define FB_LOGD(_fmt, ...)      /* nothing */
#define FB_LOGI(_fmt, ...)      printf(_fmt, ## __VA_ARGS__)
#define FB_LOGE(_fmt, ...)      fprintf(stderr, "ERROR: "_fmt, ## __VA_ARGS__)

#ifndef DIV_ROUND_UP
#define DIV_ROUND_UP(a, b)      (((a) + (b) - 1) / (b))
#endif

#ifndef ROUND_UP
#define ROUND_UP(a, b)          (DIV_ROUND_UP(a, b) * (b))
#endif

#ifndef ARRAY_SIZE
#define ARRAY_SIZE(arr)         (sizeof(arr) / sizeof(arr[0]))
#endif

#ifndef PAGE_ALIGN
#define PAGE_SIZE               (4096)
#define PAGE_MASK               (PAGE_SIZE - 1)
#define PAGE_ALIGN(a)           (((a) + PAGE_MASK) & ~(PAGE_MASK))
#endif

#define PLANE_SPLITED(fb)       ((fb)->flag & AP_FB_FL_PLANE_SPLIT)
#define PLANE_ALIGNED(fb)       (PLANE_SPLITED(fb) || \
                                 ((fb)->flag & AP_FB_FL_PLANE_PAGE_ALIGN))

#define HSIZE_ALIGN_DEF         256
#define VSIZE_ALIGN_DEF         1
/* AP tile default configs */
#define AP_HEADER_ALIGN_DEF     32
#define AP_TILE_ALIGN_DEF       32
#define AP_TILE_HEADER_BITS     8

typedef struct ap_fb_plane_calc {
    uint32_t        sub_h;      /* horizontal subsampling factor */
    uint32_t        sub_v;      /* vertical subsampling factor */

    /**
     * if the ref_bytes = M and ref_pixel = N, that means, we
     * use M bytes to store N pixels in memory.
     */
    uint32_t        ref_bytes;
    uint32_t        ref_pixel;
} ap_fb_plane_calc_t;

typedef struct ap_fb_param_calc {
    const char          *name;
    ap_pix_fmt_t        pfmt;
    uint32_t            bpc;
    uint32_t            nplanes;
    ap_fb_plane_calc_t  pcalc[AP_PIX_FMT_MAX_PLANES];
} ap_fb_param_calc_t;

#define CALC(_pfmt, _bpc, _npl, ...)    {                       \
    .name = #_pfmt, .pfmt = AP_PIX_FMT_##_pfmt, .bpc = _bpc,    \
    .nplanes = _npl, .pcalc = { __VA_ARGS__, },                 \
}

static ap_fb_param_calc_t fb_calc[] = {
    /* Generic formats */
    CALC(STATS,               8, 1, {1, 1, 1, 1}),
    CALC(MDAT,                8, 1, {1, 1, 1, 1}),

    /* RAW formats */
    CALC(RAW8,                8, 1, {1, 1, 1, 1}),
    CALC(RAW8_P16L,           8, 1, {1, 1, 2, 1}),
    CALC(RAW8_P16H,           8, 1, {1, 1, 2, 1}),
    CALC(RAW10,              10, 1, {1, 1, 4, 3}),
    CALC(RAW10_PACK,         10, 1, {1, 1, 5, 4}),
    CALC(RAW10_P12L,         10, 1, {1, 1, 3, 2}),
    CALC(RAW10_P12H,         10, 1, {1, 1, 3, 2}),
    CALC(RAW10_P16L,         10, 1, {1, 1, 2, 1}),
    CALC(RAW10_P16H,         10, 1, {1, 1, 2, 1}),
    CALC(RAW12,              12, 1, {1, 1, 8, 5}),
    CALC(RAW12_PACK,         12, 1, {1, 1, 3, 2}),
    CALC(RAW12_P16L,         12, 1, {1, 1, 2, 1}),
    CALC(RAW12_P16H,         12, 1, {1, 1, 2, 1}),
    CALC(RAW14,              14, 1, {1, 1, 16, 9}),
    CALC(RAW14_PACK,         14, 1, {1, 1, 7, 4}),
    CALC(RAW14_P16L,         14, 1, {1, 1, 2, 1}),
    CALC(RAW14_P16H,         14, 1, {1, 1, 2, 1}),
    CALC(RAW16,              16, 1, {1, 1, 2, 1}),
    CALC(RAW20_PACK,         20, 1, {1, 1, 5, 2}),

    /* RGB formats */
    CALC(RGB888,              8, 1, {1, 1, 3, 1}),
    CALC(RGB888_P,            8, 3, {1, 1, 1, 1}, {1, 1, 1, 1}, {1, 1, 1, 1}),
    CALC(BGR888,              8, 1, {1, 1, 3, 1}),
    CALC(BGR888_P,            8, 3, {1, 1, 1, 1}, {1, 1, 1, 1}, {1, 1, 1, 1}),
    CALC(XRGB8888,            8, 1, {1, 1, 4, 1}),
    CALC(XBGR8888,            8, 1, {1, 1, 4, 1}),
    CALC(RGBX8888,            8, 1, {1, 1, 4, 1}),
    CALC(BGRX8888,            8, 1, {1, 1, 4, 1}),
    CALC(ARGB8888,            8, 1, {1, 1, 4, 1}),
    CALC(ABGR8888,            8, 1, {1, 1, 4, 1}),
    CALC(RGBA8888,            8, 1, {1, 1, 4, 1}),
    CALC(BGRA8888,            8, 1, {1, 1, 4, 1}),
    CALC(RGB101010,          10, 1, {1, 1, 15, 4}),
    CALC(BGR101010,          10, 1, {1, 1, 15, 4}),
    CALC(XRGB2101010,        10, 1, {1, 1, 4, 1}),
    CALC(XBGR2101010,        10, 1, {1, 1, 4, 1}),
    CALC(RGBX1010102,        10, 1, {1, 1, 4, 1}),
    CALC(BGRX1010102,        10, 1, {1, 1, 4, 1}),
    CALC(ARGB2101010,        10, 1, {1, 1, 4, 1}),
    CALC(ABGR2101010,        10, 1, {1, 1, 4, 1}),
    CALC(RGBA1010102,        10, 1, {1, 1, 4, 1}),
    CALC(BGRA1010102,        10, 1, {1, 1, 4, 1}),
    CALC(RGB121212_P,        12, 3, {1, 1, 8, 5}, {1, 1, 8, 5}, {1, 1, 8, 5}),
    CALC(RGB121212_P_PACK,   12, 3, {1, 1, 3, 2}, {1, 1, 3, 2}, {1, 1, 3, 2}),
    CALC(RGB161616_P,        16, 3, {1, 1, 2, 1}, {1, 1, 2, 1}, {1, 1, 2, 1}),

    /* YUV420 formats */
    CALC(YUV420_8_P,          8, 3, {1, 1, 1, 1}, {2, 2, 1, 1}, {2, 2, 1, 1}),
    CALC(YUV420_8_SP,         8, 2, {1, 1, 1, 1}, {2, 2, 2, 1}),
    CALC(YUV420_8_PACK,       8, 1, {1, 1, 3, 2}),
    CALC(YUV420_8_APT,        8, 1, {1, 1, 3, 2}),
    CALC(YVU420_8_P,          8, 3, {1, 1, 1, 1}, {2, 2, 1, 1}, {2, 2, 1, 1}),
    CALC(YVU420_8_SP,         8, 2, {1, 1, 1, 1}, {2, 2, 2, 1}),
    CALC(YUV420_10_P,        10, 3, {1, 1, 4, 3}, {2, 2, 4, 3}, {2, 2, 4, 3}),
    CALC(YUV420_10_SP,       10, 2, {1, 1, 4, 3}, {2, 2, 8, 3}),
    CALC(YUV420_10_SP_PACK,  10, 2, {1, 1, 5, 4}, {2, 2, 5, 2}),
    CALC(YUV420_10_SP_P16H,  10, 2, {1, 1, 2, 1}, {2, 2, 4, 1}),
    CALC(YUV420_10_PACK,     10, 1, {1, 1, 15, 8}),
    CALC(YUV420_10_APT,      10, 1, {1, 1, 15, 8}),
    CALC(YVU420_10_P,        10, 3, {1, 1, 4, 3}, {2, 2, 4, 3}, {2, 2, 4, 3}),
    CALC(YVU420_10_SP,       10, 2, {1, 1, 4, 3}, {2, 2, 8, 3}),
    CALC(YUV420_12_SP,       12, 2, {1, 1, 8, 5}, {2, 2, 16, 5}),
    CALC(YUV420_12_SP_PACK,  12, 2, {1, 1, 3, 2}, {2, 2, 3, 1}),
    CALC(YUV420_16_SP,       16, 2, {1, 1, 2, 1}, {2, 2, 4, 1}),

    /* YUV422 formats */
    CALC(YUV422_8_P,          8, 3, {1, 1, 1, 1}, {2, 1, 1, 1}, {2, 1, 1, 1}),
    CALC(YUV422_8_SP,         8, 2, {1, 1, 1, 1}, {2, 1, 2, 1}),
    CALC(YUV422_8,            8, 1, {1, 1, 8, 3}),
    CALC(YUV422_8_PACK,       8, 1, {1, 1, 2, 1}),
    CALC(YUV422_8_APT,        8, 1, {1, 1, 2, 1}),
    CALC(YVU422_8_P,          8, 3, {1, 1, 1, 1}, {2, 1, 1, 1}, {2, 1, 1, 1}),
    CALC(YVU422_8_SP,         8, 2, {1, 1, 1, 1}, {2, 1, 2, 1}),
    CALC(YVU422_8,            8, 1, {1, 1, 8, 3}),
    CALC(YUV422_10_P,        10, 3, {1, 1, 4, 3}, {2, 1, 4, 3}, {2, 1, 4, 3}),
    CALC(YUV422_10_SP,       10, 2, {1, 1, 4, 3}, {2, 1, 8, 3}),
    CALC(YUV422_10_SP_PACK,  10, 2, {1, 1, 5, 4}, {2, 1, 5, 2}),
    CALC(YUV422_10_SP_P16H,  10, 2, {1, 1, 2, 1}, {2, 1, 4, 1}),
    CALC(YUV422_10,          10, 1, {1, 1, 8, 3}),
    CALC(YUV422_10_PACK,     10, 1, {1, 1, 5, 2}),
    CALC(YUV422_10_APT,      10, 1, {1, 1, 5, 2}),
    CALC(YVU422_10_P,        10, 3, {1, 1, 4, 3}, {2, 1, 4, 3}, {2, 1, 4, 3}),
    CALC(YVU422_10_SP,       10, 2, {1, 1, 4, 3}, {2, 1, 8, 3}),
    CALC(YVU422_10,          10, 1, {1, 1, 8, 3}),
    CALC(YUV422_12_SP,       12, 2, {1, 1, 8, 5}, {2, 1, 16, 5}),
    CALC(YUV422_12_SP_PACK,  12, 2, {1, 1, 3, 2}, {2, 1, 3, 1}),
    CALC(YUV422_16_SP,       16, 2, {1, 1, 2, 1}, {2, 1, 4, 1}),

    /* YUV444 formats */
    CALC(YUV444_8_P,          8, 3, {1, 1, 1, 1}, {1, 1, 1, 1}, {1, 1, 1, 1}),
    CALC(YUV444_8_SP,         8, 2, {1, 1, 1, 1}, {1, 1, 2, 1}),
    CALC(YUV444_8,            8, 1, {1, 1, 4, 1}),
    CALC(YUV444_8_PACK,       8, 1, {1, 1, 3, 1}),
    CALC(YVU444_8_P,          8, 3, {1, 1, 1, 1}, {1, 1, 1, 1}, {1, 1, 1, 1}),
    CALC(YVU444_8_SP,         8, 2, {1, 1, 1, 1}, {1, 1, 2, 1}),
    CALC(YVU444_8,            8, 1, {1, 1, 4, 1}),
    CALC(YVU444_8_PACK,       8, 1, {1, 1, 3, 1}),
    CALC(YUV444_10_P,        10, 3, {1, 1, 4, 3}, {1, 1, 4, 3}, {1, 1, 4, 3}),
    CALC(YUV444_10_SP,       10, 2, {1, 1, 4, 3}, {1, 1, 8, 3}),
    CALC(YUV444_10_SP_P16H,  10, 2, {1, 1, 2, 1}, {1, 1, 4, 1}),
    CALC(YUV444_10,          10, 1, {1, 1, 4, 1}),
    CALC(YVU444_10_P,        10, 3, {1, 1, 4, 3}, {1, 1, 4, 3}, {1, 1, 4, 3}),
    CALC(YVU444_10_SP,       10, 2, {1, 1, 4, 3}, {1, 1, 8, 3}),
    CALC(YVU444_10,          10, 1, {1, 1, 4, 1}),
    CALC(YUV444_12_P,        12, 3, {1, 1, 8, 5}, {1, 1, 8, 5}, {1, 1, 8, 5}),
    CALC(YUV444_12_P_PACK,   12, 3, {1, 1, 3, 2}, {1, 1, 3, 2}, {1, 1, 3, 2}),
    CALC(YUV444_16_P,        16, 3, {1, 1, 2, 1}, {1, 1, 2, 1}, {1, 1, 2, 1}),

    /* Y_ONLY(Gray) formats */
    CALC(Y_8,                 8, 1, {1, 1, 1, 1}),
    CALC(Y_10,               10, 1, {1, 1, 4, 3}),
    CALC(Y_10_PACK,          10, 1, {1, 1, 5, 4}),
    CALC(Y_10_P16H,          10, 1, {1, 1, 2, 1}),
    CALC(Y_16,               16, 1, {1, 1, 2, 1}),
};

uint32_t ap_hal_pixfmt_bpc(ap_pix_fmt_t id)
{
    for (int i = 0; i < ARRAY_SIZE(fb_calc); i++) {
        if (id == fb_calc[i].pfmt)
            return (uint32_t)fb_calc[i].bpc;
    }

    return 0;
}

const char *ap_hal_pixfmt_name(ap_pix_fmt_t id)
{
    if (!AP_PIX_FMT_IS_VALID(id))
        return NULL;

    for (int i = 0; i < ARRAY_SIZE(fb_calc); i++) {
        if (id == fb_calc[i].pfmt)
            return fb_calc[i].name;
    }

    return NULL;
}

ap_pix_fmt_t ap_hal_pixfmt_id(const char *name)
{
    for (int i = 0; i < ARRAY_SIZE(fb_calc); i++) {
        if (!strcmp(name, fb_calc[i].name))
            return fb_calc[i].pfmt;
    }

    return AP_PIX_FMT_INVALID;
}

static char *fb_set_name(char *name)
{
    static pthread_mutex_t id_lock = PTHREAD_MUTEX_INITIALIZER;
    static int id = 0;

    pthread_mutex_lock(&id_lock);

    sprintf(name, "fb-%d-%d", getpid(), id);
    id++;

    pthread_mutex_unlock(&id_lock);

    return name;
}

static ap_ssize_t fb_fill_normal_info(ap_fb_t *fb,
                                      ap_fb_normal_attr_t *attr,
                                      ap_fb_param_calc_t *calc)
{
    ap_frame_info_t *fi = &fb->info;
    uint32_t width, height, hbytes;
    uint32_t halign = attr->hsize_align ?: HSIZE_ALIGN_DEF;
    uint32_t valign = attr->vsize_align ?: VSIZE_ALIGN_DEF;
    int i, plane_size, total_size = 0;

    fb->nplanes = calc->nplanes;
    for (i = 0; i < fb->nplanes; i++) {
        ap_fb_plane_calc_t *pcalc = &calc->pcalc[i];

        width = DIV_ROUND_UP(fi->width, pcalc->sub_h);
        height = DIV_ROUND_UP(fi->height, pcalc->sub_v);
        hbytes = DIV_ROUND_UP(width * pcalc->ref_bytes, pcalc->ref_pixel);

        fb->planes[i].width = width;
        fb->planes[i].height = height;
        fb->planes[i].hstride = ROUND_UP(hbytes, halign);
        fb->planes[i].vstride = ROUND_UP(height, valign);
        fb->planes[i].header = 0;
        fb->planes[i].size = fb->planes[i].hstride * fb->planes[i].vstride;
        fb->planes[i].offset = PLANE_SPLITED(fb) ? 0 : total_size;

        plane_size = fb->planes[i].header + fb->planes[i].size;
        total_size += PLANE_ALIGNED(fb) ? PAGE_ALIGN(plane_size) : plane_size;
    }

    return PAGE_ALIGN(total_size);
}

static inline int __ap_tile_fmt_valid(ap_pix_fmt_t pfmt)
{
    static const ap_pix_fmt_t valid_ap_tile_fmt[] = {
        AP_PIX_FMT_RAW8,
        AP_PIX_FMT_RAW10_PACK,
        AP_PIX_FMT_RAW12_PACK,
        AP_PIX_FMT_RAW14_PACK,
        AP_PIX_FMT_RAW16,
        AP_PIX_FMT_RAW20_PACK,
        AP_PIX_FMT_YUV420_8_APT,
        AP_PIX_FMT_YUV420_8_SP,
        AP_PIX_FMT_YUV420_10_APT,
        AP_PIX_FMT_YUV420_10_SP_PACK,
        AP_PIX_FMT_YUV422_8_APT,
        AP_PIX_FMT_YUV422_8_SP,
        AP_PIX_FMT_YUV422_10_APT,
        AP_PIX_FMT_YUV422_10_SP_PACK,
    };

    for (int i = 0 ; i < ARRAY_SIZE(valid_ap_tile_fmt); i++) {
        if (pfmt == valid_ap_tile_fmt[i])
            return 1;
    }

    return 0;
}

static ap_ssize_t fb_fill_ap_tile_info(ap_fb_t *fb,
                                       ap_fb_tile_attr_t *attr,
                                       ap_fb_param_calc_t *calc)
{
    ap_frame_info_t *fi = &fb->info;
    ap_pixel_format_t *format = &fi->format;
    uint32_t width, height, cpp_u10; /* average channels per pixel, in unit 10 */
    uint32_t tile_h, tile_v;
    uint32_t n_tile_h, n_tile_v, n_tile;
    uint32_t tile_size, header_stride;
    uint32_t hbpt = (attr->header_align < 0) ? 0 : AP_TILE_HEADER_BITS;
    uint32_t halign = attr->header_align ?: AP_HEADER_ALIGN_DEF;
    uint32_t talign = attr->tile_align ?: AP_TILE_ALIGN_DEF;
    int i, plane_size, total_size = 0;

    if (!__ap_tile_fmt_valid(format->pix_fmt)) {
        FB_LOGE("fmt [%s]: invalid for AP tile format!\n", calc->name);
        return -1;
    }

    if (!format->tile.target || (format->tile.target > calc->bpc)) {
        FB_LOGI("fmt [%s]: adjust fbc target %d -> %d\n", calc->name,
                format->tile.target, calc->bpc);
        format->tile.target = calc->bpc;
    }

    fb->nplanes = calc->nplanes;
    for (i = 0; i < fb->nplanes; i++) {
        ap_fb_plane_calc_t *pcalc = &calc->pcalc[i];

        width = DIV_ROUND_UP(fi->width, pcalc->sub_h);
        height = DIV_ROUND_UP(fi->height, pcalc->sub_v);

        tile_h = format->tile.tile_h ? format->tile.tile_h / pcalc->sub_h : width;
        tile_v = format->tile.tile_v ? format->tile.tile_v / pcalc->sub_v : height;

        n_tile_h = DIV_ROUND_UP(width, tile_h);
        n_tile_v = DIV_ROUND_UP(height, tile_v);
        n_tile = n_tile_h * n_tile_v;

        /* CAUTION: only valid for packed format */
        cpp_u10 = DIV_ROUND_UP(pcalc->ref_bytes * 8 * 10, pcalc->ref_pixel * calc->bpc);

        header_stride = DIV_ROUND_UP(n_tile_h * hbpt, 8);
        header_stride = ROUND_UP(header_stride, halign);

        if (((format->pix_fmt == AP_PIX_FMT_YUV420_8_APT) || (format->pix_fmt == AP_PIX_FMT_YUV420_10_APT)) &&
            (tile_h == 256) && (tile_v == 1)) {
            tile_size = tile_h * tile_v * cpp_u10 * format->tile.target * 2 / 3 / 8 / 10;
            tile_size = ROUND_UP(tile_size, talign) * 2;
        } else {
            tile_size = tile_h * tile_v * cpp_u10 * format->tile.target / 8 / 10;
            tile_size = ROUND_UP(tile_size, talign);
        }

        fb->planes[i].width = width;
        fb->planes[i].height = height;
        fb->planes[i].tile_size = tile_size;
        fb->planes[i].n_tile_h = n_tile_h;
        fb->planes[i].n_tile_v = n_tile_v;
        fb->planes[i].header = header_stride * n_tile_v;
        fb->planes[i].size = tile_size * n_tile;
        fb->planes[i].offset = PLANE_SPLITED(fb) ? 0 : total_size;

        plane_size = fb->planes[i].header + fb->planes[i].size;
        total_size += PLANE_ALIGNED(fb) ? PAGE_ALIGN(plane_size) : plane_size;
    }

    return PAGE_ALIGN(total_size);
}

static ap_ssize_t fb_fill_stream_info(ap_fb_t *fb,
                                      ap_fb_strm_attr_t *attr,
                                      ap_fb_param_calc_t *calc)
{
    ap_fb_t fbt = *fb;
    ap_frame_info_t *fi = &fb->info;
    ap_fb_normal_attr_t norm_attr = { };
    int ratio = attr->compress_ratio ? attr->compress_ratio : 1;
    int total_size;

    norm_attr.hsize_align = 1;
    norm_attr.vsize_align = 1;
    total_size = fb_fill_normal_info(&fbt, &norm_attr, calc);
    total_size = DIV_ROUND_UP(total_size, ratio);

    fb->nplanes = 1;
    fb->planes[0].width = fi->width;
    fb->planes[0].height = fi->height;
    fb->planes[0].hstride = fi->width;
    fb->planes[0].vstride = fi->height;
    fb->planes[0].header = 0;
    fb->planes[0].size = total_size;
    fb->planes[0].offset = 0;

    return PAGE_ALIGN(total_size);
}

ap_ssize_t ap_hal_fb_fill(ap_fb_t *fb, ap_frame_info_t *fi, ap_fb_attr_t *attr)
{
    ap_fb_attr_t _attr = { };
    ap_fb_param_calc_t *calc = NULL;
    ap_pixel_format_t *format = &fi->format;
    int i;

    if (!attr)
        attr = &_attr;

    if (attr->name)
        strcpy(fb->name, attr->name);
    else
        fb_set_name(fb->name);

    fb->flag = attr->flag;
    memcpy(&fb->info, fi, sizeof(*fi));

    for (i = 0; i < ARRAY_SIZE(fb_calc); i++) {
        if (format->pix_fmt == fb_calc[i].pfmt) {
            calc = &fb_calc[i];
            break;
        }
    }

    if (!calc) {
        FB_LOGE("format %d: not supported now!\n", format->pix_fmt);
        return -AP_EINVAL;
    }

    if (AP_STREAM_VALID(format->strm_type)) {
        return fb_fill_stream_info(fb, &attr->strm, calc);
    } else {
        switch (format->tile.ver) {
        case AP_TILE_VER_NONE:
            return fb_fill_normal_info(fb, &attr->norm, calc);
        case AP_TILE_VER_AP:
            return fb_fill_ap_tile_info(fb, &attr->tile, calc);
        default:
            FB_LOGE("tile version %d: not supported now!\n", format->tile.ver);
            return -AP_EINVAL;
        }
    }

    return 0;
}

static void fb_mem_free(ap_fb_t *fb)
{
    if (!fb)
        return;

    if (PLANE_SPLITED(fb)) {
        for (int i = 0; i < fb->nplanes; i++) {
            if (fb->planes[i].mem_handle) {
                ap_hal_mem_free(fb->planes[i].mem_handle);
                fb->planes[i].mem_handle = NULL;
            }
        }
    } else {
        if (fb->mem_handle) {
            ap_hal_mem_free(fb->mem_handle);
            fb->mem_handle = NULL;
        }
    }
}

static ap_res_t fb_mem_alloc(ap_fb_t *fb, ap_mem_heap_t heap_id, int total_size)
{
    ap_mem_alloc_attr_t mem_attr = {
        .name = fb->name,
        .heap_id = heap_id,
        .size = total_size,
    };

    if (!PLANE_SPLITED(fb)) {
        fb->mem_handle = ap_hal_mem_alloc(&mem_attr);
        if (!fb->mem_handle) {
            FB_LOGE("fb alloc buffer failed\n");
            return -AP_ENOMEM;
        }
    } else {
        char name[64];

        mem_attr.name = name;
        for (int i = 0; i < fb->nplanes; i++) {
            sprintf(name, "%s-%d", fb->name, i);
            mem_attr.size = fb->planes[i].header + fb->planes[i].size;
            fb->planes[i].mem_handle = ap_hal_mem_alloc(&mem_attr);
            if (!fb->planes[i].mem_handle) {
                FB_LOGE("fb alloc buffer of plane %d failed\n", i);
                fb_mem_free(fb);
                return -AP_ENOMEM;
            }
        }
    }

    return AP_SUCCESS;
}

ap_fb_handle_t ap_hal_fb_palloc(ap_frame_info_t *fi, uint32_t nfi,
                                ap_fb_attr_t *attr)
{
    ap_fb_t fb_temp = { }, *fbt = &fb_temp;
    ap_fb_t *fb = NULL;
    int i, sz, size = 0;

    if (!fi || !nfi) {
        FB_LOGE("no frame info input or invalid planes: %d\n", nfi);
        return NULL;
    }

    fb = ap_zalloc(sizeof(ap_fb_t));
    if (!fb) {
        FB_LOGE("alloc frame buffer failed!\n");
        return NULL;
    }

    for (i = 0; i < nfi; i++) {
        memset(fbt, 0, sizeof(*fbt));
        sz = ap_hal_fb_fill(fbt, &fi[i], attr);
        if (sz < 0) {
            FB_LOGE("fill info of fi[%d] failed!\n", i);
            goto _err_free_fb;
        }

        size += sz;
        if (!fb->nplanes) {
            memcpy(fb, fbt, sizeof(*fb));
        } else {
            ap_frame_plane_t *fp = &fb->planes[fb->nplanes - 1];
            uint32_t j;

            fb->nplanes += fbt->nplanes;
            if (fb->nplanes > AP_PIX_FMT_MAX_PLANES) {
                FB_LOGE("planes %d > %d, fi[%d] = %d\n",
                        fb->nplanes, AP_PIX_FMT_MAX_PLANES, i, fbt->nplanes);
                goto _err_free_fb;
            }

            /* merge the planes & update the offset */
            for (j = 0; j < fbt->nplanes; j++) {
                memcpy(&fp[j + 1], &fbt->planes[j], sizeof(*fp));
                if (!PLANE_ALIGNED(fbt))
                    fp[j + 1].offset = fp[j].offset + fp[j].header + fp[j].size;
            }
        }
    }

    size *= (attr && attr->buf_num) ? attr->buf_num : 1;
    if (fb_mem_alloc(fb, attr ? attr->heap_id : AP_MEM_HEAP_MEDIA, size))
        goto _err_free_fb;

    return fb;

_err_free_fb:
    free(fb);
    return NULL;
}

ap_fb_handle_t ap_hal_fb_alloc(ap_frame_info_t *fi, ap_fb_attr_t *attr)
{
    return ap_hal_fb_palloc(fi, 1, attr);
}

ap_res_t ap_hal_fb_free(ap_fb_handle_t fb)
{
    if (!fb)
        return 0;

    fb_mem_free(fb);
    free(fb);

    return 0;
}

ap_size_t ap_hal_fb_get_plane_size(ap_fb_handle_t fb, uint32_t idx)
{
    if (idx >= fb->nplanes)
        return 0;

    return fb->planes[idx].header + fb->planes[idx].size;
}

ap_size_t ap_hal_fb_get_size(ap_fb_handle_t fb)
{
    ap_size_t size = 0;

    for (uint32_t i = 0; i < fb->nplanes; i++)
        size += ap_hal_fb_get_plane_size(fb, i);

    return size;
}

ap_size_t ap_hal_fb_get_plane_mem_size(ap_fb_handle_t fb, uint32_t idx)
{
    ap_size_t size = ap_hal_fb_get_plane_size(fb, idx);

    return PLANE_ALIGNED(fb) ? PAGE_ALIGN(size) : size;
}

ap_size_t ap_hal_fb_get_mem_size(ap_fb_handle_t fb)
{
    ap_size_t size = 0;

    for (uint32_t i = 0; i < fb->nplanes; i++)
        size += ap_hal_fb_get_plane_mem_size(fb, i);

    return PAGE_ALIGN(size);
}
