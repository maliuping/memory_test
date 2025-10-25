ifeq ($(BUILD_AP_HAL_FB), y)

LOCAL_PATH    := $(call my-dir)

######## build libaphal_fb.so ########
include $(CLEAR_VARS)

LOCAL_TARGET  := libaphal_fb.so

LOCAL_SRCS    := $(LOCAL_PATH)/frame_buffer.c

LOCAL_CFLAGS  := $(AP_HAL_CFLAGS)

LOCAL_LIBS    := libaphal_mem.so \
		 libaposal.so

LOCAL_SO_NAME := $(LOCAL_TARGET)

include $(BUILD_APP)

.PHONY: $(LOCAL_TARGET)

$(LOCAL_TARGET): $(LOCAL_MODULE)
	@mkdir -p $(SYSTEM_OUT_DIR)/lib
	@cp -dpRf $< $(SYSTEM_OUT_DIR)/lib
	@echo "Build $@ Done."

######## done libaphal_fb.so ########

ifeq ($(BUILD_AP_HAL_FB_TEST), y)
######## build fb_test ########
include $(CLEAR_VARS)

LOCAL_TARGET  := fb_test

LOCAL_SRCS    := $(LOCAL_PATH)/fb_test.c

LOCAL_CFLAGS  := $(AP_HAL_CFLAGS)

LOCAL_LIBS    := libaphal_fb.so \
		 libaphal_mem.so \
		 libaposal.so


include $(BUILD_APP)

.PHONY: $(LOCAL_TARGET)

$(LOCAL_TARGET): $(LOCAL_MODULE)
	@mkdir -p $(SYSTEM_OUT_DIR)/bin
	@cp -dpRf $< $(SYSTEM_OUT_DIR)/bin
	@echo "Build $@ Done."

$(call add-target-into-build, $(LOCAL_TARGET))
######## done fb_test ########
endif

endif
