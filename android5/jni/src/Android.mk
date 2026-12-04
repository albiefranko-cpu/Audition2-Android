# A2O engine -> libmain.so for the Galaxy A5 (modern SDL2 Gradle build).
# The CI copies the engine's src/*.c/*.h next to this file before building.
LOCAL_PATH := $(call my-dir)
include $(CLEAR_VARS)
LOCAL_MODULE := main
SDL_PATH := ../SDL
LOCAL_C_INCLUDES := $(LOCAL_PATH)/$(SDL_PATH)/include $(LOCAL_PATH)
LOCAL_SRC_FILES  := a2v.c gles_compat.c stb_vorbis_impl.c
# A5 is far stronger than the Mini: software DXT decode (its GPU has no S3TC) + decimation for
# battery, but a larger 256px texture cap for its sharper screen.
LOCAL_CFLAGS := -DA2_GLES -DA2_ANDROID -DA2_LOWSPEC -DLOWSPEC_CAP=256 -O2
LOCAL_SHARED_LIBRARIES := SDL2
LOCAL_LDLIBS := -lGLESv2 -llog -landroid
include $(BUILD_SHARED_LIBRARY)
