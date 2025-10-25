#ifndef __AP_HAL_FB_H__
#define __AP_HAL_FB_H__

#ifdef __cplusplus
extern "C" {
#endif

#include "ap_hal_mem.h"
#include "ap_hal_pixfmt.h"

/**
 * struct ap_frame_info - frame infomation
 * @width:      frame width
 * @height:     frame height
 * @format:     frame pixel format
 *
 * This structure is describing a frame basic information.
 */
typedef struct ap_frame_info {
    uint32_t            width;
    uint32_t            height;
    ap_pixel_format_t   format;
} ap_frame_info_t;

/**
 * struct ap_frame_plane - frame plane description
 * @offset:     plane offset relative to frame start address
 * @header:     [optional] header size of tile format, keep 0 for normal format
 * @size:       normal frame size or tile payload size
 * @width:      real pixel width of this plane
 * @height:     real pixel height of this plane
 * @hstride:    valid for normal format, real bytes of a line after aligning
 * @vstride:    valid for normal format, real lines of this plane after aligning
 * @tile_size:  valid for tile format, the size of a tile after aligning
 * @n_tile_h:   valid for tile format, the tile num in horizontal
 * @n_tile_v:   valid for tile format, the tile num in vertical
 * @mem_handle: the plane private memory handle, only valid while the flag
 *              @AP_FB_FL_PLANE_SPLIT has been setted
 * @crc[4]:     the 128bit frame CRC, LSB, for debug used
 *
 * This structure is describing the common plane info of a frame.
 */
typedef struct ap_frame_plane {
    uint32_t        offset;
    uint32_t        header;
    uint32_t        size;
    uint32_t        width;
    uint32_t        height;
    union {
        struct {
            uint32_t    hstride;
            uint32_t    vstride;
        };
        struct {
            uint32_t    tile_size;
            uint16_t    n_tile_h;
            uint16_t    n_tile_v;
        };
    };
    ap_mem_handle_t mem_handle;
    uint32_t        crc[4];
} ap_frame_plane_t;

typedef uint32_t    ap_fb_flag_t;
/* the memory of the FB is non-continous, each plane has their own memory */
#define AP_FB_FL_PLANE_SPLIT        ((ap_fb_flag_t)(1 << 0))
/* let the plane size be page aligned */
#define AP_FB_FL_PLANE_PAGE_ALIGN   ((ap_fb_flag_t)(2 << 0))

#define AP_FB_NAME_LEN              32
/**
 * struct ap_frame_buffer - frame buffer description
 * @name:       frame buffer name
 * @flag:       frame buffer desc flag
 * @info:       frame basic information
 * @nplanes:    number of the frame planes
 * @planes:     description of the planes
 * @time_stamp: [optional] time stamp when the frame received or generated
 * @frame_id:   [optional] index of the frame
 * @mem_handle: memory handle of the frame buffer
 *
 * This structure is describing a frame buffer.
 */
typedef struct ap_frame_buffer {
    char                name[AP_FB_NAME_LEN];
    ap_fb_flag_t        flag;
    ap_frame_info_t     info;
    uint32_t            nplanes;
    ap_frame_plane_t    planes[AP_PIX_FMT_MAX_PLANES];
    uint64_t            time_stamp;
    uint32_t            frame_id;
    ap_mem_handle_t     mem_handle;
} ap_fb_t, *ap_fb_handle_t;

#define AP_FB_ALIGN_DEFAULT     (0)
#define AP_FB_ALIGN_NO_HEADER   (-1)

/**
 * struct ap_fb_normal_attr - frame buffer normal format attribute
 * @hsize_align:    alignment of hsize in bytes, set 0 to use default
 * @vsize_align:    alignment of vsize in lines, set 0 to use default (1)
 *
 * This structure is describing the attribute of a frame without compression
 */
typedef struct ap_fb_normal_attr {
    int16_t     hsize_align;
    int16_t     vsize_align;
} ap_fb_normal_attr_t;

/**
 * struct ap_fb_tile_attr - frame buffer tile format attribute
 * @header_align:   alignment of header size in bytes, set 0 to use default, set
 *                  negative means no header or no need to alloc memory for header
 * @tile_align:     alignment of tile size in bytes, set 0 to use default
 *
 * This structure is describing the attribute of a frame with compression
 */
typedef struct ap_fb_tile_attr {
    int16_t     header_align;
    int16_t     tile_align;
} ap_fb_tile_attr_t;

/**
 * struct ap_fb_strm_attr - frame buffer stream format attribute
 * @compress_ratio: the compress rate of the stream, to help calculate the stream
 *                  size, set 0 to use the default frame size
 *
 * This structure is describing the attribute of a frame with stream type
 */
typedef struct ap_fb_strm_attr {
    int16_t     compress_ratio;
} ap_fb_strm_attr_t;

/**
 * struct frame_buffer_attr - frame buffer attribute
 * @name:       frame buffer name
 * @flag:       frame buffer desc flag
 * @buf_num:    number of buffers need to be allocated
 * @heap_id:    heap_id of the frame buffer memory region
 * @norm:       frame buffer normal format attribute
 * @tile:       frame buffer tile format attribute
 *
 * This structure is describing the attribute of a frame buffer
 */
typedef struct ap_frame_buffer_attr {
    const char              *name;
    ap_fb_flag_t            flag;
    uint32_t                buf_num;
    ap_mem_heap_t           heap_id;
    union {
        ap_fb_normal_attr_t norm;
        ap_fb_tile_attr_t   tile;
        ap_fb_strm_attr_t   strm;
    };
} ap_fb_attr_t;

#define AP_FB_DEF_ATTR      NULL

/**
 * ap_hal_fb_alloc() - alloc a frame buffer
 * @fi:     [in]    basic information of the frame
 * @attr:   [in]    frame buffer attribute
 *
 * This function helps to alloc a frame buffer.
 *
 * Returns:
 * Success: a valid frame buffer handle
 * Failure: NULL
 */
ap_fb_handle_t ap_hal_fb_alloc(ap_frame_info_t *fi, ap_fb_attr_t *attr);

/**
 * ap_hal_fb_palloc() - alloc a frame buffer with mutiple frame infos
 * @fi:     [in]    basic frame info array
 * @nfi:    [in]    number of frame infos
 * @attr:   [in]    frame buffer attribute
 *
 * This function is used to alloc a frame buffer with mutiple frame infos.
 * Each info corresponding one or more planes in the frame buffer.
 * The resolution of the frame buffer is same with the first valid frame info.
 *
 * Returns:
 * Success: a valid frame buffer handle
 * Failure: NULL
 */
ap_fb_handle_t ap_hal_fb_palloc(ap_frame_info_t *fi, uint32_t nfi,
                                ap_fb_attr_t *attr);
/**
 * ap_hal_fb_free() - free a frame buffer
 * @fb:     [in]    the frame buffer handle
 *
 * This function helps to free the frame buffer.
 *
 * Returns:
 * Success: AP_SUCCESS
 * Failure: a negetive error code
 */
ap_res_t ap_hal_fb_free(ap_fb_handle_t fb);

/**
 * ap_hal_fb_fill() - fill the infos of the frame buffer(with out memory alloc)
 * @fb:     [in]    frame buffer to be info-filled
 * @fi:     [in]    basic information of the frame
 * @attr:   [in]    frame buffer attribute
 *
 * This function helps to fill the frame and buffer info.
 * The memory will not be allocated by this API.
 *
 * Returns:
 * Success: the positive fb size
 * Failure: 0 or negative error code
 */
ap_ssize_t ap_hal_fb_fill(ap_fb_t *fb, ap_frame_info_t *fi, ap_fb_attr_t *attr);

/**
 * ap_hal_fb_get_plane_size - get the size of the plane in frame buffer
 * @fb:     [in]    the frame buffer handle
 * @idx:    [in]    the plane index
 *
 * This function helps to get the size of the plane in frame buffer.
 *
 * Note: The size is the frame size, not the real memory size
 *
 * Returns:
 * Success: a positive size value
 * Failure: 0
 */
ap_size_t ap_hal_fb_get_plane_size(ap_fb_handle_t fb, uint32_t idx);

/**
 * ap_hal_fb_get_size - get the size of the frame buffer
 * @fb:     [in]    the frame buffer handle
 *
 * This function helps to get the size of the frame buffer.
 * If the fb contains multiple buffers (with the buf_num > 1 in fb attr),
 * we only return the single buffer size rather than the whole size.
 *
 * Note: The size is the frame size, not the real memory size
 *
 * Returns:
 * Success: a positive size value
 * Failure: 0
 */
ap_size_t ap_hal_fb_get_size(ap_fb_handle_t fb);

/**
 * ap_hal_fb_get_plane_mem_size - get the memory size of the plane in frame buffer
 * @fb:     [in]    the frame buffer handle
 * @idx:    [in]    the plane index
 *
 * This function helps to get the real memory size of the plane in frame buffer.
 *
 * Returns:
 * Success: a positive size value
 * Failure: 0
 */
ap_size_t ap_hal_fb_get_plane_mem_size(ap_fb_handle_t fb, uint32_t idx);

/**
 * ap_hal_fb_get_mem_size - get the memory size of the frame buffer
 * @fb:     [in]    the frame buffer handle
 *
 * This function helps to get the real memory size of the frame buffer.
 * If the fb contains multiple buffers (with the buf_num > 1 in fb attr),
 * we only return the single buffer size rather than the whole size.
 *
 * Returns:
 * Success: a positive size value
 * Failure: 0
 */
ap_size_t ap_hal_fb_get_mem_size(ap_fb_handle_t fb);


#ifdef __cplusplus
}
#endif

#endif /* __AP_HAL_FB_H__ */
