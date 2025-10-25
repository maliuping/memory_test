#ifndef __AP_HAL_PIXFMT_H__
#define __AP_HAL_PIXFMT_H__

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include <stdbool.h>

#define AP_PIX_FMT_MAX_PLANES       4

#define AP_PIX_FMT_START            0
#define AP_PIX_FMT_GEN_START        0
#define AP_PIX_FMT_RAW_START        100
#define AP_PIX_FMT_RGB_START        200
#define AP_PIX_FMT_YUV420_START     300
#define AP_PIX_FMT_YUV422_START     400
#define AP_PIX_FMT_YUV444_START     500
#define AP_PIX_FMT_Y_ONLY_START     600

typedef enum ap_pix_fmt {
    /* generic pixel formats */
    AP_PIX_FMT_INVALID = AP_PIX_FMT_GEN_START,
    AP_PIX_FMT_STATS,       /* Stats like 3AST, EBD, Sideband, etc. */
    AP_PIX_FMT_MDAT,        /* meta data */
    AP_PIX_FMT_SINGLE_8,
    AP_PIX_FMT_SINGLE_10,
    AP_PIX_FMT_SINGLE_12,
    AP_PIX_FMT_SINGLE_14,
    AP_PIX_FMT_SINGLE_16,
    AP_PIX_FMT_DUAL_8,
    AP_PIX_FMT_DUAL_10,
    AP_PIX_FMT_DUAL_12,
    AP_PIX_FMT_DUAL_14,
    AP_PIX_FMT_DUAL_16,
    AP_PIX_FMT_TRIPLE_8,
    AP_PIX_FMT_TRIPLE_10,
    AP_PIX_FMT_TRIPLE_12,
    AP_PIX_FMT_TRIPLE_14,
    AP_PIX_FMT_TRIPLE_16,
    AP_PIX_FMT_QUAD_8,
    AP_PIX_FMT_QUAD_10,
    AP_PIX_FMT_QUAD_12,
    AP_PIX_FMT_QUAD_14,
    AP_PIX_FMT_QUAD_16,
    AP_PIX_FMT_GEN_END,

    /* RAW */
    AP_PIX_FMT_RAW8 =               /*        1 Plane, [31:24][23:16][15: 8][ 7: 0] */
        AP_PIX_FMT_RAW_START,       /*              0:    P3     P2     P1     P0   */
    AP_PIX_FMT_RAW8_P16L,           /*        1 Plane, [31:24][23:16][15: 8][ 7: 0] */
                                    /*              0:    x      P1     x      P0   */
    AP_PIX_FMT_RAW8_P16H,           /*        1 Plane, [31:24][23:16][15: 8][ 7: 0] */
                                    /*              0:    P1     x      P0     x    */
    AP_PIX_FMT_RAW10,               /*        1 Plane, [31:30][29:20][19:10][ 9: 0] */
                                    /*              0:     x     P2     P1     P0   */
    AP_PIX_FMT_RAW10_PACK,          /*        1 Plane, [39:30][29:20][19:10][ 9: 0] */
                                    /*              0:    P3     P2     P1     P0   */
    AP_PIX_FMT_RAW10_P12L,          /*        1 Plane, [23:22][21:12][11:10][ 9: 0] */
                                    /*              0:    x      P1     x      P0   */
    AP_PIX_FMT_RAW10_P12H,          /*        1 Plane, [23:14][13:12][11:12][ 1: 0] */
                                    /*              0:    P1     x      P0     x    */
    AP_PIX_FMT_RAW10_P16L,          /*        1 Plane, [31:26][25:16][15:10][ 9: 0] */
                                    /*              0:    x      P1     x      P0   */
    AP_PIX_FMT_RAW10_P16H,          /*        1 Plane, [31:22][21:16][15: 6][ 5: 0] */
                                    /*              0:    P1     x      P0     x    */
    AP_PIX_FMT_RAW12,               /*        1 Plane, [127:120][119:108]...[23:12][11: 0] */
                                    /*              0:     x        P9   ...   P1     P0   */
    AP_PIX_FMT_RAW12_PACK,          /*        1 Plane, [47:36][35:24][23:12][11: 0] */
                                    /*              0:    P3     P2     P1     P0   */
    AP_PIX_FMT_RAW12_P16L,          /*        1 Plane, [31:28][27:16][15:12][11: 0] */
                                    /*              0:    x      P1     x      P0   */
    AP_PIX_FMT_RAW12_P16H,          /*        1 Plane, [31:20][19:16][15: 4][ 3: 0] */
                                    /*              0:    P1     x      P0     x    */
    AP_PIX_FMT_RAW14,               /*        1 Plane, [127:126][125:112]...[27:14][13: 0] */
                                    /*              0:     x        P8   ...   P1     P0   */
    AP_PIX_FMT_RAW14_PACK,          /*        1 Plane, [53:42][41:28][27:14][13: 0] */
                                    /*              0:    P3     P2     P1     P0   */
    AP_PIX_FMT_RAW14_P16L,          /*        1 Plane, [31:30][29:16][15:14][13: 0] */
                                    /*              0:    x      P1     x      P0   */
    AP_PIX_FMT_RAW14_P16H,          /*        1 Plane, [31:18][17:16][15: 2][ 1: 0] */
                                    /*              0:    P1     x      P0     x    */
    AP_PIX_FMT_RAW16,               /*        1 Plane, [63:48][47:32][31:16][15: 0] */
                                    /*              0:    P3     P2     P1     P0   */
    AP_PIX_FMT_RAW20_PACK,          /*        1 Plane, [79:60][59:40][39:20][19: 0] */
                                    /*              0:    P3     P2     P1     P0   */
    AP_PIX_FMT_RAW_END,

    /* RGB */
    AP_PIX_FMT_RGB565 =             /* RGB16, 1 Plane, [15:11][10: 5][ 4: 0] */
        AP_PIX_FMT_RGB_START,       /*              0:    R0     G0     B0   */
    AP_PIX_FMT_BGR565,              /* BGR16, 1 Plane, [15:11][10: 5][ 4: 0] */
                                    /*              0:    B0     G0     R0   */
    AP_PIX_FMT_RGB888,              /* RGB24, 1 Plane, [31:24][23:16][15: 8][ 7: 0] */
                                    /*              0:    B0     R0     G0     B0   */
    AP_PIX_FMT_RGB888_P,            /*        3 Plane, [31:24][23:16][15: 8][ 7: 0] */
                                    /*              0:    R3     R2     R1     R0   */
                                    /*              1:    G3     G2     G1     G0   */
                                    /*              2:    B3     B2     B1     B0   */
    AP_PIX_FMT_BGR888,              /* BGR24, 1 Plane, [31:24][23:16][15: 8][ 7: 0] */
                                    /*              0:    R0     B0     G0     R0   */
    AP_PIX_FMT_BGR888_P,            /*        3 Plane, [31:24][23:16][15: 8][ 7: 0] */
                                    /*              0:    B3     B2     B1     B0   */
                                    /*              1:    G3     G2     G1     G0   */
                                    /*              2:    R3     R2     R1     R0   */
    AP_PIX_FMT_XRGB8888,            /* RGB32, 1 Plane, [31:24][23:16][15: 8][ 7: 0] */
                                    /*              0:    x      R0     G0     B0   */
    AP_PIX_FMT_XBGR8888,            /* BGR32, 1 Plane, [31:24][23:16][15: 8][ 7: 0] */
                                    /*              0:    x      B0     G0     R0   */
    AP_PIX_FMT_RGBX8888,            /*        1 Plane, [31:24][23:16][15: 8][ 7: 0] */
                                    /*              0:    R0     G0     B0     x    */
    AP_PIX_FMT_BGRX8888,            /*        1 Plane, [31:24][23:16][15: 8][ 7: 0] */
                                    /*              0:    B0     G0     R0     x    */
    AP_PIX_FMT_ARGB8888,            /*        1 Plane, [31:24][23:16][15: 8][ 7: 0] */
                                    /*              0:    A0     R0     G0     B0   */
    AP_PIX_FMT_ABGR8888,            /*        1 Plane, [31:24][23:16][15: 8][ 7: 0] */
                                    /*              0:    A0     B0     G0     R0   */
    AP_PIX_FMT_RGBA8888,            /*        1 Plane, [31:24][23:16][15: 8][ 7: 0] */
                                    /*              0:    R0     G0     B0     A0   */
    AP_PIX_FMT_BGRA8888,            /*        1 Plane, [31:24][23:16][15: 8][ 7: 0] */
                                    /*              0:    B0     G0     R0     A0   */
    AP_PIX_FMT_RGB101010,           /*        1 Plane, [39:30][29:20][19:10][ 9: 0] */
                                    /*              0:    B1     R0     G0     B0   */
    AP_PIX_FMT_BGR101010,           /*        1 Plane, [39:30][29:20][19:10][ 9: 0] */
                                    /*              0:    R1     B0     G0     R0   */
    AP_PIX_FMT_XRGB2101010,         /*        1 Plane, [31:30][29:20][19:10][ 9: 0] */
                                    /*              0:    x      R0     G0     B0   */
    AP_PIX_FMT_XBGR2101010,         /*        1 Plane, [31:30][29:20][19:10][ 9: 0] */
                                    /*              0:    x      B0     G0     R0   */
    AP_PIX_FMT_RGBX1010102,         /*        1 Plane, [31:22][21:12][11: 2][ 1: 0] */
                                    /*              0:    R0     G0     B0     x    */
    AP_PIX_FMT_BGRX1010102,         /*        1 Plane, [31:22][21:12][11: 2][ 1: 0] */
                                    /*              0:    B0     G0     R0     x    */
    AP_PIX_FMT_ARGB2101010,         /*        1 Plane, [31:30][29:20][19:10][ 9: 0] */
                                    /*              0:    A0     R0     G0     B0   */
    AP_PIX_FMT_ABGR2101010,         /*        1 Plane, [31:30][29:20][19:10][ 9: 0] */
                                    /*              0:    A0     B0     G0     R0   */
    AP_PIX_FMT_RGBA1010102,         /*        1 Plane, [31:22][21:12][11: 2][ 1: 0] */
                                    /*              0:    R0     G0     B0     A0   */
    AP_PIX_FMT_BGRA1010102,         /*        1 Plane, [31:22][21:12][11: 2][ 1: 0] */
                                    /*              0:    B0     G0     R0     A0   */
    AP_PIX_FMT_RGB121212_P,         /*        3 Plane, [127:120][119:108]...[23:12][11: 0] */
                                    /*              0:     x        R9   ...   R1     R0   */
                                    /*              1:     x        G9   ...   G1     G0   */
                                    /*              2:     x        B9   ...   B1     B0   */
    AP_PIX_FMT_RGB121212_P_PACK,    /*        3 Plane, [47:36][35:24][23:12][11: 0] */
                                    /*              0:    R3     R2     R1     R0   */
                                    /*              1:    G3     G2     G1     G0   */
                                    /*              2:    B3     B2     B1     B0   */
    AP_PIX_FMT_RGB161616_P,         /*        3 Plane, [63:48][47:32][31:16][15: 0] */
                                    /*              0:    R3     R2     R1     R0   */
                                    /*              1:    G3     G2     G1     G0   */
                                    /*              2:    B3     B2     B1     B0   */
    AP_PIX_FMT_RGB_END,

    /* YUV420 */
    AP_PIX_FMT_YUV420_8_P =         /*        3 Plane, [31:24][23:16][15: 8][ 7: 0] */
        AP_PIX_FMT_YUV420_START,    /*              0:    Y3     Y2     Y1     Y0   */
                                    /*              1:    U3     U2     U1     U0   */
                                    /*              2:    V3     V2     V1     V0   */
    AP_PIX_FMT_YUV420_8_SP,         /* NV12,  2 Plane, [31:24][23:16][15: 8][ 7: 0] */
                                    /*              0:    Y3     Y2     Y1     Y0   */
                                    /*              1:    V1     U1     V0     U0   */
    AP_PIX_FMT_YUV420_8_PACK,       /* Fake,  1 Plane, [47:40][39:32][31:24][23:16][15: 8][ 7: 0] */
                                    /*              0:    V0     U0     Y3     Y2     Y1     Y0   */
                                    /*           or 0:    V0     Y3     Y2     U0     Y1     Y0   */
    AP_PIX_FMT_YUV420_8_APT,        /* Only for AP non-planar tiled format */
    AP_PIX_FMT_YVU420_8_P,          /*        3 Plane, [31:24][23:16][15: 8][ 7: 0] */
                                    /*              0:    Y3     Y2     Y1     Y0   */
                                    /*              1:    V3     V2     V1     V0   */
                                    /*              2:    U3     U2     U1     U0   */
    AP_PIX_FMT_YVU420_8_SP,         /* NV21,  2 Plane, [31:24][23:16][15: 8][ 7: 0] */
                                    /*              0:    Y3     Y2     Y1     Y0   */
                                    /*              1:    U1     V1     U0     V0   */
    AP_PIX_FMT_YUV420_10_P,         /*        3 Plane, [31:30][29:20][19:10][ 9: 0] */
                                    /*              0:    x      Y2     Y1     Y0   */
                                    /*              1:    x      U2     U1     U0   */
                                    /*              2:    x      V2     V1     V0   */
    AP_PIX_FMT_YUV420_10_SP,        /* P030,  2 Plane, [41:32][31:30][29:20][19:10][ 9: 0] */
                                    /*              0:    Y3     x      Y2     Y1     Y0   */
                                    /*              1:    V1     x      U1     V0     U0   */
    AP_PIX_FMT_YUV420_10_SP_PACK,   /* NV15,  2 Plane, [39:30][29:20][19:10][ 9: 0] */
                                    /*              0:    Y3     Y2     Y1     Y0   */
                                    /*              1:    V1     U1     V0     U0   */
    AP_PIX_FMT_YUV420_10_SP_P16H,   /* P010,  2 Plane, [31:18][17:16][15: 2][ 1: 0] */
                                    /*              0:    Y1     x      Y0     x    */
                                    /*              1:    V0     x      U0     x    */
    AP_PIX_FMT_YUV420_10_PACK,      /* Fake,  1 Plane, [59:50][49:40][39:30][29:20][19:10][ 9: 0] */
                                    /*              0:    V0     U0     Y3     Y2     Y1     Y0   */
                                    /*           or 0:    V0     Y3     Y2     U0     Y1     Y0   */
    AP_PIX_FMT_YUV420_10_APT,        /* Only for AP non-planar tiled format */
    AP_PIX_FMT_YVU420_10_P,         /*        3 Plane, [31:30][29:20][19:10][ 9: 0] */
                                    /*              0:    x      Y2     Y1     Y0   */
                                    /*              1:    x      V2     V1     V0   */
                                    /*              2:    x      U2     U1     U0   */
    AP_PIX_FMT_YVU420_10_SP,        /*        2 Plane, [41:32][31:30][29:20][19:10][ 9: 0] */
                                    /*              0:    Y3     x      Y2     Y1     Y0   */
                                    /*              1:    U1     x      V1     U0     V0   */
    AP_PIX_FMT_YUV420_12_SP,        /*        2 Plane, [127:120][119:108]...[23:12][11: 0] */
                                    /*              0:     x        Y9   ...   Y1     Y0   */
                                    /*              1:     x        V4   ...   V0     U0   */
    AP_PIX_FMT_YUV420_12_SP_PACK,   /*        2 Plane, [47:36][35:24][23:12][11: 0] */
                                    /*              0:    Y3     Y2     Y1     Y0   */
                                    /*              1:    V1     U1     V0     U0   */
    AP_PIX_FMT_YUV420_16_SP,        /* P016,  2 Plane, [63:48][47:32][31:16][15: 0] */
                                    /*              0:    Y3     Y2     Y1     Y0   */
                                    /*              1:    V1     U1     V0     U0   */
    AP_PIX_FMT_YUV420_END,

    /* YUV422 */
    AP_PIX_FMT_YUV422_8_P =         /*        3 Plane, [31:24][23:16][15: 8][ 7: 0] */
        AP_PIX_FMT_YUV422_START,    /*              0:    Y3     Y2     Y1     Y0   */
                                    /*              1:    U3     U2     U1     U0   */
                                    /*              2:    V3     V2     V1     V0   */
    AP_PIX_FMT_YUV422_8_SP,         /* NV16,  2 Plane, [31:24][23:16][15: 8][ 7: 0] */
                                    /*              0:    Y3     Y2     Y1     Y0   */
                                    /*              1:    V1     U1     V0     U0   */
    AP_PIX_FMT_YUV422_8,            /*        1 Plane, [39:32][31:24][23:16][15: 8][ 7: 0] */
                                    /*              0:    V0     x      Y1     U0     Y0   */
    AP_PIX_FMT_YUV422_8_PACK,       /* YUYV,  1 Plane, [31:24][23:16][15: 8][ 7: 0] */
                                    /*              0:    V0     Y1     U0     Y0   */
    AP_PIX_FMT_YUV422_8_APT,        /* Only for AP non-planar tiled format */
    AP_PIX_FMT_YVU422_8_P,          /*        3 Plane, [31:24][23:16][15: 8][ 7: 0] */
                                    /*              0:    Y3     Y2     Y1     Y0   */
                                    /*              1:    V3     V2     V1     V0   */
                                    /*              2:    U3     U2     U1     U0   */
    AP_PIX_FMT_YVU422_8_SP,         /* NV61,  2 Plane, [31:24][23:16][15: 8][ 7: 0] */
                                    /*              0:    Y3     Y2     Y1     Y0   */
                                    /*              1:    U1     V1     U0     V0   */
    AP_PIX_FMT_YVU422_8,            /*        1 Plane, [39:32][31:24][23:16][15: 8][ 7: 0] */
                                    /*              0:    U0     x      Y1     V0     Y0   */
    AP_PIX_FMT_YUV422_10_P,         /*        3 Plane, [31:30][29:20][19:10][ 9: 0] */
                                    /*              0:    x      Y2     Y1     Y0   */
                                    /*              1:    x      U2     U1     U0   */
                                    /*              2:    x      V2     V1     V0   */
    AP_PIX_FMT_YUV422_10_SP,        /*        2 Plane, [41:32][31:30][29:20][19:10][ 9: 0] */
                                    /*              0:    Y3     x      Y2     Y1     Y0   */
                                    /*              1:    V1     x      U1     V0     U0   */
    AP_PIX_FMT_YUV422_10_SP_PACK,   /*        2 Plane, [39:30][29:20][19:10][ 9: 0] */
                                    /*              0:    Y3     Y2     Y1     Y0   */
                                    /*              1:    V1     U1     V0     U0   */
    AP_PIX_FMT_YUV422_10_SP_P16H,   /* P210,  2 Plane, [31:18][17:16][15: 2][ 1: 0] */
                                    /*              0:    Y1     x      Y0     x    */
                                    /*              1:    V0     x      U0     x    */
    AP_PIX_FMT_YUV422_10,           /*        1 Plane, [41:32][31:30][29:20][19:10][ 9: 0] */
                                    /*              0:    V0     x      Y1     U0     Y0   */
    AP_PIX_FMT_YUV422_10_PACK,      /*        1 Plane, [39:30][29:20][19:10][ 9: 0] */
                                    /*              0:    V0     Y1     U0     Y0   */
    AP_PIX_FMT_YUV422_10_APT,       /* Only for AP non-planar tiled format */
    AP_PIX_FMT_YVU422_10_P,         /*        3 Plane, [31:30][29:20][19:10][ 9: 0] */
                                    /*              0:    x      Y2     Y1     Y0   */
                                    /*              1:    x      V2     V1     V0   */
                                    /*              2:    x      U2     U1     U0   */
    AP_PIX_FMT_YVU422_10_SP,        /*        2 Plane, [41:32][31:30][29:20][19:10][ 9: 0] */
                                    /*              0:    Y3     x      Y2     Y1     Y0   */
                                    /*              1:    U1     x      V1     U0     V0   */
    AP_PIX_FMT_YVU422_10,           /*        1 Plane, [41:32][31:30][29:20][19:10][ 9: 0] */
                                    /*              0:    U0     x      Y1     V0     Y0   */
    AP_PIX_FMT_YUV422_12_SP,        /*        2 Plane, [127:120][119:108]...[23:12][11: 0] */
                                    /*              0:     x        Y9   ...   Y1     Y0   */
                                    /*              1:     x        V4   ...   V0     U0   */
    AP_PIX_FMT_YUV422_12_SP_PACK,   /*        2 Plane, [47:36][35:24][23:12][11: 0] */
                                    /*              0:    Y3     Y2     Y1     Y0   */
                                    /*              1:    V1     U1     V0     U0   */
    AP_PIX_FMT_YUV422_16_SP,        /*        2 Plane, [63:48][47:32][31:16][15: 0] */
                                    /*              0:    Y3     Y2     Y1     Y0   */
                                    /*              1:    V1     U1     V0     U0   */
    AP_PIX_FMT_YUV422_END,

    /* YUV444 */
    AP_PIX_FMT_YUV444_8_P =         /*        3 Plane, [31:24][23:16][15: 8][ 7: 0] */
        AP_PIX_FMT_YUV444_START,    /*              0:    Y3     Y2     Y1     Y0   */
                                    /*              1:    U3     U2     U1     U0   */
                                    /*              2:    V3     V2     V1     V0   */
    AP_PIX_FMT_YUV444_8_SP,         /*        2 Plane, [31:24][23:16][15: 8][ 7: 0] */
                                    /*              0:    Y3     Y2     Y1     Y0   */
                                    /*              1:    V1     U1     V0     U0   */
    AP_PIX_FMT_YUV444_8,            /* YUV32, 1 Plane, [31:24][23:16][15: 8][ 7: 0] */
                                    /*              0:    x      V0     U0     Y0   */
    AP_PIX_FMT_YUV444_8_PACK,       /* YUV24, 1 Plane, [31:24][23:16][15: 8][ 7: 0] */
                                    /*              0:    Y1     V0     U0     Y0   */
    AP_PIX_FMT_YVU444_8_P,          /*        3 Plane, [31:24][23:16][15: 8][ 7: 0] */
                                    /*              0:    Y3     Y2     Y1     Y0   */
                                    /*              1:    V3     V2     V1     V0   */
                                    /*              2:    U3     U2     U1     U0   */
    AP_PIX_FMT_YVU444_8_SP,         /*        2 Plane, [31:24][23:16][15: 8][ 7: 0] */
                                    /*              0:    Y3     Y2     Y1     Y0   */
                                    /*              1:    U1     V1     U0     V0   */
    AP_PIX_FMT_YVU444_8,            /* YVU32, 1 Plane, [31:24][23:16][15: 8][ 7: 0] */
                                    /*              0:    x      U0     V0     Y0   */
    AP_PIX_FMT_YVU444_8_PACK,       /* YVU24, 1 Plane, [31:24][23:16][15: 8][ 7: 0] */
                                    /*              0:    Y1     U0     V0     Y0   */
    AP_PIX_FMT_YUV444_10_P,         /*        3 Plane, [31:30][29:20][19:10][ 9: 0] */
                                    /*              0:    x      Y2     Y1     Y0   */
                                    /*              1:    x      U2     U1     U0   */
                                    /*              2:    x      V2     V1     V0   */
    AP_PIX_FMT_YUV444_10_SP,        /*        2 Plane, [41:32][31:30][29:20][19:10][ 9: 0] */
                                    /*              0:    Y3     x      Y2     Y1     Y0   */
                                    /*              1:    V1     x      U1     V0     U0   */
    AP_PIX_FMT_YUV444_10_SP_P16H,   /* Q410,  2 Plane, [31:18][17:16][15: 2][ 1: 0] */
                                    /*              0:    Y1     x      Y0     x    */
                                    /*              1:    V0     x      U0     x    */
    AP_PIX_FMT_YUV444_10,           /*        1 Plane, [31:30][29:20][19:10][ 9: 0] */
                                    /*              0:    x      V0     U0     Y0   */
    AP_PIX_FMT_YVU444_10_P,         /*        3 Plane, [31:30][29:20][19:10][ 9: 0] */
                                    /*              0:    x      Y2     Y1     Y0   */
                                    /*              1:    x      V2     V1     V0   */
                                    /*              2:    x      U2     U1     U0   */
    AP_PIX_FMT_YVU444_10_SP,        /*        2 Plane, [41:32][31:30][29:20][19:10][ 9: 0] */
                                    /*              0:    Y3     x      Y2     Y1     Y0   */
                                    /*              1:    U1     x      V1     U0     V0   */
    AP_PIX_FMT_YVU444_10,           /*        1 Plane, [31:30][29:20][19:10][ 9: 0] */
                                    /*              0:    x      U0     V0     Y0   */
    AP_PIX_FMT_YUV444_12_P,         /*        3 Plane, [127:120][119:108]...[23:12][11: 0] */
                                    /*              0:     x        Y9   ...   Y1     Y0   */
                                    /*              1:     x        U9   ...   U1     U0   */
                                    /*              2:     x        V9   ...   V1     V0   */
    AP_PIX_FMT_YUV444_12_P_PACK,    /*        3 Plane, [47:36][35:24][23:12][11: 0] */
                                    /*              0:    Y3     Y2     Y1     Y0   */
                                    /*              1:    U3     U2     U1     U0   */
                                    /*              2:    V3     V2     V1     V0   */
    AP_PIX_FMT_YUV444_16_P,         /*        3 Plane, [63:48][47:32][31:16][15: 0] */
                                    /*              0:    Y3     Y2     Y1     Y0   */
                                    /*              1:    U3     U2     U1     U0   */
                                    /*              2:    V3     V2     V1     V0   */
    AP_PIX_FMT_YUV444_END,

    /* Y_ONLY, Gray */
    AP_PIX_FMT_Y_8 = AP_PIX_FMT_Y_ONLY_START,
    AP_PIX_FMT_Y_10,
    AP_PIX_FMT_Y_10_PACK,
    AP_PIX_FMT_Y_10_P16H,
    AP_PIX_FMT_Y_16,
    AP_PIX_FMT_Y_ONLY_END,

    AP_PIX_FMT_END,
} ap_pix_fmt_t;

