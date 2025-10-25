#include <stdint.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <errno.h>
#include <pthread.h>
#include <ap_hal_mem.h>


#define TEST_TRACE(...)         printf("%s[%d]\n", __func__, __LINE__)
#define TEST_LOGI(_fmt, ...)    printf(_fmt, ## __VA_ARGS__)
#define TEST_LOGE(_fmt, ...)    fprintf(stderr, "ERROR: "_fmt, ## __VA_ARGS__)

#define MEM_TEST_CMD_LEN        128
#define MEM_TEST_CMD_NUM        16
#define MEM_TEST_BUF_NUM        16

struct mem_test_buf {
    ap_list_head_t      node;
    char                label[32];
    ap_mem_handle_t     handle;
};

struct mem_test_ctx {
    ap_mutex_t          lock;
    ap_list_head_t      list;
};

struct mem_test_buf *mem_test_get_buf(struct mem_test_ctx *mtc, const char *label)
{
    struct mem_test_buf *buf = NULL;

    ap_mutex_lock(&mtc->lock);

    ap_list_for_each_entry(buf, &mtc->list, node) {
        if (!strcmp(buf->label, label)) {
            ap_mutex_unlock(&mtc->lock);
            return buf;
        }
    }

    ap_mutex_unlock(&mtc->lock);

    return NULL;
}

static int mem_test_add_buf(struct mem_test_ctx *mtc, struct mem_test_buf *buf)
{
    ap_mutex_lock(&mtc->lock);
    ap_list_add_tail(&buf->node, &mtc->list);
    ap_mutex_unlock(&mtc->lock);

    return 0;
}

static int mem_test_del_buf(struct mem_test_ctx *mtc, struct mem_test_buf *buf)
{
    ap_mutex_lock(&mtc->lock);
    ap_list_del(&buf->node);
    ap_mutex_unlock(&mtc->lock);

    return 0;
}

static int mem_test_alloc(struct mem_test_ctx *mtc, const char *label,
                          const char *name, uint32_t size,
                          ap_mem_heap_t heap_id, uint32_t flags)
{
    ap_mem_alloc_attr_t attr = {
        .name = name,
        .size = size,
        .heap_id = heap_id,
        .flags = flags
    };
    struct mem_test_buf *buf;
    int ret;

    if (mem_test_get_buf(mtc, label)) {
        TEST_LOGE("Memory label '%s' is already exist\n", label);
        return -AP_EBUSY;
    }

    buf = ap_zalloc(sizeof(*buf));
    if (!buf) {
        TEST_LOGE("Alloc memory buf failed\n");
        return -AP_ENOMEM;
    }

    strcpy(buf->label, label);
    buf->handle = ap_hal_mem_alloc(&attr);
    if (!buf->handle) {
        TEST_LOGE("Alloc memory failed, name: %s, size: %d, heap: %d\n",
                  name, size, heap_id);
        ret = -AP_ENOMEM;
        goto _free_buf;
    }

    ret = mem_test_add_buf(mtc, buf);
    if (ret) {
        TEST_LOGE("Add test buf failed\n");
        goto _free_mem;
    }

    TEST_LOGI("%s: alloc memory done! name: %s\n", label, name);

    return 0;

_free_mem:
    ap_hal_mem_free(buf->handle);
_free_buf:
    free(buf);
    return ret;
}

static int mem_test_free(struct mem_test_ctx *mtc, const char *label)
{
    struct mem_test_buf *buf;

    buf = mem_test_get_buf(mtc, label);
    if (!buf) {
        TEST_LOGE("No memory label '%s' found!\n", label);
        return -AP_EINVAL;
    }

    mem_test_del_buf(mtc, buf);

    ap_hal_mem_unmap(buf->handle);
    ap_hal_mem_free(buf->handle);
    free(buf);

    TEST_LOGI("%s: free memory %s!\n", label, ap_hal_mem_get_name(buf->handle));

    return 0;
}

