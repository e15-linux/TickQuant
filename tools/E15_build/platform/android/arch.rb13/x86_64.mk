
export BUILD_TOOLS_ROOT=$(NDK_DIR)/toolchains/x86_64-$(GCC_VERSION)/prebuilt/linux-x86_64/
export BUILD_TOOLS_DIR=$(BUILD_TOOLS_ROOT)/bin/
export SYSROOT_DIR="--sysroot=$(NDK_DIR)/platforms/android-$(ANDROID_SDK_VERSION)/arch-x86_64"
export BUILD_PREFIX=x86_64-linux-android-


export NDK_STD_CXX=$(NDK_DIR)/platforms/android-$(ANDROID_SDK_VERSION)/x86_64/usr/lib/libstdc++.a
export NDK_SUPC=$(NDK_DIR)/sources/cxx-stl/gnu-libstdc++/$(GCC_VERSION)/libs/x86_64/libsupc++.a
export NDK_LIBGCC=$(BUILD_TOOLS_ROOT)/lib/gcc/x86_64-linux-android/$(GCC_VERSION).x/libgcc.a

export ARCH_FLAGS =-gcc-toolchain $(NDK_DIR)/toolchains/x86_64-$(GCC_VERSION)/prebuilt/linux-x86_64 -target x86_64-none-linux-android -no-canonical-prefixes
export ARCH_LINK_FLAGS= -lgcc  -Wl,--build-id -Wl,--no-undefined -Wl,-z,noexecstack -Wl,-z,relro -Wl,-z,now -Wl,--warn-shared-textrel -Wl,--fatal-warnings 