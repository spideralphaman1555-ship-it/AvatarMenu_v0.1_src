LOCAL_PATH := $(call my-dir)
include $(CLEAR_VARS)
LOCAL_MODULE    := AvatarMenu
LOCAL_SRC_FILES := main.cpp
LOCAL_CFLAGS    += -O2 -std=c++17 -fvisibility=hidden -DNDEBUG -I$(LOCAL_PATH)/..
LOCAL_LDLIBS    += -llog -ldl
include $(BUILD_SHARED_LIBRARY)
