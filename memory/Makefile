ifeq ($(BUILD_AP_HAL_MEM), y)

LOCAL_PATH    := $(call my-dir)

######## build libaphal_mem.so ########
include $(CLEAR_VARS)

LOCAL_TARGET  := libaphal_mem.so

LOCAL_SRCS    := $(LOCAL_PATH)/mem.c

LOCAL_CFLAGS  := $(AP_HAL_CFLAGS)

ifeq ($(AP_MEM_USE_HEAPS), y)
LOCAL_SRCS    += $(LOCAL_PATH)/mem_dmabuf.c
LOCAL_CFLAGS  += -DAP_MEM_USE_HEAPS=1
else ifeq ($(AP_MEM_USE_CMA), y)
LOCAL_SRCS    += $(LOCAL_PATH)/mem_dmabuf.c
LOCAL_CFLAGS  += -DAP_MEM_USE_CMA=1
endif

ifeq ($(AP_MEM_DEBUG), y)
LOCAL_SRCS    += $(LOCAL_PATH)/debug.c
LOCAL_CFLAGS  += -DAP_MEM_DEBUG=1
endif


LOCAL_LIBS    := libaposal.so

LOCAL_SO_NAME := $(LOCAL_TARGET)

LOCAL_EXPORT_HEADER := $(LOCAL_PATH)/../include

include $(BUILD_APP)

.PHONY: $(LOCAL_TARGET)

$(LOCAL_TARGET): $(LOCAL_MODULE)
	@mkdir -p $(SYSTEM_OUT_DIR)/lib
	@cp -dpRf $< $(SYSTEM_OUT_DIR)/lib
	@echo "Build $@ Done."

######## done libaphal_mem.so ########

ifeq ($(BUILD_AP_HAL_MEM_TEST), y)
######## build mem_test ########
include $(CLEAR_VARS)

LOCAL_TARGET  := mem_test

LOCAL_SRCS    := $(LOCAL_PATH)/mem_test.c

LOCAL_CFLAGS  := $(AP_HAL_CFLAGS)

LOCAL_LIBS    := libaphal_mem.so \
		 libaposal.so


include $(BUILD_APP)

.PHONY: $(LOCAL_TARGET)

$(LOCAL_TARGET): $(LOCAL_MODULE)
	@mkdir -p $(SYSTEM_OUT_DIR)/bin
	@cp -dpRf $< $(SYSTEM_OUT_DIR)/bin
	@echo "Build $@ Done."

$(call add-target-into-build, $(LOCAL_TARGET))
######## done mem_test ########
endif

endif
