#include "mem.h"
#include "debug.h"

#if defined(AP_MEM_USE_HEAPS) || defined(AP_MEM_USE_CMA)
extern const ap_mem_ops_t mem_dmabuf_ops;
static const ap_mem_ops_t *ap_mem_ops = &mem_dmabuf_ops;
#else
static const ap_mem_ops_t *ap_mem_ops;
#endif

#define OPS_CHECK(_func, _err_ret)      {               \
    if (!ap_mem_ops->_func) {                           \
        MEM_LOGE("Ops '%s' not supported\n", #_func);   \
        return _err_ret;                                \
    }                                                   \
}

AP_DEFINE_LIST_STATIC(g_buf_list);
AP_DEFINE_MUTEX_STATIC(g_buf_lock);

static void _mem_info_add(ap_mem_info_t *info)
{
    ap_mutex_lock(&g_buf_lock);
    ap_list_add_tail(&info->node, &g_buf_list);
    ap_mutex_unlock(&g_buf_lock);
}

static void _mem_info_remove(ap_mem_info_t *info)
{
    ap_mutex_lock(&g_buf_lock);
    ap_list_del(&info->node);
    ap_mutex_unlock(&g_buf_lock);
}

static ap_mem_info_t *_mem_info_get(uint64_t share_hd)
{
    ap_mem_info_t *cur, *info = NULL;

    ap_mutex_lock(&g_buf_lock);
    ap_list_for_each_entry(cur, &g_buf_list, node) {
        if (cur->share_hd == share_hd) {
            info = cur;
            break;
        }
    }
    ap_mutex_unlock(&g_buf_lock);

    return info;
}

static ap_mem_info_t *_mem_info_get_by_fd(int buf_fd)
{
    ap_mem_info_t *cur, *info = NULL;

    ap_mutex_lock(&g_buf_lock);
    ap_list_for_each_entry(cur, &g_buf_list, node) {
        if (cur->buf_fd == buf_fd) {
            info = cur;
            break;
        }
    }
    ap_mutex_unlock(&g_buf_lock);

    return info;
}

static int _mem_info_ref(ap_mem_info_t *info)
{
    int ret;

    ap_mutex_lock(&info->lock);
    if (info->ref_cnt == 0)
        _mem_info_add(info);

    ret = ++info->ref_cnt;
    ap_mutex_unlock(&info->lock);

    return ret;
}

static int _mem_info_unref(ap_mem_info_t *info)
{
    int ret;

    ap_mutex_lock(&info->lock);
    ret = --info->ref_cnt;

    if (info->ref_cnt == 0)
        _mem_info_remove(info);

    ap_mutex_unlock(&info->lock);

    return ret;
}

static void _mem_info_destory(ap_mem_info_t *info)
{
    ap_mutex_deinit(&info->lock);
    ap_free(info);
}

static ap_mem_info_t *_mem_info_create()
{
    ap_mem_info_t *info = NULL;

    info = ap_zalloc(sizeof(*info));
    if (!info) {
        MEM_LOGE("Alloc memory handle failed\n");
        return NULL;
    }

    ap_mutex_init(&info->lock);
    ap_list_init(&info->node);
    info->ref_cnt = 0;

    return info;
}

static ap_res_t _mem_info_free(ap_mem_info_t *info)
{
    if (_mem_info_unref(info) != 0)
        return 0;

    OPS_CHECK(free, -AP_EFAULT);
    ap_mem_ops->free(info);

    _mem_info_destory(info);

    return 0;
}

static ap_mem_info_t *_mem_info_alloc(ap_mem_alloc_attr_t *attr)
{
    ap_mem_info_t *info = NULL;
    ap_res_t ret = 0;

    OPS_CHECK(alloc, NULL);

    info = _mem_info_create();
    if (!info)
        return NULL;

    ret = ap_mem_ops->alloc(info, attr);
    if (ret) {
        _mem_info_destory(info);
        return NULL;
    }

    _mem_info_ref(info);

    return info;
}

