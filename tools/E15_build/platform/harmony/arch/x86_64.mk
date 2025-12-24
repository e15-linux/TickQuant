export ARCH_TOOL_NAME=
export BUILD_PREFIX=
export BUILD_TOOLS_ROOT=
export BUILD_TOOLS_SYSROOT=$(NDK_DIR)/sysroot/
export BUILD_TOOLS_DIR=$(NDK_DIR)/llvm/bin/


export ARCH_FLAGS=-target x86_64-linux-ohos
export ARCH_LINK_FLAGS= -Wl,--build-id 

#-Wl,--no-undefined 

#-Wl,-z,noexecstack -Wl,-z,relro -Wl,-z,now -Wl,--warn-shared-textrel
