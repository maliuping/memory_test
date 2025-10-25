#include <fcntl.h>
#include <unistd.h>
#include <stdbool.h>
#include <sys/ioctl.h>
#include <sys/types.h>
#include <sys/mman.h>
#include <linux/dma-heap.h>
#include <linux/dma-buf.h>
#include <dma_buf_share.h>
#include "mem.h"

#define to_dmabuf_data(_hd)   ((mem_dmabuf_data_t *)((_hd)->priv))

typedef struct mem_dmabuf_data {
    int             heap_fd;
    int             share_fd;

    void            *vaddr;
    int             map_cnt;
    int             ref_cnt;
    ap_mutex_t      lock;
} mem_dmabuf_data_t;

typedef struct mem_dmabuf_dev {
    const char      *name;
    int             fd;
    int             ref_cnt;
} mem_dmabuf_dev_t;

#define AP_MEM_SHARE            (AP_MEM_HEAP_MAX)
#define AP_MEM_DEV_NUM          (AP_MEM_HEAP_MAX + 1)
#define DMABUF_DEV(_id, _nm)    [_id] = { .name = _nm, .fd = -1, }

#ifdef AP_MEM_USE_CMA
static mem_dmabuf_dev_t dmabuf_dev[AP_MEM_DEV_NUM] = {
    DMABUF_DEV(AP_MEM_HEAP_GENERIC, "/dev/dma_heap/linux,cma"),
    DMABUF_DEV(AP_MEM_SHARE,        "/dev/dma_buf_share"),
};
#else
static mem_dmabuf_dev_t dmabuf_dev[AP_MEM_DEV_NUM] = {
    DMABUF_DEV(AP_MEM_HEAP_GENERIC, "/dev/dma_heap/generic"),
    DMABUF_DEV(AP_MEM_HEAP_MEDIA,   "/dev/dma_heap/media"),
    DMABUF_DEV(AP_MEM_HEAP_CAMERA,  "/dev/dma_heap/camera"),
    DMABUF_DEV(AP_MEM_HEAP_VIDEO,   "/dev/dma_heap/video"),
    DMABUF_DEV(AP_MEM_HEAP_GRAPHIC, "/dev/dma_heap/graphic"),
    DMABUF_DEV(AP_MEM_HEAP_DISPLAY, "/dev/dma_heap/display"),
    DMABUF_DEV(AP_MEM_HEAP_AI,      "/dev/dma_heap/ai"),
    DMABUF_DEV(AP_MEM_HEAP_SHM,     "/dev/dma_heap/shm"),
    DMABUF_DEV(AP_MEM_SHARE,        "/dev/dma_buf_share"),
};
#endif

AP_DEFINE_MUTEX_STATIC(dev_lock);
static ap_u32_t mem_id;

static inline ap_u32_t _mem_id()
{
    ap_u32_t id = 0;

    ap_mutex_lock(&dev_lock);
    id = mem_id++;
    ap_mutex_unlock(&dev_lock);

    return id;
}

static int mem_dmabuf_dev_open(int dev_id)
{
    mem_dmabuf_dev_t *dev = NULL;
    int ret;

    if (dev_id < 0 || dev_id >= AP_MEM_DEV_NUM)
        return -AP_EINVAL;

    dev = &dmabuf_dev[dev_id];
    if (!dev->name)
        return -AP_ENODEV;

    ap_mutex_lock(&dev_lock);

    if (!dev->ref_cnt) {
        ret = access(dev->name, F_OK);
        if (ret)
            goto _exit;

        dev->fd = open(dev->name, O_RDWR | O_CLOEXEC);
        if (dev->fd < 0) {
            if (dev_id != AP_MEM_SHARE)
                MEM_LOGW("Can't open heap '%s', try other!\n", dev->name);
            else
                MEM_LOGE("Open device '%s' failed!\n", dev->name);

            ret = dev->fd;
            goto _exit;
        }
    }

    ret = dev->fd;
    dev->ref_cnt++;

_exit:
    ap_mutex_unlock(&dev_lock);
    return ret;
}