static int mem_test_export(struct mem_test_ctx *mtc, const char *label)
{
    struct mem_test_buf *buf;
    uint64_t share_hd;

    buf = mem_test_get_buf(mtc, label);
    if (!buf) {
        TEST_LOGE("No memory label '%s' found!\n", label);
        return -AP_EINVAL;
    }

    share_hd = ap_hal_mem_export(buf->handle);
    if (!share_hd) {
        TEST_LOGE("Get share handle failed\n");
        return -AP_EFAULT;
    }

    TEST_LOGI("%s: share handle - 0x%016lx\n", label, share_hd);

    return 0;
}

static int mem_test_import(struct mem_test_ctx *mtc, char *label, uint64_t share_hd)
{
    struct mem_test_buf *buf;
    int ret;

    if (mem_test_get_buf(mtc, label)) {
        TEST_LOGE("Memory label '%s' is already exist\n", label);
        return -AP_EBUSY;
    }

    buf = ap_zalloc(sizeof(*buf));
    if (!buf) {
        TEST_LOGE("Alloc memory buf failed\n");
        return -AP_ENOMEM;
    }

    strcpy(buf->label, label);
    buf->handle = ap_hal_mem_import(share_hd);
    if (!buf->handle) {
        TEST_LOGE("Import memory failed, hd: 0x%016lx\n", share_hd);
        ret = -AP_ENOMEM;
        goto _free_buf;
    }

    ret = mem_test_add_buf(mtc, buf);
    if (ret) {
        TEST_LOGE("Add test buf failed\n");
        goto _free_mem;
    }

    TEST_LOGI("%s: import memory done! name: %s\n",
              label, ap_hal_mem_get_name(buf->handle));

    return 0;
_free_mem:
    ap_hal_mem_free(buf->handle);
_free_buf:
    free(buf);
    return ret;
}

static int mem_test_show_fd(struct mem_test_ctx *mtc, const char *label)
{
    struct mem_test_buf *buf;
    int fd;

    buf = mem_test_get_buf(mtc, label);
    if (!buf) {
        TEST_LOGE("No memory label '%s' found!\n", label);
        return -AP_EINVAL;
    }

    fd = ap_hal_mem_get_fd(buf->handle);
    if (!fd) {
        TEST_LOGE("Get memroy fd failed\n");
        return -AP_EFAULT;
    }

    TEST_LOGI("%s: memory fd - %d\n", label, fd);

    return 0;
}

static int mem_test_import_fd(struct mem_test_ctx *mtc, char *label, int fd)
{
    struct mem_test_buf *buf;
    int ret;

    if (mem_test_get_buf(mtc, label)) {
        TEST_LOGE("Memory label '%s' is already exist\n", label);
        return -AP_EBUSY;
    }

    buf = ap_zalloc(sizeof(*buf));
    if (!buf) {
        TEST_LOGE("Alloc memory buf failed\n");
        return -AP_ENOMEM;
    }

    strcpy(buf->label, label);
    buf->handle = ap_hal_mem_import_by_fd(fd);
    if (!buf->handle) {
        TEST_LOGE("Import memory by fd failed, fd: %d\n", fd);
        ret = -AP_ENOMEM;
        goto _free_buf;
    }

    ret = mem_test_add_buf(mtc, buf);
    if (ret) {
        TEST_LOGE("Add test buf failed\n");
        goto _free_mem;
    }

    TEST_LOGI("%s: import memory by fd done! name: %s\n",
              label, ap_hal_mem_get_name(buf->handle));

    return 0;
_free_mem:
    ap_hal_mem_free(buf->handle);
_free_buf:
    free(buf);
    return ret;
}

