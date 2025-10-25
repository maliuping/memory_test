#ifndef __AP_HAL_MEM_H__
#define __AP_HAL_MEM_H__

#ifdef __cplusplus
extern "C" {
#endif

#include <ap_osal.h>

typedef struct ap_mem_info      *ap_mem_handle_t;
typedef uint64_t                ap_mem_share_handle_t;

typedef enum ap_mem_heap {
    AP_MEM_HEAP_GENERIC = 0,
    AP_MEM_HEAP_MEDIA,  /* common media buffer outside the cam/video/gfx/display */
    AP_MEM_HEAP_CAMERA,
    AP_MEM_HEAP_VIDEO,
    AP_MEM_HEAP_GRAPHIC,
    AP_MEM_HEAP_DISPLAY,
    AP_MEM_HEAP_AI,
    AP_MEM_HEAP_SHM,
    AP_MEM_HEAP_MAX,
    AP_MEM_HEAP_INVALID,
} ap_mem_heap_t;

#define AP_MEM_FLAG_NOCACHE         0x1
typedef struct ap_mem_alloc_attr {
    const char      *name;
    ap_size_t       size;
    ap_mem_heap_t   heap_id;
    uint32_t        flags;
} ap_mem_alloc_attr_t;

typedef uint32_t                ap_mem_sync_flag_t;
#define AP_MEM_SYNC_READ        ((ap_mem_sync_flag_t)0x1)
#define AP_MEM_SYNC_WRITE       ((ap_mem_sync_flag_t)0x2)
#define AP_MEM_SYNC_RW          (AP_MEM_SYNC_READ | AP_MEM_SYNC_WRITE)

/**
 * ap_hal_mem_alloc - allocate a physically continuous memory
 * @attr:   [in]    memory allocate attribute
 *
 * This function helps to allocate a physically continuous memory.
 *
 * Returns:
 * Success: a valid memory handle
 * Failure: NULL
 */
ap_mem_handle_t ap_hal_mem_alloc(ap_mem_alloc_attr_t *attr);

/**
 * ap_hal_mem_free - free the allocated memory
 * @handle: [in]    memory handle
 *
 * This function helps to free the allocated memory.
 *
 * Returns:
 * Success: AP_SUCCESS
 * Failure: a negative error code
 */
ap_res_t ap_hal_mem_free(ap_mem_handle_t handle);

/**
 * ap_hal_mem_map - map the virtual address of the memory
 * @handle: [in]    memory handle
 *
 * This function helps to map the virtual address of the memory.
 *
 * Returns:
 * Success: a pointer to the virtual address
 * Failure: NULL
 */
void *ap_hal_mem_map(ap_mem_handle_t handle);

/**
 * ap_hal_mem_ummap - ummap the virtual address of the memory
 * @handle: [in]    memory handle
 *
 * This function helps to ummap the virtual address of the memory.
 */
void ap_hal_mem_unmap(ap_mem_handle_t handle);

/**
 * ap_hal_mem_get_paddr - get the physical address of the memory
 * @handle: [in]    memory handle
 *
 * This function helps to get the physical address of the memory.
 *
 * Returns:
 * Success: a valid physical address
 * Failure: 0
 */
ap_paddr_t ap_hal_mem_get_paddr(ap_mem_handle_t handle);

/**
 * ap_hal_mem_get_size - get the size of the memory
 * @handle: [in]    memory handle
 *
 * This function helps to get the size of the memory.
 *
 * Returns:
 * Success: a positive size value
 * Failure: 0
 */
ap_size_t ap_hal_mem_get_size(ap_mem_handle_t handle);

/**
 * ap_hal_mem_get_name - get the name of the memory
 * @handle: [in]    memory handle
 *
 * This function helps to get the name of the memory. Useful for
 * the imported memory.
 *
 * Returns:
 * Success: a pointer to the name buffer
 * Failure: NULL
 */
const char *ap_hal_mem_get_name(ap_mem_handle_t handle);

/**
 * ap_hal_mem_get_heap - get the real heap id of the memory
 * @handle: [in]    memory handle
 *
 * This function helps to get the real heap id of the memory.
 *
 * Returns:
 * Success: a valid heap id
 * Failure: AP_MEM_HEAP_INVALID
 */
ap_mem_heap_t ap_hal_mem_get_heap(ap_mem_handle_t handle);

/**
 * ap_hal_mem_sync_start_with_flag - get the CPU access to the memory
 * @handle: [in]    memory handle
 * @flag:   [in]    sync flag
 *
 * This function indicates the begining of the CPU access to the memory.
 * That means the CPU can read/write the data in the memory from now.
 *
 * This function will invalidate the cache to ensure the cache coherency.
 *
 * CAUTION: After the done of CPU read/write, @ap_hal_mem_sync_end must be
 * called to indicate the end of the CPU access.
 *
 * Returns:
 * Success: AP_SUCCESS
 * Failure: a negative error code
 */
ap_res_t ap_hal_mem_sync_start_with_flag(ap_mem_handle_t handle, ap_mem_sync_flag_t flag);

/**
 * ap_hal_mem_sync_start - get the CPU access to the memory with default flag
 * @handle: [in]    memory handle
 *
 * Do sync start with the default flag @AP_MEM_SYNC_READ
 *
 * Returns:
 * Success: AP_SUCCESS
 * Failure: a negative error code
 */
static inline ap_res_t ap_hal_mem_sync_start(ap_mem_handle_t handle)
{
    return ap_hal_mem_sync_start_with_flag(handle, AP_MEM_SYNC_READ);
}

/**
 * ap_hal_mem_sync_start_partial - get the CPU access to the memory partially
 * @handle: [in]    memory handle
 * @offset: [in]    start offset of the memory to sync with
 * @length: [in]    length of the memory to sync with
 * @flag:   [in]    sync flag
 *
 * Do sync start with the partial area
 *
 * Returns:
 * Success: AP_SUCCESS
 * Failure: a negative error code
 */
ap_res_t ap_hal_mem_sync_start_partial(ap_mem_handle_t handle, uint64_t offset,
                                       uint64_t length, ap_mem_sync_flag_t flag);

/**
 * ap_hal_mem_sync_end_with_flag - release the CPU access to the memory
 * @handle: [in]    memory handle
 * @flag:   [in]    sync flag
 *
 * This function indicates the end of the CPU access to the memory.
 * That means the devices can operate the memory from now.
 *
 * This function will flush data from the cache to memory.
 *
 * CAUTION: This function must be call in pairs with @ap_hal_mem_sync_start_flag
 *
 * Returns:
 * Success: AP_SUCCESS
 * Failure: a negative error code
 */
ap_res_t ap_hal_mem_sync_end_with_flag(ap_mem_handle_t handle, ap_mem_sync_flag_t flag);

/**
 * ap_hal_mem_sync_end - release the CPU access to the memory with default flag
 * @handle: [in]    memory handle
 *
 * Do sync end with the default flag @AP_MEM_SYNC_WRITE
 *
 * CAUTION: This function must be call in pairs with @ap_hal_mem_sync_start
 *
 * Returns:
 * Success: AP_SUCCESS
 * Failure: a negative error code
 */
static inline ap_res_t ap_hal_mem_sync_end(ap_mem_handle_t handle)
{
    return ap_hal_mem_sync_end_with_flag(handle, AP_MEM_SYNC_WRITE);
}

/**
 * ap_hal_mem_sync_end_partial - release the CPU access to the memory partially
 * @handle: [in]    memory handle
 * @offset: [in]    start offset of the memory to sync with
 * @length: [in]    length of the memory to sync with
 * @flag:   [in]    sync flag
 *
 * Do sync end with the partial area
 *
 * Returns:
 * Success: AP_SUCCESS
 * Failure: a negative error code
 */
ap_res_t ap_hal_mem_sync_end_partial(ap_mem_handle_t handle, uint64_t offset,
                                     uint64_t length, ap_mem_sync_flag_t flag);

/**
 * ap_hal_mem_get_fd - get the fd of the memory
 * @handle: [in]    memory handle
 *
 * This function helps to get the fd of the memory.
 *
 * CAUTION: This function is only valid for ION or DMA-BUF backend.
 *
 * Returns:
 * Success: an associated 'fd'
 * Failure: a negative error code
 */
int ap_hal_mem_get_fd(ap_mem_handle_t handle);

/**
 * ap_hal_mem_export - get the share handle of the memory
 * @handle: [in]    memory handle
 *
 * This function helps to export a share handle which can be transfered
 * to an other process. The process that receives the share handle can
 * import its own memory handle by @ap_hal_mem_import.
 *
 * Returns:
 * Success: a positive handle number
 * Failure: 0
 */
ap_mem_share_handle_t ap_hal_mem_export(ap_mem_handle_t handle);

/**
 * ap_hal_mem_import - get the local memory handle by share handle
 * @share_handle:   [in]    shared memory handle
 *
 * This function helps to get a local memory handle by the share handle
 * received from other process or thread which returns by
 * @ap_hal_mem_export.
 *
 * CAUTION: while users no need to use the memory, the function
 * @ap_hal_mem_free should also be called to free the handle.
 *
 * Returns:
 * Success: a valid memory handle
 * Failure: NULL
 */
ap_mem_handle_t ap_hal_mem_import(ap_mem_share_handle_t share_handle);

/**
 * ap_hal_mem_import_by_fd - get the local memory handle by memory fd
 * @fd:     [in]    memory fd
 *
 * This function helps to get a local memory handle by the memory fd
 * received from other process or thread which returns by
 * @ap_hal_mem_get_fd. And while users no need to use the memory, the
 * function @ap_hal_mem_free should also be called to free the handle.
 *
 * CAUTION: This function is only valid for ION or DMA-BUF backend.
 *
 * Returns:
 * Success: a valid memory handle
 * Failure: NULL
 */
ap_mem_handle_t ap_hal_mem_import_by_fd(int fd);

/**
 * ap_hal_mem_tag_add - add a tag to the memory
 * @handle: [in]    memory handle
 * @tag:    [in]    tag name
 *
 * This function is a debug function which helps to add a debug tag
 * to mark who is using the memory now.
 *
 * Returns:
 * Success: AP_SUCCESS
 * Failure: a negative error code
 */
ap_res_t ap_hal_mem_tag_add(ap_mem_handle_t handle, const char *tag);

/**
 * ap_hal_mem_tag_remove - remove a tag of the memory
 * @handle: [in]    memory handle
 * @tag:    [in]    tag name
 *
 * This function is a debug function which helps to remove a debug tag
 * of the memory.
 *
 * Returns:
 * Success: AP_SUCCESS
 * Failure: a negative error code
 */
ap_res_t ap_hal_mem_tag_remove(ap_mem_handle_t handle, const char *tag);

#ifdef __cplusplus
}
#endif

#endif /* __AP_HAL_MEM_H__ */
