

default: release

all: debug release

.PHONY :debug
debug:
	@-make PRO_ARCH=arm -f $(e15_tool)/platform/harmony/makefile.arch debug
	@-make PRO_ARCH=x86_64 -f $(e15_tool)/platform/harmony/makefile.arch debug
	@-make PRO_ARCH=aarch64 -f $(e15_tool)/platform/harmony/makefile.arch debug

.PHONY :release
release:
	@-make PRO_ARCH=arm -f $(e15_tool)/platform/harmony/makefile.arch release
	@-make PRO_ARCH=x86_64 -f $(e15_tool)/platform/harmony/makefile.arch release
	@-make PRO_ARCH=aarch64 -f $(e15_tool)/platform/harmony/makefile.arch release


.PHONY :armeabi
armeabi:
	@-make PRO_ARCH=$@ -f $(e15_tool)/platform/harmony/makefile.arch release

.PHONY :armeabi-v7a
armeabi-v7a:
	@-make PRO_ARCH=$@ -f $(e15_tool)/platform/harmony/makefile.arch release

.PHONY :arm64-v8a
arm64-v8a:
	@-make PRO_ARCH=$@ -f $(e15_tool)/platform/harmony/makefile.arch release

.PHONY :x86_64
x86_64:
	@-make PRO_ARCH=$@ -f $(e15_tool)/platform/harmony/makefile.arch release 

.PHONY :x86
x86:
	@-make PRO_ARCH=$@ -f $(e15_tool)/platform/harmony/makefile.arch release 

.PHONY :clean
clean:
	@-make PRO_ARCH=arm     -f $(e15_tool)/platform/harmony/makefile.arch clean
	@-make PRO_ARCH=aarch64   -f $(e15_tool)/platform/harmony/makefile.arch clean
	@-make PRO_ARCH=x86_64      -f $(e15_tool)/platform/harmony/makefile.arch clean


rebuild: clean all