static void mem_dmabuf_dev_close(int fd)
{
    mem_dmabuf_dev_t *dev = NULL;

    ap_mutex_lock(&dev_lock);

    for (int i = 0; i < AP_MEM_DEV_NUM; i++) {
        if (dmabuf_dev[i].fd == fd) {
            dev = &dmabuf_dev[i];
            break;
        }
    }

    if (!dev || !dev->ref_cnt)
        goto _exit;

    if (dev->ref_cnt > 0)
        dev->ref_cnt--;

    if (!dev->ref_cnt) {
        close(fd);
        dev->fd = -1;
    }

_exit:
    ap_mutex_unlock(&dev_lock);
}

static ap_res_t mem_dmabuf_do_alloc(int heap_id, ap_size_t size, uint32_t flags,
                                    int *real_heap, int *heap_fd, int *buf_fd)
{
    struct dma_heap_allocation_data data = { };
    int hfd;
    ap_res_t ret;

    MEM_LOGD("Try heap: %d\n", heap_id);

    hfd = mem_dmabuf_dev_open(heap_id);
    if (hfd < 0)
        return hfd;

    data.len = size;
    data.fd_flags = O_RDWR | O_CLOEXEC;
    if (flags & AP_MEM_FLAG_NOCACHE)
        data.fd_flags |= O_SYNC;
    ret = ioctl(hfd, DMA_HEAP_IOCTL_ALLOC, &data);
    if (ret < 0) {
        MEM_LOGW("Can't alloc memory from heap %d, try other!\n", heap_id);
        goto _err_close;
    }

    *buf_fd = data.fd;
    *heap_fd = hfd;
    *real_heap = heap_id;

    return 0;

_err_close:
    mem_dmabuf_dev_close(hfd);
    return ret;
}

#define AP_MEM_HEAP_RETRY_END   AP_MEM_HEAP_SHM
static ap_res_t mem_dmabuf_alloc_buf(int heap_id, ap_size_t size, uint32_t flags,
                                     int *real_heap, int *heap_fd, int *buf_fd)
{
    ap_res_t ret;

    switch (heap_id) {
    case DMA_HEAP_CAMERA...DMA_HEAP_AI:
        ret = mem_dmabuf_do_alloc(heap_id, size, flags, real_heap, heap_fd, buf_fd);
        if (ret)
            return mem_dmabuf_alloc_buf(AP_MEM_HEAP_MEDIA, size, flags,
                                        real_heap, heap_fd, buf_fd);
        return 0;
    case AP_MEM_HEAP_MEDIA:
        ret = mem_dmabuf_do_alloc(heap_id, size, flags, real_heap, heap_fd, buf_fd);
        if (ret)
            return mem_dmabuf_alloc_buf(AP_MEM_HEAP_GENERIC, size, flags,
                                        real_heap, heap_fd, buf_fd);
        return 0;
    case AP_MEM_HEAP_SHM:
        return mem_dmabuf_do_alloc(heap_id, size, flags, real_heap, heap_fd, buf_fd);
    default:
        for (int i = 0; i < AP_MEM_HEAP_RETRY_END; i++) {
            ret = mem_dmabuf_do_alloc(i, size, flags, real_heap, heap_fd, buf_fd);
            if (ret == 0)
                return 0;
        }
        return -AP_ENOMEM;
    }
}