static int mem_test_show_buf(struct mem_test_buf *buf)
{
    const char *name;
    void *vaddr;
    uint64_t paddr;
    uint32_t size;
    ap_mem_heap_t heap_id;

    name = ap_hal_mem_get_name(buf->handle);
    if (!name) {
        TEST_LOGE("Get memory name failed\n");
        return -AP_EFAULT;
    }

    vaddr = ap_hal_mem_map(buf->handle);
    if (!vaddr) {
        TEST_LOGE("Get memory vaddr failed\n");
        return -AP_EFAULT;
    }

    paddr = ap_hal_mem_get_paddr(buf->handle);
    if (!paddr) {
        TEST_LOGE("Get memory paddr failed\n");
        return -AP_EFAULT;
    }

    size = ap_hal_mem_get_size(buf->handle);
    if (!size) {
        TEST_LOGE("Get memory size failed\n");
        return -AP_EFAULT;
    }

    heap_id = ap_hal_mem_get_heap(buf->handle);
    if (heap_id == AP_MEM_HEAP_INVALID) {
        TEST_LOGE("Get memory heap id failed\n");
        return -AP_EFAULT;
    }

    TEST_LOGI("%32s %9d 0x%012lx 0x%012lx %4d %s\n",
              buf->label, size, paddr, (uint64_t)vaddr, heap_id, name);

    return 0;
}

static int mem_test_show(struct mem_test_ctx *mtc, const char *label)
{
    struct mem_test_buf *buf;
    bool show_all = !strcmp(label, "all");

    TEST_LOGI("%32s %9s %14s %14s %4s %s\n",
              "label", "size", "paddr", "vaddr", "heap", "name");

    ap_mutex_lock(&mtc->lock);

    ap_list_for_each_entry(buf, &mtc->list, node) {
        if (show_all || !strcmp(buf->label, label))
            mem_test_show_buf(buf);
    }

    ap_mutex_unlock(&mtc->lock);

    return 0;
}

static int mem_test_write(struct mem_test_ctx *mtc, const char *label,
                          uint32_t offs, uint32_t len, uint8_t *data)
{
    struct mem_test_buf *buf;
    void *vaddr;
    int ret;

    buf = mem_test_get_buf(mtc, label);
    if (!buf) {
        TEST_LOGE("No memory label '%s' found!\n", label);
        return -AP_EINVAL;
    }

    vaddr = ap_hal_mem_map(buf->handle);
    if (!vaddr) {
        TEST_LOGE("Get memory vaddr failed\n");
        return -AP_EFAULT;
    }

    ret = ap_hal_mem_sync_start(buf->handle);
    if (ret) {
        TEST_LOGE("Memory sync start failed\n");
        return ret;
    }

    memcpy((uint8_t *)vaddr + offs, data, len);

    ap_hal_mem_sync_end(buf->handle);

    TEST_LOGI("%s: write %d data to vaddr: %p\n", label, len, (uint8_t *)vaddr + offs);

    return 0;
}

static int mem_test_read(struct mem_test_ctx *mtc, const char *label,
                         uint32_t offs, uint32_t len)
{
    struct mem_test_buf *buf;
    void *vaddr;
    uint8_t data[len];
    int ret;

    buf = mem_test_get_buf(mtc, label);
    if (!buf) {
        TEST_LOGE("No memory label '%s' found!\n", label);
        return -AP_EINVAL;
    }

    vaddr = ap_hal_mem_map(buf->handle);
    if (!vaddr) {
        TEST_LOGE("Get memory vaddr failed\n");
        return -AP_EFAULT;
    }

    ret = ap_hal_mem_sync_start(buf->handle);
    if (ret) {
        TEST_LOGE("Memory sync start failed\n");
        return ret;
    }

    memcpy(data, (uint8_t *)vaddr + offs, len);

    ap_hal_mem_sync_end(buf->handle);

    TEST_LOGI("%s: read %d data from vaddr: %p\n", label, len, (uint8_t *)vaddr + offs);
    for (int i = 0; i < len; i++) {
        if ((i % 8) == 0)
            TEST_LOGI("\t");

        TEST_LOGI("0x%02x", data[i]);

        if (((i % 8) == 7) || (i == (len - 1)))
            TEST_LOGI("\n");
        else
            TEST_LOGI(", ");
    }

    return 0;
}

