#ifndef __AP_MEM_PRIV_H__
#define __AP_MEM_PRIV_H__

#include <stdint.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <errno.h>
#include <pthread.h>
#include <ap_hal_mem.h>

#define MEM_TRACE(...)          printf("%s[%d]\n", __func__, __LINE__)
#define MEM_LOGD(_fmt, ...)     /* Nothing */
#define MEM_LOGI(_fmt, ...)     printf(_fmt, ## __VA_ARGS__)
#define MEM_LOGW(_fmt, ...)     printf("WARNING: "_fmt, ## __VA_ARGS__)
#define MEM_LOGE(_fmt, ...)     fprintf(stderr, "ERROR: "_fmt, ## __VA_ARGS__)

#define AP_MEM_NAME_LEN         32

typedef struct ap_mem_info {
    ap_list_head_t  node;
    char            name[AP_MEM_NAME_LEN];
    void            *vaddr;
    ap_paddr_t      paddr;
    ap_size_t       size;
    ap_mem_heap_t   heap_id;
    uint32_t        flags;

    int             buf_fd;
    uint64_t        share_hd;

    int             ref_cnt;
    ap_mutex_t      lock;

    void            *priv;
} ap_mem_info_t;

typedef struct ap_mem_ops {
    ap_res_t (*alloc)(ap_mem_handle_t handle, ap_mem_alloc_attr_t *attr);
    ap_res_t (*free)(ap_mem_handle_t handle);

    void *(*map)(ap_mem_handle_t handle);
    void (*unmap)(ap_mem_handle_t handle);

    ap_res_t (*sync_start)(ap_mem_handle_t handle, ap_mem_sync_flag_t flag);
    ap_res_t (*sync_start_p)(ap_mem_handle_t handle, uint64_t offset,
                             uint64_t length, ap_mem_sync_flag_t flag);
    ap_res_t (*sync_end)(ap_mem_handle_t handle, ap_mem_sync_flag_t flag);
    ap_res_t (*sync_end_p)(ap_mem_handle_t handle, uint64_t offset,
                           uint64_t length, ap_mem_sync_flag_t flag);

    ap_res_t (*import)(ap_mem_handle_t handle, ap_mem_share_handle_t share_handle);
    ap_res_t (*import_fd)(ap_mem_handle_t handle, int fd);

    ap_res_t (*tag_add)(ap_mem_handle_t handle, const char *tag);
    ap_res_t (*tag_remove)(ap_mem_handle_t handle, const char *tag);
} ap_mem_ops_t;

#endif /* __AP_MEM_PRIV_H__ */
