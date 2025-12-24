
export BUILD_TOOLS_ROOT=$(NDK_DIR)/toolchains/x86-$(GCC_VERSION)/prebuilt/linux-x86_64/
export BUILD_TOOLS_DIR=$(BUILD_TOOLS_ROOT)/bin/
export SYSROOT_DIR="--sysroot=$(NDK_DIR)/platforms/android-$(ANDROID_SDK_VERSION)/arch-x86"
export BUILD_PREFIX=i686-linux-android-


export NDK_STD_CXX=$(NDK_DIR)/platforms/android-$(ANDROID_SDK_VERSION)/arch-x86/usr/lib/libstdc++.a
export NDK_SUPC=$(NDK_DIR)/sources/cxx-stl/gnu-libstdc++/$(GCC_VERSION)/libs/x86/libsupc++.a
export NDK_LIBGCC=$(BUILD_TOOLS_ROOT)/lib/gcc/i686-linux-android/$(GCC_VERSION).x/libgcc.a

#export ARCH_FLAGS =  -target i686-none-linux-android
export ARCH_FLAGS =-target i686-none-linux-android -no-canonical-prefixes -gcc-toolchain $(NDK_DIR)/toolchains/x86-$(GCC_VERSION)/prebuilt/linux-x86_64
export ARCH_LINK_FLAGS=-lgcc -Wl,--build-id -Wl,--no-undefined -Wl,-z,noexecstack -Wl,-z,relro -Wl,-z,now -Wl,--warn-shared-textrel -Wl,--fatal-warnings 