static ap_res_t mem_dmabuf_alloc(ap_mem_handle_t handle, ap_mem_alloc_attr_t *attr)
{
    mem_dmabuf_data_t *data;
    struct dma_buf_bind_info bind_info = { };
    int real_heap, heap_fd, buf_fd;

    int ret = 0;

    data = ap_zalloc(sizeof(*data));
    if (!data) {
        MEM_LOGE("Alloc memory priv data failed\n");
        return -AP_ENOMEM;
    }

    handle->flags = attr->flags;
    handle->size = attr->size;
    if (attr->name)
        strncpy(handle->name, attr->name, AP_MEM_NAME_LEN - 1);
    else
        sprintf(handle->name, "%d-%u", getpid(), _mem_id());

    ret = mem_dmabuf_alloc_buf(attr->heap_id, handle->size, handle->flags,
                               &real_heap, &heap_fd, &buf_fd);
    if (ret) {
        MEM_LOGE("%s: Alloc memory failed\n", handle->name);
        goto _err_free;
    }

    data->heap_fd = heap_fd;
    handle->heap_id = real_heap;
    handle->buf_fd = buf_fd;

    /* set buf name */
    ret = ioctl(handle->buf_fd, DMA_BUF_SET_NAME_B, handle->name);
    if (ret < 0) {
        MEM_LOGE("%s: Set memory name failed\n", handle->name);
        goto _err_close_buf;
    }

    /* bind buf with share device and get paddr & share handle */
    ret = mem_dmabuf_dev_open(AP_MEM_SHARE);
    if (ret < 0) {
        MEM_LOGE("%s: Open share device failed\n", handle->name);
        goto _err_close_buf;
    }
    data->share_fd = ret;

    bind_info.buf_fd = handle->buf_fd;
    bind_info.size = handle->size;
    ret = ioctl(data->share_fd, SH_IOC_BIND, &bind_info);
    if (ret < 0) {
        MEM_LOGE("%s: Bind share device failed\n", handle->name);
        goto _err_close_share;
    }

    handle->share_hd = bind_info.handle;
    handle->paddr = bind_info.paddr;
    handle->priv = data;

    ap_mutex_init(&data->lock);
    data->ref_cnt++;

    return 0;

_err_close_share:
    mem_dmabuf_dev_close(data->share_fd);
_err_close_buf:
    close(handle->buf_fd);
    mem_dmabuf_dev_close(data->heap_fd);
_err_free:
    ap_free(data);

    return ret;
}

static ap_res_t mem_dmabuf_free(ap_mem_handle_t handle)
{
    mem_dmabuf_data_t *data = to_dmabuf_data(handle);
    bool free = false;

    if (!data)
        return 0;

    ap_mutex_lock(&data->lock);
    if (data->ref_cnt) {
        data->ref_cnt--;

        if (!data->ref_cnt) {
            free = true;

            if (data->vaddr)
                munmap(data->vaddr, handle->size);
        }
    }
    ap_mutex_unlock(&data->lock);

    if (free) {
        ioctl(data->share_fd, SH_IOC_UNBIND, &handle->share_hd);
        mem_dmabuf_dev_close(data->share_fd);

        close(handle->buf_fd);

        if (data->heap_fd > 0)
            mem_dmabuf_dev_close(data->heap_fd);

        ap_mutex_deinit(&data->lock);
        ap_free(data);
    } else {
        close(handle->buf_fd);
    }

    return 0;
}

static void *mem_dmabuf_map(ap_mem_handle_t handle)
{
    mem_dmabuf_data_t *data = to_dmabuf_data(handle);

    ap_mutex_lock(&data->lock);
    if (!data->map_cnt) {
        data->vaddr = mmap(NULL, handle->size, PROT_READ | PROT_WRITE,
                           MAP_SHARED, handle->buf_fd, 0);
        if (data->vaddr == MAP_FAILED) {
            data->vaddr = NULL;
            MEM_LOGE("%s: Memory map failed\n", handle->name);
            goto _exit;
        }
    }

    data->map_cnt++;

_exit:
    ap_mutex_unlock(&data->lock);
    return data->vaddr;
}

