#include "debug.h"

static ap_mem_dbg_ctrl_t g_dbg_ctrl = {0};
static const char *g_tags[AP_MEM_DEBUG_ALL] = {
    "AP_MEM_DEBUG_ALLOC",
    "AP_MEM_DEBUG_MAP",
    "AP_MEM_DEBUG_SYNC_S",
    "AP_MEM_DEBUG_SYNC_PS",
    "AP_MEM_DEBUG_SYNC_E",
    "AP_MEM_DEBUG_SYNC_PE",
};


char *ap_mem_get_proc_comm(pid_t pid, char *name, int namelen)
{
    char path[128];
    int fd;
    int n;

    memset(name, 0 , namelen);

    snprintf(path, 128, "/proc/%d/comm", pid);
    fd = open(path, O_RDONLY);
    if (fd < 0) {
        perror("open proc fail");
        return NULL;
    }
    n = read(fd, name, namelen-1);
    if (n <= 0) {
        perror("read proc fail");
        close(fd);
        return NULL;
    }
    name[n-1] = 0;
    close(fd);

    return name;
}

static int _ap_mem_debug_get_param(struct ap_mem_debug_para *para, enum ap_mem_dbg_type type)
{
    char *var;
    char env_name[64];

    if (type >= AP_MEM_DEBUG_ALL)
        return -1;

    if (para->thresh[type].configured)
        return 0;
    var = getenv("AP_MEM_DEBUG_SHOW_WARNING");
    if (var) {
        para->show_warning = atoi(var);
    } else {
        para->show_warning = 0;
    }

    memset(env_name, 0, sizeof(env_name));
    snprintf(env_name, sizeof(env_name), "%s_EQ", g_tags[type]);
    var = getenv(env_name);
    if (var) {
        para->thresh[type].thresh_EQ = atoi(var);
        para->thresh[type].configured = CFG_EQ;
    } else {
        para->thresh[type].thresh_EQ = 0;
        memset(env_name, 0, sizeof(env_name));
        snprintf(env_name, sizeof(env_name), "%s_LT", g_tags[type]);
        var = getenv(env_name);
        if (var) {
            para->thresh[type].thresh_LT = atoi(var);
            para->thresh[type].configured = CFG_LT;
        } else {
            para->thresh[type].thresh_LT = 0;
            memset(env_name, 0, sizeof(env_name));
            snprintf(env_name, sizeof(env_name), "%s_GT", g_tags[type]);
            var = getenv(env_name);
            if (var) {
                para->thresh[type].thresh_GT = atoi(var);
                para->thresh[type].configured = CFG_GT;
            } else {
                para->thresh[type].thresh_GT = 0;
                para->thresh[type].configured = 0;
            }
        }
    }
    return 0;
}

static inline int _ap_mem_debug_ctrl_init(ap_mem_dbg_ctrl_t *ctrl)
{
    int fd = -1;

    fd = open(SHM_FILE_NAME, O_CREAT | O_RDWR | O_APPEND, 0666);
    if (fd < 0) {
        perror("shm_open fail");
        return -1;
    }

    ctrl->fd = fd;
    return 0;
}

int ap_mem_debug_get_ctrl(ap_mem_dbg_ctrl_t *ctrl)
{
    int ret = 0;

    if (!ctrl->fd) {
        ret = _ap_mem_debug_ctrl_init(ctrl);
        if (ret < 0) {
            ctrl->fd = 0;
            perror("get shm file fail");
            return ret;
        }
    }
    return 0;
}
int ap_mem_debug_cmp(int size, enum ap_mem_dbg_type type)
{
    ap_mem_dbg_ctrl_t *ctrl = &g_dbg_ctrl;
    int ret = 0;

    if (type >= AP_MEM_DEBUG_ALL)
        return 0;

    ret = _ap_mem_debug_get_param(&ctrl->param, type);
    if (ret < 0) {
        perror("get param fail");
        return ret;
    }

    if (!ctrl->param.thresh[type].configured)
        return 0;
    switch (ctrl->param.thresh[type].configured) {
    case CFG_EQ:
        if (size == ctrl->param.thresh[type].thresh_EQ)
            return 1;
        break;
    case CFG_LT:
        if (size < ctrl->param.thresh[type].thresh_LT)
            return 1;
        break;
    case CFG_GT:
        if (size > ctrl->param.thresh[type].thresh_GT)
            return 1;
        break;
    }
    return 0;
}

int ap_mem_debug_log(int log, const char *fmt, ...)
{
    ap_mem_dbg_ctrl_t *ctrl = &g_dbg_ctrl;
    int ret = 0;
    int n = 0;
    va_list args;

    ret = ap_mem_debug_get_ctrl(ctrl);
    if (ret) {
        return 0;
    }

    if (!log)
        return 0;

    va_start(args, fmt);
    flock(ctrl->fd, LOCK_EX);
    n = vdprintf(ctrl->fd, fmt, args);
    flock(ctrl->fd, LOCK_UN);
    va_end(args);
    if (n < 0) {
        perror("file write fail");
        return -1;
    }
    return n;
}

int ap_mem_debug_show_warning(void)
{
    return g_dbg_ctrl.param.show_warning;
}

#define MAX_TRACE_DEPTH 15
void ap_mem_print_stack_trace(void) {
    void *buffer[MAX_TRACE_DEPTH];
    int n = backtrace(buffer, MAX_TRACE_DEPTH);
    char **symbols = backtrace_symbols(buffer, n);

    if (symbols == NULL) {
        ap_mem_debug_log(1, "no backtrace_symbols");
        return;
    }

    for (int i = 0; i < n; i++) {
        ap_mem_debug_log(1, "%s\n", symbols[i]);
    }

    free(symbols);
}