#define AP_PIX_FMT_IS_GENERIC(x)        \
    (((x) > AP_PIX_FMT_GEN_START) && ((x) < AP_PIX_FMT_GEN_END))

#define AP_PIX_FMT_IS_RAW(x)            \
    (((x) >= AP_PIX_FMT_RAW_START) && ((x) < AP_PIX_FMT_RAW_END))

#define AP_PIX_FMT_IS_RGB(x)            \
    (((x) >= AP_PIX_FMT_RGB_START) && ((x) < AP_PIX_FMT_RGB_END))

#define AP_PIX_FMT_IS_YUV420(x)         \
    (((x) >= AP_PIX_FMT_YUV420_START) && ((x) < AP_PIX_FMT_YUV420_END))

#define AP_PIX_FMT_IS_YUV422(x)         \
    (((x) >= AP_PIX_FMT_YUV422_START) && ((x) < AP_PIX_FMT_YUV422_END))

#define AP_PIX_FMT_IS_YUV444(x)         \
    (((x) >= AP_PIX_FMT_YUV444_START) && ((x) < AP_PIX_FMT_YUV444_END))

#define AP_PIX_FMT_IS_Y_ONLY(x)         \
    (((x) >= AP_PIX_FMT_Y_ONLY_START) && ((x) < AP_PIX_FMT_Y_ONLY_END))

