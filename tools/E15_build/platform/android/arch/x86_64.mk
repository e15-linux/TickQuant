export ARCH_TOOL_NAME=x86_64-linux-android
export BUILD_PREFIX=$(ARCH_TOOL_NAME)-
export BUILD_TOOLS_ROOT=$(NDK_DIR)/toolchains/llvm/prebuilt/linux-x86_64/
export BUILD_TOOLS_SYSROOT=$(NDK_DIR)/toolchains/llvm/prebuilt/linux-x86_64/sysroot/
export BUILD_TOOLS_DIR=$(BUILD_TOOLS_ROOT)/bin/
#export SYSROOT_DIR="--sysroot=$(BUILD_TOOLS_SYSROOT)"

export NDK_STD_CXX=
#$(BUILD_TOOLS_SYSROOT)/usr/lib/$(ARCH_TOOL_NAME)/$(ANDROID_SDK_VERSION)/libstdc++.a
export NDK_SUPC=
export NDK_LIBGCC=


export ARCH_FLAGS =-target x86_64-none-linux-android$(ANDROID_SDK_VERSION) -no-canonical-prefixes
export ARCH_LINK_FLAGS= -Wl,--build-id -Wl,--no-undefined -Wl,-z,noexecstack -Wl,-z,relro -Wl,-z,now -Wl,--warn-shared-textrel -Wl,--fatal-warnings 
