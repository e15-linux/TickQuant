######################################################################
#--------------以下内容不需要修改------------------------------------#
######################################################################

-include project.mk
-include platform.$(e15_target)
-include src_inc_file.mk
-include $(e15_tool)/platform/$(e15_target)/cross_compiler.mk
-include $(e15_tool)/public/base.mk

real_type=$(PROJECT_TYPE)
ifeq ($(PROJECT_TYPE),dll) 
real_type=so
endif
export real_type

ifeq ($(real_type),so)
CXX_DLL_FLAG= -fPIC -fvisibility=hidden -fvisibility-inlines-hidden
CC_DLL_FLAG= -fPIC -fvisibility=hidden
endif

ifeq ($(PROJECT_TYPE),lib)
CXX_DLL_FLAG= -D_LIB
CC_DLL_FLAG= -D_LIB
endif

#编译用的编译器参数
	
export PRO_CXX_FLAGS = $(PROJECT_BIT) $(PRO_INCLUDE) $(CXX_DLL_FLAG) $(SYSROOT_DIR) \
	-Wall $(PROJECT_DEF) $(PLATFORM_DEF) $(VER_FLAG) \
	-Wno-reorder \
	-Wno-conversion-null \
	$(ABI_VERSION) \

#-fabi-compat-version=2 \

export PRO_CC_FLAGS = $(PROJECT_BIT) $(PRO_INCLUDE) $(CC_DLL_FLAG) $(SYSROOT_DIR) -Wall $(PROJECT_DEF) $(PLATFORM_DEF) $(VER_FLAG)\
	$(ABI_VERSION) \

#-fabi-compat-version=2 \

#链接用的参数
export EXE_LINK_FLAGS = \
	$(PROJECT_BIT)  $(SYSROOT_DIR) \
	-Wl,-rpath,./ -Wl,--unresolved-symbols=ignore-in-shared-libs \
	$(ABI_VERSION) \


export DLL_LINK_FLAGS = \
	 $(PROJECT_BIT) $(SYSROOT_DIR) \
	-Wl,-rpath,./  -Wl,-e,e15_so_main \
	-shared  \
	-rdynamic \
	-Wl,--unresolved-symbols=ignore-in-shared-libs \
	$(ABI_VERSION) \
	

#-lpthread 



ifeq ($(PROJECT_TYPE),exe) 
OBJ_DIR_SUB_DEBUG=
OBJ_DIR_SUB_RELEASE=
else
OBJ_DIR_SUB_DEBUG=debug
OBJ_DIR_SUB_RELEASE=release
endif

default: debug

all: debug release

.PHONY :qt
qt:
	@echo $(qt_temp)

.PHONY :debug
debug: 
	@echo $(PRO_BUILD_TIME)
	@-mkdir -p $(PRO_OUT_PATH)/debug
	@-mkdir -p $(PRO_PATH)/$(OBJ_DIR_SUB_DEBUG)
	@echo "-j $(thread)  QT_ui=[$(QT_ui)]"
	@for mfile in $(PRE_MAKE_LIST); do make -j $(thread) -f $$mfile ; done
	@-make -j $(thread) -f $(e15_tool)/platform/linux/makefile.debug 

.PHONY: release 
release: 
	@-mkdir -p $(PRO_OUT_PATH)/release
	@-mkdir -p $(PRO_PATH)/$(OBJ_DIR_SUB_RELEASE)
	@for m in $(PRE_MAKE_LIST); do make -j $(thread) -f $$m ; done
	@-make -j $(thread) -f $(e15_tool)/platform/linux/makefile.release 

.PHONY :clean
clean: clean-d clean-r

.PHONY :clean-d
clean-d:
	@-make -f $(e15_tool)/platform/linux/makefile.debug clean
	@-rm -rf $(PRO_OUT_PATH)/debug

.PHONY :clean-r
clean-r:
	@-make -f $(e15_tool)/platform/linux/makefile.release clean
	@-rm -rf $(PRO_OUT_PATH)/release
	
rebuild: clean all