static int mem_test_sync(struct mem_test_ctx *mtc, const char *label,
                         uint32_t offs, uint32_t len, uint32_t flag, bool start)
{
    struct mem_test_buf *buf;
    char pr[128] = { };
    int ret;

    buf = mem_test_get_buf(mtc, label);
    if (!buf) {
        TEST_LOGE("No memory label '%s' found!\n", label);
        return -AP_EINVAL;
    }

    if (start) {
        if (len)
            ret = ap_hal_mem_sync_start_partial(buf->handle, offs, len, flag);
        else
            ret = ap_hal_mem_sync_start_with_flag(buf->handle, flag);
    } else {
        if (len)
            ret = ap_hal_mem_sync_end_partial(buf->handle, offs, len, flag);
        else
            ret = ap_hal_mem_sync_end_with_flag(buf->handle, flag);
    }

    if (!ret) {
        if (len)
            sprintf(pr, "offs: %u, len: %u", offs, len);
        else
            strcpy(pr, "whole memory");

        TEST_LOGI("%s: Sync %s done with %s\n", label, start ? "start" : "end", pr);
    }

    return 0;
}

static int mem_test_tag(struct mem_test_ctx *mtc, const char *label,
                        const char *tag, bool add)
{
    struct mem_test_buf *buf;
    int ret;

    buf = mem_test_get_buf(mtc, label);
    if (!buf) {
        TEST_LOGE("No memory label '%s' found!\n", label);
        return -AP_EINVAL;
    }

    if (add)
        ret = ap_hal_mem_tag_add(buf->handle, tag);
    else
        ret = ap_hal_mem_tag_remove(buf->handle, tag);

    if (!ret)
        TEST_LOGI("%s: %s tag %s done!\n", label, add ? "Add" : "Remove", tag);

    return ret;
}

static int mem_test_parse_args(char *cmd, char **argv)
{
    char *tmp;
    int argc = 0;

    tmp = strsep(&cmd, " ");
    while (tmp) {
        if (tmp[0] != '\0') {
            argv[argc] = tmp;
            argc++;
            if (argc >= MEM_TEST_CMD_NUM) {
                TEST_LOGE("Too many arguments\n");
                return 0;
            }
        }

        tmp = strsep(&cmd, " ");
    }

    return argc;
}