static void mem_dmabuf_unmap(ap_mem_handle_t handle)
{
    mem_dmabuf_data_t *data = to_dmabuf_data(handle);

    ap_mutex_lock(&data->lock);
    if (!data->map_cnt)
        goto _exit;

    data->map_cnt--;
    if (!data->map_cnt) {
        munmap(data->vaddr, handle->size);
        data->vaddr = NULL;
    }

_exit:
    ap_mutex_unlock(&data->lock);
}

static ap_res_t mem_dmabuf_sync(ap_mem_handle_t handle, ap_mem_sync_flag_t flag, bool start)
{
    struct dma_buf_sync sync = { };
    int ret;

    if (handle->flags & AP_MEM_FLAG_NOCACHE) {
        MEM_LOGD("%s: Mem is non-cached, skip sync\n", handle->name);
        return 0;
    }

    /* only do sync while start with read and end with write */
    if ((start && !(flag & AP_MEM_SYNC_READ)) ||
        (!start && !(flag & DMA_BUF_SYNC_WRITE)))
            return 0;

    sync.flags = start ? DMA_BUF_SYNC_START : DMA_BUF_SYNC_END;
    if (flag & AP_MEM_SYNC_READ)
        sync.flags |= DMA_BUF_SYNC_READ;
    if (flag & DMA_BUF_SYNC_WRITE)
        sync.flags |= DMA_BUF_SYNC_WRITE;

    ret = ioctl(handle->buf_fd, DMA_BUF_IOCTL_SYNC, &sync);
    if (ret) {
        MEM_LOGE("%s: Do sync %s failed\n", handle->name,
                 start ? "start" : "end");
        return ret;
    }

    return 0;
}

static ap_res_t mem_dmabuf_sync_start(ap_mem_handle_t handle, ap_mem_sync_flag_t flag)
{
    return mem_dmabuf_sync(handle, flag, true);
}

static ap_res_t mem_dmabuf_sync_end(ap_mem_handle_t handle, ap_mem_sync_flag_t flag)
{
    return mem_dmabuf_sync(handle, flag, false);
}

static ap_res_t mem_dmabuf_sync_partial(ap_mem_handle_t handle, uint64_t offset,
                                        uint64_t length, ap_mem_sync_flag_t flag,
                                        bool start)
{
    mem_dmabuf_data_t *data = to_dmabuf_data(handle);
    struct dma_buf_sync_partial sync_partial = {
        .handle = handle->share_hd,
        .offset = offset,
        .length = length,
        .flags  = start ? DMA_BUF_SYNC_START : DMA_BUF_SYNC_END,
    };
    int ret;

    if (handle->flags & AP_MEM_FLAG_NOCACHE) {
        MEM_LOGD("%s: Mem is non-cached, skip sync\n", handle->name);
        return 0;
    }

    /* only do sync while start with read and end with write */
    if ((start && !(flag & AP_MEM_SYNC_READ)) ||
        (!start && !(flag & DMA_BUF_SYNC_WRITE)))
            return 0;

    if (flag & AP_MEM_SYNC_READ)
        sync_partial.flags |= DMA_BUF_SYNC_READ;
    if (flag & DMA_BUF_SYNC_WRITE)
        sync_partial.flags |= DMA_BUF_SYNC_WRITE;

    ret = ioctl(data->share_fd, SH_IOC_SYNC_PARTIAL, &sync_partial);
    if (ret) {
        MEM_LOGE("%s: Do sync %s failed, offset: %lu, length: %lu\n",
                 handle->name, start ? "start" : "end", offset, length);
        return ret;
    }

    return 0;
}

static ap_res_t mem_dmabuf_sync_start_partial(ap_mem_handle_t handle, uint64_t offset,
                                              uint64_t length, ap_mem_sync_flag_t flag)
{
    return mem_dmabuf_sync_partial(handle, offset, length, flag, true);
}

