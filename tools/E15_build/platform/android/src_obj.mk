#编译器特殊参数
export ANDROID_SRC=/data/developer/android-ndk/android_src_build

export NDK_CXX_FLAG= -Wall -Wno-unused -Wno-multichar -Wstrict-aliasing=2 \
	-finline-functions -finline-limit=300 -fno-inline-functions-called-once \
	-fgcse-after-reload -frerun-cse-after-loop -frename-registers -fomit-frame-pointer \
	-fstrict-aliasing -funswitch-loops -fno-rtti -fno-exceptions -fno-short-enums

export NDK_CC_FLAG= -Wall \
	-fno-exceptions \
	-Wno-multichar \
	-msoft-float \
	-fpic \
	-ffunction-sections \
	-funwind-tables \
	-fstack-protector \
	-fno-short-enums \
	-march=armv5te \
	-mtune=xscale \
	-mthumb-interwork \
	-fmessage-length=0 \
	-Winit-self \
	-Wpointer-arith \
	-Wno-unused \
	-Wstrict-aliasing=2 \
	-finline-functions \
	-finline-limit=300 \
	-fno-inline-functions-called-once \
	-fgcse-after-reload \
	-frerun-cse-after-loop \
	-frename-registers \
	-fomit-frame-pointer \
	-fstrict-aliasing \
	-funswitch-loops \
	-frename-registers \
	-Winit-self -Wpointer-arith  \
	-fomit-frame-pointer -fno-strict-aliasing \

#连接器特殊选项参数
export NDK_DLL_LINK_FLAG= -nostdlib \
	-Wl,-T,$(ANDROID_SRC)/build/core/armelf.xsc \
	-Wl,-shared,-Bsymbolic \
	-Wl,-dynamic-linker,/system/bin/linker \
	-Wl,--no-undefined \
	-Wl,--whole-archive \
	-L$(ANDROID_SRC)/out/target/product/generic/obj/lib \
	$(NDK_LIBGCC)
#	-Wl,--gc-sections \
#	-Wl,-rpath-link=$(ANDROID_SRC)/out/target/product/generic/obj/lib

export NDK_EXE_LINK_FLAG= -nostdlib -Bdynamic -Wl,-T,$(ANDROID_SRC)/build/core/armelf.x \
	-Wl,-dynamic-linker,/system/bin/linker \
	-Wl,--gc-sections -Wl,-z,nocopyreloc -Wl,--no-undefined -Wl,--no-undefined \
	-Wl,-rpath-link=$(ANDROID_SRC)/out/target/product/generic/obj/lib \
	$(NDK_LIBGCC)

