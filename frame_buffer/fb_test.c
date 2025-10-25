#include <stdint.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <errno.h>
#include <pthread.h>
#include <ap_hal_fb.h>


#define TEST_TRACE(...)         printf("%s[%d]\n", __func__, __LINE__)
#define TEST_LOGI(_fmt, ...)    printf(_fmt, ## __VA_ARGS__)
#define TEST_LOGE(_fmt, ...)    fprintf(stderr, "ERROR: "_fmt, ## __VA_ARGS__)

#define FB_TEST_CMD_LEN         128
#define FB_TEST_CMD_NUM         16
#define FB_TEST_BUF_NUM         16

struct fb_test_buf {
    ap_list_head_t      node;
    ap_fb_attr_t        attr;
    ap_fb_handle_t      fb;
};

struct fb_test_ctx {
    ap_mutex_t          lock;
    ap_list_head_t      list;
};

struct fb_test_buf *fb_test_get_buf(struct fb_test_ctx *ftc, const char *name)
{
    struct fb_test_buf *buf = NULL;

    ap_mutex_lock(&ftc->lock);

    ap_list_for_each_entry(buf, &ftc->list, node) {
        if (!strcmp(buf->fb->name, name)) {
            ap_mutex_unlock(&ftc->lock);
            return buf;
        }
    }

    ap_mutex_unlock(&ftc->lock);

    return NULL;
}

static int fb_test_add_buf(struct fb_test_ctx *ftc, struct fb_test_buf *buf)
{
    ap_mutex_lock(&ftc->lock);
    ap_list_add_tail(&buf->node, &ftc->list);
    ap_mutex_unlock(&ftc->lock);

    return 0;
}

static int fb_test_del_buf(struct fb_test_ctx *ftc, struct fb_test_buf *buf)
{
    ap_mutex_lock(&ftc->lock);
    ap_list_del(&buf->node);
    ap_mutex_unlock(&ftc->lock);

    return 0;
}

static void fb_test_show_buf(struct fb_test_buf *buf)
{
    ap_fb_attr_t *attr = &buf->attr;
    ap_fb_handle_t fb = buf->fb;
    ap_pixel_format_t *fmt = &fb->info.format;
    char f[128] = {};

    sprintf(f, "%s", ap_hal_pixfmt_name(fmt->pix_fmt));
    if (AP_PIX_FMT_IS_RAW(fmt->pix_fmt))
        sprintf(f + strlen(f), ", raw_pt: %d", fmt->raw_pt);
    if (AP_STREAM_VALID(fmt->strm_type))
        sprintf(f + strlen(f), ", stream: %d", fmt->strm_type);
    if (fmt->tile.ver != AP_TILE_VER_NONE)
        sprintf(f + strlen(f), ", tile: %dx%d, target: %d",
                fmt->tile.tile_h, fmt->tile.tile_v, fmt->tile.target);

    TEST_LOGI("\n");
    TEST_LOGI("**************** FB: %s ****************\n", fb->name);
    TEST_LOGI("resolution: %dx%d\n", fb->info.width, fb->info.height);
    TEST_LOGI("format: %s\n", f);
    TEST_LOGI("heap_id: %d, buf_num: %d, flag: 0x%x, frame size: %d, memory size: %d\n",
              attr->heap_id, attr->buf_num, fb->flag,
              ap_hal_fb_get_size(fb), ap_hal_fb_get_mem_size(fb));
    for (int i = 0; i < fb->nplanes; i++) {
        ap_frame_plane_t *pl = &fb->planes[i];

        if (fmt->tile.ver == AP_TILE_VER_NONE)
            TEST_LOGI("    plane[%d] - res: %dx%d, stride: %dx%d, "
                      "offset: %d, size: %d, mem: %d\n", i,
                      pl->width, pl->height, pl->hstride, pl->vstride,
                      pl->offset, pl->size, ap_hal_fb_get_plane_mem_size(fb, i));
        else
            TEST_LOGI("    plane[%d] - res: %dx%d, tile_size: %d, tile_num: %dx%d, "
                      "offset: %d, header: %d, payload: %d, mem: %d\n", i,
                      pl->width, pl->height, pl->tile_size, pl->n_tile_h,
                      pl->n_tile_v, pl->offset, pl->header, pl->size,
                      ap_hal_fb_get_plane_mem_size(fb, i));
    }
}

static int fb_test_show(struct fb_test_ctx *ftc, const char *name)
{
    struct fb_test_buf *buf = NULL;
    bool show_all = !strcmp(name, "all");

    ap_mutex_lock(&ftc->lock);

    ap_list_for_each_entry(buf, &ftc->list, node) {
        if (show_all || !strcmp(buf->fb->name, name))
            fb_test_show_buf(buf);
    }

    ap_mutex_unlock(&ftc->lock);

    return 0;
}

