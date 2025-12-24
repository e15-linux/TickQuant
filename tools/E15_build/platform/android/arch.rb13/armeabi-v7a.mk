
export BUILD_TOOLS_ROOT=$(NDK_DIR)/toolchains/arm-linux-androideabi-$(GCC_VERSION)/prebuilt/linux-x86_64/
export BUILD_TOOLS_DIR=$(BUILD_TOOLS_ROOT)/bin/
export SYSROOT_DIR="--sysroot=$(NDK_DIR)/platforms/android-$(ANDROID_SDK_VERSION)/arch-arm"
export BUILD_PREFIX=arm-linux-androideabi-


export NDK_STD_CXX=$(NDK_DIR)/platforms/android-$(ANDROID_SDK_VERSION)/arch-arm/usr/lib/libstdc++.a
export NDK_SUPC=$(NDK_DIR)/sources/cxx-stl/gnu-libstdc++/$(GCC_VERSION)/libs/armeabi-v7a/libsupc++.a
export NDK_LIBGCC=$(BUILD_TOOLS_ROOT)/lib/gcc/arm-linux-androideabi/$(GCC_VERSION)/libgcc.a

#export ARCH_FLAGS =  -target armv7-none-linux-androideabi -march=armv7-a
export ARCH_FLAGS = -target armv7-none-linux-androideabi -march=armv7-a -mfloat-abi=softfp -mfpu=vfpv3-d16 -mthumb -gcc-toolchain $(NDK_DIR)/toolchains/arm-linux-androideabi-$(GCC_VERSION)/prebuilt/linux-x86_64
export ARCH_LINK_FLAGS= -lgcc   -Wl,--fix-cortex-a8  -Wl,--build-id -Wl,--no-undefined -Wl,-z,noexecstack -Wl,-z,relro -Wl,-z,now -Wl,--warn-shared-textrel -Wl,--fatal-warnings