static int mem_test_subcmd_exec(struct mem_test_ctx *mtc, char *input)
{
    char *subcmd, *label;
    char *argv[MEM_TEST_CMD_NUM] = { };
    int argc, idx = 0;

    argc = mem_test_parse_args(input, argv);
    if (!argc) {
        return -AP_EINVAL;
    } else if (argc < 2) {
        TEST_LOGE("Too less arguments\n");
        return -AP_EINVAL;
    }

    subcmd = argv[idx++];
    label = argv[idx++];
    if (!strcmp(subcmd, "alloc")) {
        char *name;
        uint32_t size, heap_id, flags = 0;

        if (argc < 5) {
            TEST_LOGE("Too less arguments for cmd: %s\n", subcmd);
            return -AP_EINVAL;
        }

        name = argv[idx++];
        size = strtol(argv[idx++], NULL, 0);
        heap_id = strtol(argv[idx++], NULL, 0);
        if (idx < argc)
            flags = strtol(argv[idx++], NULL, 0);

        return mem_test_alloc(mtc, label, name, size, (ap_mem_heap_t)heap_id, flags);
    } else if (!strcmp(subcmd, "free")) {
        return mem_test_free(mtc, label);
    } else if (!strcmp(subcmd, "export")) {
        return mem_test_export(mtc, label);
    } else if (!strcmp(subcmd, "import")) {
        uint64_t share_hd = strtoull(argv[idx++], NULL, 0);

        return mem_test_import(mtc, label, share_hd);
    } else if (!strcmp(subcmd, "show_fd")) {
        return mem_test_show_fd(mtc, label);
    } else if (!strcmp(subcmd, "import_fd")) {
        int fd = strtol(argv[idx++], NULL, 0);

        return mem_test_import_fd(mtc, label, fd);
    } else if (!strcmp(subcmd, "show")) {
        return mem_test_show(mtc, label);
    } else if (!strcmp(subcmd, "write")) {
        uint32_t offs, len = 0;
        uint8_t data[128] = { };

        if (argc < 4) {
            TEST_LOGE("Too less arguments for cmd: %s\n", subcmd);
            return -AP_EINVAL;
        }

        offs = strtol(argv[idx++], NULL, 0);
        for (len = 0; idx < argc; idx++, len++) {
            data[len] = strtol(argv[idx], NULL, 0);
        }

        return mem_test_write(mtc, label, offs, len, data);
    } else if (!strcmp(subcmd, "read")) {
        uint32_t offs, len = 0;

        if (argc < 4) {
            TEST_LOGE("Too less arguments for cmd: %s\n", subcmd);
            return -AP_EINVAL;
        }

        offs = strtol(argv[idx++], NULL, 0);
        len = strtol(argv[idx++], NULL, 0);

        return mem_test_read(mtc, label, offs, len);
    } else if (!strcmp(subcmd, "sync")) {
        const char *tmp;
        bool start = true;
        uint32_t flag = 0;
        uint32_t offs = 0, len = 0;

        if (argc < 4) {
            TEST_LOGE("Too less arguments for cmd: %s\n", subcmd);
            return -AP_EINVAL;
        }

        tmp = argv[idx++];
        start = !strcmp(tmp, "start");

        tmp = argv[idx++];
        if (!strcmp(tmp, "r"))
            flag = AP_MEM_SYNC_READ;
        else if (!strcmp(tmp, "w"))
            flag = AP_MEM_SYNC_WRITE;
        else if (!strcmp(tmp, "rw"))
            flag = AP_MEM_SYNC_RW;
        else {
            TEST_LOGE("Unknown read/write option: %s\n", tmp);
            return -AP_EINVAL;
        }

        if (idx < argc)
            offs = strtol(argv[idx++], NULL, 0);

        if (idx < argc)
            len = strtol(argv[idx++], NULL, 0);

        return mem_test_sync(mtc, label, offs, len, flag, start);
    } else if (!strcmp(subcmd, "tag")) {
        const char *tag, *tmp;
        bool add;

        if (argc < 4) {
            TEST_LOGE("Too less arguments for cmd: %s\n", subcmd);
            return -AP_EINVAL;
        }

        tmp = argv[idx++];
        add = !strcmp(tmp, "add");

        tag = argv[idx++];

        return mem_test_tag(mtc, label, tag, add);
    } else {
        TEST_LOGE("Unknown subcmd: %s\n", subcmd);
        return -AP_EINVAL;
    }

    return 0;
}

static void mem_test_subcmd_help(void)
{
    TEST_LOGI("Usage:\n");
    TEST_LOGI("\talloc     $label $name $size $heap_id [$flags]\n");
    TEST_LOGI("\tfree      $label\n");
    TEST_LOGI("\texport    $label\n");
    TEST_LOGI("\timport    $label $share_hd\n");
    TEST_LOGI("\tshow_fd   $label\n");
    TEST_LOGI("\timport_fd $label $fd\n");
    TEST_LOGI("\tshow      $label/all\n");
    TEST_LOGI("\twrite     $label $offset $byte [$byte ...]\n");
    TEST_LOGI("\tread      $label $offset $size\n");
    TEST_LOGI("\tsync      $label start/end r/w/rw [$offset $length]\n");
    TEST_LOGI("\ttag       $label add/remove $tag_name\n");
}

int main(int argc, char *argv[])
{
    struct mem_test_ctx mtc = { };
    char input[MEM_TEST_CMD_LEN];

    ap_mutex_init(&mtc.lock);
    ap_list_init(&mtc.list);

    mem_test_subcmd_help();
    while (1) {
        printf("mem_test /> ");
        fgets(input, sizeof(input), stdin);
        input[strcspn(input, "\n")] = 0;

        if (!input[0])
            continue;

        if (!strncmp(input, "exit", 4)) {
            TEST_LOGI("Test Done! Exit...\n");
            break;
        }

        if (!strncmp(input, "help", 4)) {
            mem_test_subcmd_help();
        } else {
            if (mem_test_subcmd_exec(&mtc, input))
                mem_test_subcmd_help();
        }
    }

    return 0;
}