static ap_mem_info_t *_mem_info_import(ap_mem_share_handle_t share_handle)
{
    ap_mem_info_t *info;
    int ret;

    info = _mem_info_get(share_handle);
    if (info)
       goto _done;

    OPS_CHECK(import, NULL);

    info = _mem_info_create();
    if (!info)
        return NULL;

    ret = ap_mem_ops->import(info, share_handle);
    if (ret) {
        _mem_info_destory(info);
        return NULL;
    }

_done:
    _mem_info_ref(info);
    return info;
}

static ap_mem_info_t *_mem_info_import_by_fd(int buf_fd)
{
    ap_mem_info_t *info;
    int ret;

    info = _mem_info_get_by_fd(buf_fd);
    if (info)
       goto _done;

    OPS_CHECK(import_fd, NULL);

    info = _mem_info_create();
    if (!info)
        return NULL;

    ret = ap_mem_ops->import_fd(info, buf_fd);
    if (ret) {
        _mem_info_destory(info);
        return NULL;
    }

_done:
    _mem_info_ref(info);
    return info;
}

ap_res_t ap_hal_mem_free(ap_mem_handle_t handle)
{
    return _mem_info_free(handle);
}

ap_mem_handle_t ap_hal_mem_alloc(ap_mem_alloc_attr_t *attr)
{
    ap_mem_handle_t hdl;
    long delta = 0;

    TAPE_S();

    hdl = _mem_info_alloc(attr);

    TAPE_E();
    if (ap_mem_debug_show_warning() && (delta > MAX_EXEC_TAPE_US)) {
        ap_mem_debug_show_log("Warning: Alloc time too long\n");
        ap_mem_print_stack_trace();
    }
    ap_mem_debug_alloc_log(attr->size, "Alloc: name=%s, size=%d, heap_id=%d hdl %p\n",
                           attr->name, attr->size, attr->heap_id, hdl);
    return hdl;
}

void *ap_hal_mem_map(ap_mem_handle_t handle)
{
    long delta = 0;

    TAPE_S();
    OPS_CHECK(map, NULL);

    handle->vaddr = ap_mem_ops->map(handle);
    TAPE_E();
    if (ap_mem_debug_show_warning() && (delta > MAX_EXEC_TAPE_US)) {
        ap_mem_debug_show_log("Warning: Map time too long\n");
        ap_mem_print_stack_trace();
    }
    ap_mem_debug_map_log(handle->size, "MAP: name=%s, size=%d, vaddr=%p, paddr=0x%llx hdl %p\n",
                         handle->name, handle->size, handle->vaddr, handle->paddr, handle);
    return handle->vaddr;
}

void ap_hal_mem_unmap(ap_mem_handle_t handle)
{
    OPS_CHECK(unmap, );

    ap_mem_ops->unmap(handle);
}

ap_paddr_t ap_hal_mem_get_paddr(ap_mem_handle_t handle)
{
    return handle->paddr;
}

ap_size_t ap_hal_mem_get_size(ap_mem_handle_t handle)
{
    return handle->size;
}

const char *ap_hal_mem_get_name(ap_mem_handle_t handle)
{
    return handle->name;
}

ap_mem_heap_t ap_hal_mem_get_heap(ap_mem_handle_t handle)
{
    return handle->heap_id;
}

ap_res_t ap_hal_mem_sync_start_with_flag(ap_mem_handle_t handle, ap_mem_sync_flag_t flag)
{
    ap_res_t  ret;
    long delta = 0;

    TAPE_S();

    OPS_CHECK(sync_start, -AP_EFAULT);
    ret =  ap_mem_ops->sync_start(handle, flag);
    TAPE_E();
    if (ap_mem_debug_show_warning() && (delta > MAX_EXEC_TAPE_US)) {
        ap_mem_debug_show_log("Warning: Sync Start time too long\n");
        ap_mem_print_stack_trace();
    }
    ap_mem_debug_sync_s_log(handle->size, "Sync start: name=%s, size=%d, vaddr=%p, paddr=0x%llx "
                            "hdl %p flag 0x%x\n", handle->name, handle->size, handle->vaddr,
                            handle->paddr, handle, flag);
    return ret;
}

