
export BUILD_TOOLS_ROOT=$(NDK_DIR)/toolchains/aarch64-linux-android-$(GCC_VERSION)/prebuilt/linux-x86_64/
export BUILD_TOOLS_DIR=$(BUILD_TOOLS_ROOT)/bin/
export SYSROOT_DIR="--sysroot=$(NDK_DIR)/platforms/android-$(ANDROID_SDK_VERSION)/arch-arm64"
export BUILD_PREFIX=aarch64-linux-android-


export NDK_STD_CXX=$(NDK_DIR)/platforms/android-$(ANDROID_SDK_VERSION)/arch-arm64/usr/lib/libstdc++.a
export NDK_SUPC=$(NDK_DIR)/sources/cxx-stl/gnu-libstdc++/$(GCC_VERSION)/libs/arm64-v8a/libsupc++.a
export NDK_LIBGCC=$(BUILD_TOOLS_ROOT)/lib/gcc/aarch64-linux-android/$(GCC_VERSION).x/libgcc.a

#export ARCH_FLAGS =  -target aarch64-none-linux-android 
export ARCH_FLAGS=-gcc-toolchain $(NDK_DIR)/toolchains/aarch64-linux-android-$(GCC_VERSION)/prebuilt/linux-x86_64 -target aarch64-none-linux-android
export ARCH_LINK_FLAGS= -lgcc  -Wl,--build-id -Wl,--no-undefined -Wl,-z,noexecstack -Wl,-z,relro -Wl,-z,now -Wl,--warn-shared-textrel