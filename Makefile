AP_HAL_INC_PATH := $(call my-dir)/include
AP_OSAL_INC_PATH := $(call my-dir)/../../osal/include/

AP_HAL_CFLAGS   := -I$(AP_HAL_INC_PATH) \
		   -I$(AP_OSAL_INC_PATH)
AP_HAL_CFLAGS   += -Wall -Werror

include $(call all-subdir-makefiles)
