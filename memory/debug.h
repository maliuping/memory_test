#ifndef __AP_MEM_DEBUG_H__
#define __AP_MEM_DEBUG_H__

#include <stdio.h>
#include <stdlib.h>
#include <stdarg.h>
#include <fcntl.h>
#include <unistd.h>
#include <time.h>
#include <sys/file.h>
#include <sys/types.h>
#include <string.h>
#include <execinfo.h>


#define SHM_FILE_NAME "/tmp/ap_mem_log"

/* tobe configured */
#define MAX_EXEC_TIME_US (1000)

enum ap_mem_dbg_type {
    AP_MEM_DEBUG_ALLOC = 0,
    AP_MEM_DEBUG_MAP   = 1,
    AP_MEM_DEBUG_SYNC_S  = 2,
    AP_MEM_DEBUG_SYNC_PS = 3,
    AP_MEM_DEBUG_SYNC_E  = 4,
    AP_MEM_DEBUG_SYNC_PE  = 5,
    AP_MEM_DEBUG_ALL,
};

enum {
    CFG_EQ = 1,
    CFG_LT = 2,
    CFG_GT = 4,
};

struct ap_mem_debug_thresh {
    int configured;
    int thresh_EQ; /* equal to thresh */
    int thresh_LT; /* less than thresh */
    int thresh_GT; /* greater than thresh */
};

struct ap_mem_debug_para {
    int show_warning;
    struct ap_mem_debug_thresh thresh[AP_MEM_DEBUG_ALL];
};

typedef struct ap_mem_debug_ctrl {
    struct ap_mem_debug_para param;
    int fd;

} ap_mem_dbg_ctrl_t;


#define TU 1000000L

#if defined(AP_MEM_DEBUG)
int ap_mem_debug_show_warning(void);
int ap_mem_debug_log(int log, const char *fmt, ...);
int ap_mem_debug_cmp(int size, enum ap_mem_dbg_type type);
char* ap_mem_get_proc_comm(pid_t pid, char *name, int namelen);
void ap_mem_print_stack_trace(void);
#define TIME_S()  struct timespec ts, te; clock_gettime(CLOCK_MONOTONIC, &ts); (void)te;
#define TIME_D(s, e) (((e).tv_sec - (s).tv_sec) * TU + (e).tv_nsec / 1000L - (s).tv_nsec / 1000L)
#define TIME_E()  clock_gettime(CLOCK_MONOTONIC, &te); delta = TIME_D(ts,te);

#define _ap_mem_debug_log_ext(c, fmt, ...)  do {\
        char name[32]; \
        ap_mem_debug_log(c, "[%s:%d][ts:%lld.%lld][timecost:%ldus] "fmt, \
                         ap_mem_get_proc_comm(gettid(), &name[0], 32), \
                         gettid(), ts.tv_sec, ts.tv_nsec, delta, ##__VA_ARGS__); \
} while (0)

#define ap_mem_debug_show_log(fmt, ...) _ap_mem_debug_log_ext(1, fmt, ##__VA_ARGS__)

#define ap_mem_debug_alloc_log(cmp, fmt, ...)  do {\
        _ap_mem_debug_log_ext(ap_mem_debug_cmp(cmp, AP_MEM_DEBUG_ALLOC), fmt, ##__VA_ARGS__); \
} while (0)

#define ap_mem_debug_map_log(cmp, fmt, ...) do {\
        _ap_mem_debug_log_ext(ap_mem_debug_cmp(cmp, AP_MEM_DEBUG_MAP), fmt, ##__VA_ARGS__); \
} while (0)

#define ap_mem_debug_sync_s_log(cmp, fmt, ...) do {\
        _ap_mem_debug_log_ext(ap_mem_debug_cmp(cmp, AP_MEM_DEBUG_SYNC_S), fmt, ##__VA_ARGS__); \
} while (0)

#define ap_mem_debug_sync_e_log(cmp, fmt, ...) do {\
        _ap_mem_debug_log_ext(ap_mem_debug_cmp(cmp, AP_MEM_DEBUG_SYNC_E), fmt, ##__VA_ARGS__); \
} while (0)

#define ap_mem_debug_sync_ps_log(cmp, fmt, ...) do {\
        _ap_mem_debug_log_ext(ap_mem_debug_cmp(cmp, AP_MEM_DEBUG_SYNC_PS), fmt, ##__VA_ARGS__); \
} while (0)

#define ap_mem_debug_sync_pe_log(cmp, fmt, ...) do {\
        _ap_mem_debug_log_ext(ap_mem_debug_cmp(cmp, AP_MEM_DEBUG_SYNC_PE), fmt, ##__VA_ARGS__); \
} while (0)

#else

#define ap_mem_debug_show_log(fmt, ...)
#define ap_mem_debug_alloc_log(cmp, fmt, ...)
#define ap_mem_debug_map_log(cmp, fmt, ...)
#define ap_mem_debug_sync_s_log(cmp, fmt, ...)
#define ap_mem_debug_sync_e_log(cmp, fmt, ...)
#define ap_mem_debug_sync_ps_log(cmp, fmt, ...)
#define ap_mem_debug_sync_pe_log(cmp, fmt, ...)

#define TIME_S()
#define TIME_D(s, e)
#define TIME_E()

int ap_mem_debug_show_warning(void)
{
    return 0;
}

static inline void ap_mem_print_stack_trace(void)
{
    return;
}
#endif

#endif /* __AP_MEM_DEBUG_H__ */