static ap_res_t mem_dmabuf_sync_end_partial(ap_mem_handle_t handle, uint64_t offset,
                                            uint64_t length, ap_mem_sync_flag_t flag)
{
    return mem_dmabuf_sync_partial(handle, offset, length, flag, false);
}

static ap_res_t mem_dmabuf_import(ap_mem_handle_t handle, ap_mem_share_handle_t share_handle)
{
    mem_dmabuf_data_t *data;
    struct dma_buf_import_info import_info = { };
    int ret = 0;

    data = ap_zalloc(sizeof(*data));
    if (!data) {
        MEM_LOGE("Alloc memory priv data failed\n");
        return -AP_ENOMEM;
    }
    handle->priv = data;

    /* for imported buf, no need to care about the heap */
    data->heap_fd = -1;
    handle->heap_id = AP_MEM_HEAP_MAX;

    /* import the buf from share device */
    ret = mem_dmabuf_dev_open(AP_MEM_SHARE);
    if (ret < 0) {
        MEM_LOGE("%s: Open share device failed\n", handle->name);
        goto _err_free;
    }
    data->share_fd = ret;
    handle->share_hd = share_handle;

    import_info.handle = handle->share_hd;
    ret = ioctl(data->share_fd, SH_IOC_APPORT, &import_info);
    if (ret < 0) {
        MEM_LOGE("hd-%lx: Import share buf failed\n", (long)handle->share_hd);
        goto _err_close_share;
    }

    handle->buf_fd = import_info.buf_fd;
    handle->size = import_info.size;
    handle->paddr = import_info.paddr;
    handle->heap_id = import_info.heap_id;
    strcpy(handle->name, import_info.name);
    if (import_info.no_cache)
        handle->flags = AP_MEM_FLAG_NOCACHE;

    ap_mutex_init(&data->lock);
    data->ref_cnt++;

    return 0;

_err_close_share:
    mem_dmabuf_dev_close(data->share_fd);
_err_free:
    free(data);

    return ret;
}

static ap_res_t mem_dmabuf_import_by_fd(ap_mem_handle_t handle, int fd)
{
    /* TODO: to support fd from 3rd party pkg */

    MEM_LOGE("fd is invalid or is not getted by AP API\n");

    return -AP_EINVAL;
}

static ap_res_t mem_dmabuf_tag(ap_mem_handle_t handle, const char *tag, bool add)
{
    mem_dmabuf_data_t *data = to_dmabuf_data(handle);
    struct dma_buf_tag_data tdata = { };
    int ret;

    tdata.add = add;
    tdata.handle = handle->share_hd;
    strcpy(tdata.tag, tag);
    ret = ioctl(data->share_fd, SH_IOC_TAG, &tdata);
    if (ret) {
        MEM_LOGE("%s: %s tag %s failed\n",
                 handle->name, add ? "Add" : "Remove", tag);
        return ret;
    }

    return 0;
}

static ap_res_t mem_dmabuf_tag_add(ap_mem_handle_t handle, const char *tag)
{
    return mem_dmabuf_tag(handle, tag, true);
}

static ap_res_t mem_dmabuf_tag_remove(ap_mem_handle_t handle, const char *tag)
{
    return mem_dmabuf_tag(handle, tag, false);
}

const ap_mem_ops_t mem_dmabuf_ops = {
    .alloc          = mem_dmabuf_alloc,
    .free           = mem_dmabuf_free,
    .map            = mem_dmabuf_map,
    .unmap          = mem_dmabuf_unmap,
    .sync_start     = mem_dmabuf_sync_start,
    .sync_start_p   = mem_dmabuf_sync_start_partial,
    .sync_end       = mem_dmabuf_sync_end,
    .sync_end_p     = mem_dmabuf_sync_end_partial,
    .import         = mem_dmabuf_import,
    .import_fd      = mem_dmabuf_import_by_fd,
    .tag_add        = mem_dmabuf_tag_add,
    .tag_remove     = mem_dmabuf_tag_remove,
};