static int fb_test_show_fmt(struct fb_test_ctx *ftc, const char *type)
{
    int i, id;
    int start = AP_PIX_FMT_START;
    int end = AP_PIX_FMT_END;
    static struct fb_test_fmt {
        const char *type;
        int start, end;
    } fmt_t[] = {
        {"GEN",     AP_PIX_FMT_GEN_START,       AP_PIX_FMT_GEN_END},
        {"RAW",     AP_PIX_FMT_RAW_START,       AP_PIX_FMT_RAW_END},
        {"RGB",     AP_PIX_FMT_RGB_START,       AP_PIX_FMT_RGB_END},
        {"YUV420",  AP_PIX_FMT_YUV420_START,    AP_PIX_FMT_YUV420_END},
        {"YUV422",  AP_PIX_FMT_YUV422_START,    AP_PIX_FMT_YUV422_END},
        {"YUV444",  AP_PIX_FMT_YUV444_START,    AP_PIX_FMT_YUV444_END},
        {"Y_ONLY",  AP_PIX_FMT_Y_ONLY_START,    AP_PIX_FMT_Y_ONLY_END},
        { /* end */ },
    };

    for (i = 0; fmt_t[i].type; i++) {
        if (!strcasecmp(type, fmt_t[i].type)) {
            start = fmt_t[i].start;
            end = fmt_t[i].end;
            break;
        }
    }

    TEST_LOGI("pix_fmt_id  pix_fmt_name\n");
    for (id = start; id < end; id++) {
        const char *pname = ap_hal_pixfmt_name(id);

        for (i = 0; fmt_t[i].type; i++) {
            if (id == fmt_t[i].start) {
                TEST_LOGI("%s:\n", fmt_t[i].type);
                break;
            }
        }

        if (pname)
            TEST_LOGI("%10d  %s\n", id, pname);
    }

    return 0;
}

static int fb_test_alloc(struct fb_test_ctx *ftc, const char *name,
                         ap_frame_info_t *fi, uint32_t flag,
                         ap_mem_heap_t heap_id, uint32_t buf_num,
                         int stream_ratio)
{
    ap_fb_attr_t *attr;
    struct fb_test_buf *buf;
    int ret;

    if (fb_test_get_buf(ftc, name)) {
        TEST_LOGE("FB name '%s' is already in used\n", name);
        return -AP_EBUSY;
    }

    buf = malloc(sizeof(*buf));
    if (!buf) {
        TEST_LOGE("Alloc fb buf failed\n");
        return -AP_ENOMEM;
    }
    memset(buf, 0, sizeof(*buf));

    attr = &buf->attr;
    attr->flag = flag;
    attr->heap_id = heap_id;
    attr->buf_num = buf_num;
    if (strncmp(name, "def", 3))
        attr->name = name;

    if (AP_STREAM_VALID(fi->format.strm_type))
        attr->strm.compress_ratio = stream_ratio;

    buf->fb = ap_hal_fb_alloc(fi, attr);
    if (!buf->fb) {
        TEST_LOGE("Alloc fb failed!\n");
        ret = -AP_ENOMEM;
        goto _free_buf;
    }

    ret = fb_test_add_buf(ftc, buf);
    if (ret) {
        TEST_LOGE("Add test buf failed\n");
        goto _free_mem;
    }

    TEST_LOGI("Alloc fb done!\n");
    fb_test_show_buf(buf);

    return 0;

_free_mem:
    ap_hal_fb_free(buf->fb);
_free_buf:
    free(buf);
    return ret;
}

static int fb_test_free(struct fb_test_ctx *ftc, const char *name)
{
    struct fb_test_buf *buf;

    buf = fb_test_get_buf(ftc, name);
    if (!buf) {
        TEST_LOGE("No fb named '%s' found!\n", name);
        return -AP_EINVAL;
    }

    fb_test_del_buf(ftc, buf);
    ap_hal_fb_free(buf->fb);
    free(buf);

    TEST_LOGI("Free fb: %s!\n", name);

    return 0;
}

static int fb_test_parse_fmt(char *cfg, ap_pixel_format_t *fmt, int *stream_ratio)
{
    char *tmp;

    tmp = strsep(&cfg, "-");
    if (tmp) {
        fmt->pix_fmt = ap_hal_pixfmt_id(tmp);
        if (fmt->pix_fmt == AP_PIX_FMT_INVALID) {
            TEST_LOGE("Invalid or unsupported pix fmt: %s\n", tmp);
            return -AP_EINVAL;
        }
    }

    tmp = strsep(&cfg, "-");
    if (!tmp)
        return 0;

    if (AP_PIX_FMT_IS_RAW(fmt->pix_fmt)) {
        if (!strcasecmp(tmp, "RGGB")) {
            fmt->raw_pt = AP_RAW_RGGB;
        } else if (!strcasecmp(tmp, "GRBG")) {
            fmt->raw_pt = AP_RAW_GRBG;
        } else if (!strcasecmp(tmp, "BGGR")) {
            fmt->raw_pt = AP_RAW_BGGR;
        } else if (!strcasecmp(tmp, "GBRG")) {
            fmt->raw_pt = AP_RAW_GBRG;
        } else if (!strcasecmp(tmp, "WHITE")) {
            fmt->raw_pt = AP_RAW_WHITE;
        } else {
            TEST_LOGE("Unsupported raw pattern: %s\n", tmp);
            return -AP_EINVAL;
        }

        tmp = strsep(&cfg, "-");
    }

    if (tmp) {
        if (!strcmp(tmp, "stream")) {
            tmp = strsep(&cfg, "-");
            if (tmp)
                fmt->strm_type = strtol(tmp, NULL, 0);

            tmp = strsep(&cfg, "-");
            if (tmp)
                *stream_ratio = strtol(tmp, NULL, 0);
        } else {
            fmt->tile.ver = strtol(tmp, NULL, 0);
            if (fmt->tile.ver == AP_TILE_VER_NONE)
                return 0;

            tmp = strsep(&cfg, "-");
            if (tmp)
                fmt->tile.tile_h = strtol(tmp, NULL, 0);

            tmp = strsep(&cfg, "-");
            if (tmp)
                fmt->tile.tile_v = strtol(tmp, NULL, 0);

            tmp = strsep(&cfg, "-");
            if (tmp)
                fmt->tile.target = strtol(tmp, NULL, 0);
        }
    }

    return 0;
}

