

default: release

all: debug release

.PHONY :debug
debug:
	@-make PRO_ARCH=armeabi -f $(e15_tool)/platform/android/makefile.arch debug
	@-make PRO_ARCH=armeabi-v7a -f $(e15_tool)/platform/android/makefile.arch debug
	@-make PRO_ARCH=arm64-v8a -f $(e15_tool)/platform/android/makefile.arch debug
	@-make PRO_ARCH=x86_64 -f $(e15_tool)/platform/android/makefile.arch debug
	@-make PRO_ARCH=x86 -f $(e15_tool)/platform/android/makefile.arch debug

.PHONY :release
release:
	@-make PRO_ARCH=armeabi -f $(e15_tool)/platform/android/makefile.arch release
	@-make PRO_ARCH=armeabi-v7a -f $(e15_tool)/platform/android/makefile.arch release
	@-make PRO_ARCH=arm64-v8a -f $(e15_tool)/platform/android/makefile.arch release
	@-make PRO_ARCH=x86_64 -f $(e15_tool)/platform/android/makefile.arch release
	@-make PRO_ARCH=x86 -f $(e15_tool)/platform/android/makefile.arch release


.PHONY :armeabi
armeabi:
	@-make PRO_ARCH=$@ -f $(e15_tool)/platform/android/makefile.arch release

.PHONY :armeabi-v7a
armeabi-v7a:
	@-make PRO_ARCH=$@ -f $(e15_tool)/platform/android/makefile.arch release

.PHONY :arm64-v8a
arm64-v8a:
	@-make PRO_ARCH=$@ -f $(e15_tool)/platform/android/makefile.arch release

.PHONY :x86_64
x86_64:
	@-make PRO_ARCH=$@ -f $(e15_tool)/platform/android/makefile.arch release 

.PHONY :x86
x86:
	@-make PRO_ARCH=$@ -f $(e15_tool)/platform/android/makefile.arch release 

.PHONY :clean
clean:
	@-make PRO_ARCH=armeabi     -f $(e15_tool)/platform/android/makefile.arch clean
	@-make PRO_ARCH=armeabi-v7a -f $(e15_tool)/platform/android/makefile.arch clean
	@-make PRO_ARCH=arm64-v8a   -f $(e15_tool)/platform/android/makefile.arch clean
	@-make PRO_ARCH=x86_64      -f $(e15_tool)/platform/android/makefile.arch clean
	@-make PRO_ARCH=x86         -f $(e15_tool)/platform/android/makefile.arch clean


rebuild: clean all

