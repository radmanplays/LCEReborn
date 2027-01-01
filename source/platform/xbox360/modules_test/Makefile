# Native compile and link check for the concrete Xbox 360 platform modules.
# This builds a small XEX with the real OXDK/XDK toolchain. It is not the game.
OXDK_TARGET := xbox360
XENON_ABI := 1
OXDK360_LIBCXX := 1
OXDK360_MS_BITFIELDS := 1
XEX_TITLE := lcereborn-xbox360-modules
XDK_LIBS ?= xapilib,xnet,d3d9,libcMT
OUTPUT_DIR ?= .

SRCS := main.cpp \
        ../../../../tools/tests/xbox360_profile_test_support.cpp \
        ../Xbox360Platform.cpp \
        ../../../net/NetSocket.cpp \
        ../Xbox360Input.cpp \
        ../Xbox360Graphics.cpp \
        ../Renderer.cpp \
        ../Xbox360FileSystem.cpp \
        ../FileApi.cpp \
        ../FileSystem.cpp \
        ../CInput.cpp \
        ../CProfile.cpp \
        ../CStorage.cpp \
        ../Runtime.cpp \
        ../System.cpp \
        ../C4JThreadImpl.cpp \
        ../C4JEventImpl.cpp \
        ../C4JEventArrayImpl.cpp \
        ../CriticalSection.cpp

CXXFLAGS ?= -O2 -Wall
CXXFLAGS += -I../../..

include $(OXDK_DIR)/oxdk.mk