static int fb_test_parse_args(char *cmd, char **argv)
{
    char *tmp;
    int argc = 0;

    tmp = strsep(&cmd, " ");
    while (tmp) {
        if (tmp[0] != '\0') {
            argv[argc] = tmp;
            argc++;
            if (argc >= FB_TEST_CMD_NUM) {
                TEST_LOGE("Too many arguments\n");
                return 0;
            }
        }

        tmp = strsep(&cmd, " ");
    }

    return argc;
}

static int fb_test_subcmd_exec(struct fb_test_ctx *ftc, char *input)
{
    char *subcmd, *name;
    char *argv[FB_TEST_CMD_NUM] = { };
    int ret, argc, idx = 0;

    argc = fb_test_parse_args(input, argv);
    if (!argc) {
        return -AP_EINVAL;
    } else if (argc < 2) {
        TEST_LOGE("Too less arguments\n");
        return -AP_EINVAL;
    }

    subcmd = argv[idx++];
    name = argv[idx++];
    if (!strcmp(subcmd, "alloc")) {
        ap_frame_info_t _fi = {}, *fi = &_fi;
        ap_mem_heap_t heap_id = AP_MEM_HEAP_MEDIA;
        int stream_ratio = 0;
        uint32_t flag = 0, buf_num = 1;

        if (argc < 5) {
            TEST_LOGE("Too less arguments for cmd: %s\n", subcmd);
            return -AP_EINVAL;
        }

        fi->width = strtol(argv[idx++], NULL, 0);
        fi->height = strtol(argv[idx++], NULL, 0);
        ret = fb_test_parse_fmt(argv[idx++], &fi->format, &stream_ratio);
        if (ret)
            return ret;

        if (idx < argc)
            flag = strtol(argv[idx++], NULL, 0);

        if (idx < argc)
            heap_id = strtol(argv[idx++], NULL, 0);

        if (idx < argc)
            buf_num = strtol(argv[idx++], NULL, 0);

        return fb_test_alloc(ftc, name, fi, flag, heap_id, buf_num, stream_ratio);
    } else if (!strcmp(subcmd, "free")) {
        return fb_test_free(ftc, name);
    } else if (!strcmp(subcmd, "show")) {
        return fb_test_show(ftc, name);
    } else if (!strcmp(subcmd, "format")) {
        return fb_test_show_fmt(ftc, name);
    } else {
        TEST_LOGE("Unknown subcmd: %s\n", subcmd);
        return -AP_EINVAL;
    }

    return 0;
}

static void fb_test_subcmd_help(void)
{
    TEST_LOGI("Usage:\n");
    TEST_LOGI("\talloc  $name/default $hsize $vsize $pixfmt $flag $heap_id $buf_num\n");
    TEST_LOGI("\t\t$pixfmt: $fmt[-$pt][-$tile_type-$h-$v-$target]\n");
    TEST_LOGI("\t\t     or: $fmt[-$pt][-stream-$type-$ratio]\n");
    TEST_LOGI("\tfree   $name\n");
    TEST_LOGI("\tshow   $name/all\n");
    TEST_LOGI("\tformat all/gen/raw/rgb/yuv420/yuv422/yuv444/y_only\n");
    TEST_LOGI("\t\tshow supported pixel formats\n");
}

int main(int argc, char *argv[])
{
    struct fb_test_ctx ftc = { };
    char input[FB_TEST_CMD_LEN];

    ap_mutex_init(&ftc.lock);
    ap_list_init(&ftc.list);

    fb_test_subcmd_help();
    while (1) {
        printf("fb_test /> ");
        fgets(input, sizeof(input), stdin);
        input[strcspn(input, "\n")] = 0;

        if (!input[0])
            continue;

        if (!strncmp(input, "exit", 4)) {
            TEST_LOGI("Test Done! Exit...\n");
            break;
        }

        if (!strncmp(input, "help", 4)) {
            fb_test_subcmd_help();
        } else {
            if (fb_test_subcmd_exec(&ftc, input))
                fb_test_subcmd_help();
        }
    }

    return 0;
}
