export ARCH_TOOL_NAME=arm-linux-androideabi
export BUILD_PREFIX=$(ARCH_TOOL_NAME)-
export BUILD_TOOLS_ROOT=$(NDK_DIR)/toolchains/llvm/prebuilt/linux-x86_64/
export BUILD_TOOLS_SYSROOT=$(NDK_DIR)/toolchains/llvm/prebuilt/linux-x86_64/sysroot/
export BUILD_TOOLS_DIR=$(BUILD_TOOLS_ROOT)/bin/

export NDK_STD_CXX=
export NDK_SUPC=
export NDK_LIBGCC=


export ARCH_FLAGS = -target armv7-none-linux-androideabi$(ANDROID_SDK_VERSION) -march=armv7-a -mfloat-abi=softfp -mfpu=vfpv3-d16 -mthumb 
export ARCH_LINK_FLAGS= -Wl,--fix-cortex-a8  -Wl,--build-id -Wl,--no-undefined -Wl,-z,noexecstack -Wl,-z,relro -Wl,-z,now -Wl,--warn-shared-textrel -Wl,--fatal-warnings