#define AP_PIX_FMT_IS_YUV(x)            \
    (AP_PIX_FMT_IS_YUV420(x) || AP_PIX_FMT_IS_YUV422(x) || \
     AP_PIX_FMT_IS_YUV444(x) || AP_PIX_FMT_IS_Y_ONLY(x))

#define AP_PIX_FMT_IS_VALID(x)          \
    (AP_PIX_FMT_IS_GENERIC(x) || AP_PIX_FMT_IS_RAW(x) || \
     AP_PIX_FMT_IS_RGB(x) || AP_PIX_FMT_IS_YUV(x))

typedef enum ap_raw_pt {
    AP_RAW_RGGB = 0,
    AP_RAW_GRBG,
    AP_RAW_BGGR,
    AP_RAW_GBRG,
    AP_RAW_WHITE,
} ap_raw_pt_t;

typedef enum ap_tile_version {
    AP_TILE_VER_NONE = 0,   /* not in tile mode */
    AP_TILE_VER_AP,         /* AP tile mode */
    /* TODO: Add ARM/VERI/APG version here if needed */
} ap_tile_ver_t;

/**
 * struct ap_tile_info - frame tile info
 * @ver:        tile mode version
 * @target:     target bpc after compressed, set to 0 or value bigger than bpc
 *              while FBC is no need or compress ratio is flexible
 * @tile_h:     hsize of the title in pixels, set to 0 while tile_h = hsize
 * @tile_v:     vsize of the title in pixels, set to 0 while tile_v = vsize
 *
 * This structure is describing the pixel format of a frame.
 */
