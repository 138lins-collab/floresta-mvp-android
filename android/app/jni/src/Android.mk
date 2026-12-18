# O jogo (floresta-mvp-0.23.2/main.cpp e cabecalhos, na raiz do repositorio) vira libmain.so, com o gl4es ligado estaticamente.
LOCAL_PATH := $(call my-dir)

include $(CLEAR_VARS)

LOCAL_MODULE := main

# sdl2shim/SDL2/*.h -> o codigo inclui <SDL2/SDL.h>, mas no Android os cabecalhos do SDL ficam em SDL/include
LOCAL_C_INCLUDES := $(LOCAL_PATH)/sdl2shim $(LOCAL_PATH)/../SDL/include $(LOCAL_PATH)/../../../../floresta-mvp-0.23.2 $(LOCAL_PATH)/../gl4es/include

LOCAL_SRC_FILES := ../../../../floresta-mvp-0.23.2/main.cpp

LOCAL_CPPFLAGS := -std=c++17 -O2 -DFLORESTA_GL4ES -Wno-unused-variable -Wno-unused-function
LOCAL_CPP_FEATURES := exceptions rtti

LOCAL_SHARED_LIBRARIES := SDL2
LOCAL_STATIC_LIBRARIES := GL

# Sem -lGLESv2 aqui: quem fala com o driver GLES e o gl4es (abre libEGL/libGLESv2 sozinho).
LOCAL_LDLIBS := -llog -landroid -ldl
LOCAL_LDFLAGS := -Wl,-Bsymbolic

include $(BUILD_SHARED_LIBRARY)
