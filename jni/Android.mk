LOCAL_PATH := $(call my-dir)

include $(CLEAR_VARS)
LOCAL_MODULE     := Crop169
LOCAL_SRC_FILES  := main.cpp $(patsubst $(LOCAL_PATH)/%,%,$(wildcard $(LOCAL_PATH)/mod/*.cpp))
LOCAL_C_INCLUDES := $(LOCAL_PATH)
LOCAL_CPPFLAGS   := -std=c++17 -O2
LOCAL_LDLIBS     := -llog -lGLESv2
include $(BUILD_SHARED_LIBRARY)