typedef struct ap_tile_info {
    ap_tile_ver_t   ver;
    uint32_t        target;
    uint32_t        tile_h;
    uint32_t        tile_v;
} ap_tile_info_t;

typedef enum ap_stream_type {
    AP_STREAM_NONE = 0,
    AP_STREAM_JPEG,
    AP_STREAM_H264,
    AP_STREAM_H265,

    AP_STREAM_END,
} ap_strm_type_t;

#define AP_STREAM_VALID(x)  (((x) > AP_STREAM_NONE) && ((x) < AP_STREAM_END))

/**
 * struct ap_pixel_format - frame pixel format
 * @pix_fmt:    basic pixel format
 * @raw_pt:     [optional] raw pattern type, only for raw format
 * @tile:       [optional] tile info, only for tile mode
 * @strm_type:  [optional] stream type, only for stream mode
 *
 * This structure is describing the pixel format of a frame.
 */
typedef struct ap_pixel_format {
    ap_pix_fmt_t    pix_fmt;
    ap_raw_pt_t     raw_pt;
    ap_tile_info_t  tile;
    ap_strm_type_t  strm_type;
} ap_pixel_format_t;

/**
 * ap_hal_pixfmt_bpc - get the bpc by pixel format id
 * @id:     [in]    pixel formt id
 *
 * This function helps to get the bpc (bit-depth per channel)
 * of the pixel format by id.
 *
 * Returns:
 * Success: a positive bpc value
 * Failure: 0
 */
uint32_t ap_hal_pixfmt_bpc(ap_pix_fmt_t id);

/**
 * ap_hal_pixfmt_name - get the pixel format name by id
 * @id:     [in]    pixel formt id
 *
 * This function helps to get the pixel format name by id.
 *
 * Returns:
 * Success: string with pixel format name
 * Failure: NULL
 */
const char *ap_hal_pixfmt_name(ap_pix_fmt_t id);

/**
 * ap_hal_pixfmt_id - get the pixel format id by name
 * @name:   [in]    pixel formt name
 *
 * This function helps to get the pixel format id by name.
 *
 * Returns:
 * Success: a valid pixel format id
 * Failure: AP_PIX_FMT_INVALID
 */
ap_pix_fmt_t ap_hal_pixfmt_id(const char *name);

#ifdef __cplusplus
}
#endif

#endif /* __AP_HAL_PIXFMT_H__ */