ap_res_t ap_hal_mem_sync_start_partial(ap_mem_handle_t handle, uint64_t offset,
                                       uint64_t length, ap_mem_sync_flag_t flag)
{
    ap_res_t  ret;
    long delta = 0;

    TAPE_S();

    if (ap_mem_ops->sync_start_p) {
        ret = ap_mem_ops->sync_start_p(handle, offset, length, flag);
        TAPE_E();
        if (ap_mem_debug_show_warning() && (delta > MAX_EXEC_TAPE_US)) {
            ap_mem_debug_show_log("Warning: Sync start partial time too long\n");
            ap_mem_print_stack_trace();
        }
        ap_mem_debug_sync_ps_log(handle->size, "Sync start partial: name=%s, size=%d, vaddr=%p, "
                                 "paddr=0x%llx hdl=%p flag=0x%x offset=0x%llx, len=0x%llx\n",
                                 handle->name, handle->size, handle->vaddr, handle->paddr, handle,
                                 flag, offset, length);
        return ret;
    }

    MEM_LOGI("Partially sync not supported, do whole sync\n");
    return ap_hal_mem_sync_start_with_flag(handle, flag);
}

ap_res_t ap_hal_mem_sync_end_with_flag(ap_mem_handle_t handle, ap_mem_sync_flag_t flag)
{
    ap_res_t  ret;
    long delta = 0;

    TAPE_S();

    OPS_CHECK(sync_end, -AP_EFAULT);

    ret = ap_mem_ops->sync_end(handle, flag);
    TAPE_E();
    if (ap_mem_debug_show_warning() && (delta > MAX_EXEC_TAPE_US)) {
        ap_mem_debug_show_log("Warning: Sync End time too long\n");
        ap_mem_print_stack_trace();
    }
    ap_mem_debug_sync_e_log(handle->size, "Sync end: name=%s, size=%d, vaddr=%p, paddr=0x%llx "
                            "hdl=%p flag=0x%x\n", handle->name, handle->size, handle->vaddr,
                            handle->paddr, handle, flag);
    return ret;
}

ap_res_t ap_hal_mem_sync_end_partial(ap_mem_handle_t handle, uint64_t offset,
                                     uint64_t length, ap_mem_sync_flag_t flag)
{
    ap_res_t  ret;
    long delta = 0;

    TAPE_S();

    if (ap_mem_ops->sync_end_p) {
        ret = ap_mem_ops->sync_end_p(handle, offset, length, flag);
        TAPE_E();
        if (ap_mem_debug_show_warning() && (delta > MAX_EXEC_TAPE_US)) {
            ap_mem_debug_show_log("Warning: Sync end partial time too long\n");
            ap_mem_print_stack_trace();
        }
        ap_mem_debug_sync_pe_log(handle->size, "Sync end partial: name=%s, size=%d, vaddr=%p, "
                                 "paddr=0x%llx hdl=%p flag=0x%x offset=0x%llx, len=0x%llx\n",
                                 handle->name, handle->size, handle->vaddr, handle->paddr, handle,
                                 flag, offset, length);
        return ret;
    }

    MEM_LOGI("Partially sync not supported, do whole sync\n");
    return ap_hal_mem_sync_end_with_flag(handle, flag);
}

int ap_hal_mem_get_fd(ap_mem_handle_t handle)
{
    return handle->buf_fd;
}

ap_mem_share_handle_t ap_hal_mem_export(ap_mem_handle_t handle)
{
    return handle->share_hd;
}

ap_mem_handle_t ap_hal_mem_import(ap_mem_share_handle_t share_handle)
{
    return _mem_info_import(share_handle);
}

ap_mem_handle_t ap_hal_mem_import_by_fd(int fd)
{
    return _mem_info_import_by_fd(fd);
}

ap_res_t ap_hal_mem_tag_add(ap_mem_handle_t handle, const char *tag)
{
    OPS_CHECK(tag_add, -AP_EFAULT);

    return ap_mem_ops->tag_add(handle, tag);
}

ap_res_t ap_hal_mem_tag_remove(ap_mem_handle_t handle, const char *tag)
{
    OPS_CHECK(tag_remove, -AP_EFAULT);

    return ap_mem_ops->tag_remove(handle, tag);
}
