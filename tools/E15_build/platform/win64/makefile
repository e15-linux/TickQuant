######################################################################
#--------------以下内容不需要修改------------------------------------#
######################################################################

-include project.mk
-include platform.$(e15_target)
-include src_inc_file.mk
-include $(e15_tool)/platform/$(e15_target)/cross_compiler.mk
-include $(e15_tool)/public/base.mk

ifeq ($(PROJECT_TYPE),so)
export PROJECT_TYPE=dll
endif

export PROJECT_RC= $(BUILD_TOOLS_DIR)$(BUILD_PREFIX)windres

ifeq ($(PROJECT_TYPE),lib)
CXX_DLL_FLAG= -D_LIB
CC_DLL_FLAG= -D_LIB
endif

#export VER_FLAG=-DE15_PRO_NAME=\"$(PROJECT_BASENAME)\" -DE15_PRO_AUTHOR=\"$(PROJECT_AUTHOR)\" -DE15_PRO_VERSION=\"$(PROJECT_VERSION)\" -DE15_PRO_BUILD_TIME=\"$(PROJECT_BUILD_TIME)\"

#编译用的编译器参数
export PRO_CXX_FLAGS = -mwindows $(PRO_INCLUDE) $(CXX_DLL_FLAG) $(SYSROOT_DIR) \
		-Wall $(PROJECT_DEF) $(PLATFORM_DEF) $(SYSROOT_INC) $(VER_FLAG) \
		-Wno-reorder \
		-Wno-conversion-null \

export PRO_CC_FLAGS = -mwindows $(PRO_INCLUDE) $(CC_DLL_FLAG) $(SYSROOT_DIR) -Wall $(PROJECT_DEF) $(PLATFORM_DEF)  $(SYSROOT_INC) $(VER_FLAG) 

#链接用的参数
export EXE_LINK_FLAGS = $(SYSROOT_DIR) $(SYSROOT_LIB) \
	-Wl,-rpath,./ -Wl,--unresolved-symbols=ignore-in-shared-libs \
	-Wl,--enable-auto-import \

export DLL_LINK_FLAGS = $(SYSROOT_LIB) $(SYSROOT_DIR) \
	-Wl,-rpath,./ -shared \
	-Wl,--unresolved-symbols=ignore-in-shared-libs \
	-Wl,--enable-auto-import \


PRO_VER_RES :=$(e15_tool)/public/version.rc
PRO_VER_RES2:= $(PRO_OUT_PATH)/ver/version.rc2
PRO_VER_DEP := $(PRO_VER_RES:%.rc=%.d)

export PRO_SRC_FILES :=$(PRO_SRC_FILES) $(PRO_VER_RES2)
export PRO_DEPS := $(PRO_DEPS) $(PRO_VER_DEP)
export PRO_OBJS := $(PRO_DEPS:%.d=%.o)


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
	@-mkdir -p $(PRO_OUT_PATH)/ver
	
	echo "$(e15_tool)/sh/version.sh $(PRO_VER_RES2)"
	@sh $(e15_tool)/sh/version.sh $(PRO_VER_RES2) "$(PROJECT_BASENAME)" "$(PROJECT_AUTHOR)" "$(PROJECT_VERSION)" "$(PRO_BUILD_TIME)" "$(PRODUCT_VERSION)"

	@-mkdir -p $(PRO_PATH)/$(OBJ_DIR_SUB_DEBUG)
	@for mfile in $(PRE_MAKE_LIST); do make -j $(thread) -f $$mfile ; done

	@-rm -f $(PRO_OUT_PATH)/debug/version.*
	@-make -j$(thread) -f $(e15_tool)/platform/win64/makefile.debug

.PHONY: release
release: 
	@echo $(qt_temp)
	@-mkdir -p $(PRO_OUT_PATH)/release
	@-mkdir -p $(PRO_OUT_PATH)/ver
	@-mkdir -p $(PRO_PATH)/$(OBJ_DIR_SUB_RELEASE)
	@sh $(e15_tool)/sh/version.sh $(PRO_VER_RES2) "$(PROJECT_BASENAME)" "$(PROJECT_AUTHOR)" "$(PROJECT_VERSION)" "$(PRO_BUILD_TIME)" "$(PRODUCT_VERSION)"

	@for mfile in $(PRE_MAKE_LIST); do make -j $(thread) -f $$mfile ; done

	@-rm -f $(PRO_OUT_PATH)/release/version.*
	@-make -j$(thread) -f $(e15_tool)/platform/win64/makefile.release

clean: clean-d clean-r

clean-d:
	@-make -f $(e15_tool)/platform/win64/makefile.debug clean
	@-rm -rf $(PRO_OUT_PATH)/debug

clean-r:
	@-make -f $(e15_tool)/platform/win64/makefile.release clean
	@-rm -rf $(PRO_OUT_PATH)/release
	
rebuild: clean all

