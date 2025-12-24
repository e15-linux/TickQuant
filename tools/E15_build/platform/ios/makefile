######################################################################
#--------------以下内容不需要修改------------------------------------#
######################################################################
-include $(e15_tool)/platform/ios/ios.mk
-include project.mk
-include platform.$(e15_target)
-include src_inc_file.mk
-include $(e15_tool)/platform/$(e15_target)/cross_compiler.mk
-include $(e15_tool)/public/base.mk


export PROJECT_CC= $(BUILD_TOOLS_DIR)$(BUILD_PREFIX)cc
export PROJECT_CXX= $(BUILD_TOOLS_DIR)$(BUILD_PREFIX)c++
export PROJECT_LINKER= $(BUILD_TOOLS_DIR)$(BUILD_PREFIX)c++

export PRO_OUT_PATH=$(PRO_OUT_BASE)/$(e15_target)/$(CODE_TYPE)/$(PROJECT_BASENAME)/
export PRO_PATH=$(strip $(OBJ_PATH))/lib/$(CODE_TYPE)/$(PROJECT_BASENAME)/

ifeq ($(PROJECT_TYPE),dll)
PROJECT_TYPE=lib
endif
ifeq ($(PROJECT_TYPE),so)
PROJECT_TYPE=lib
endif

ifeq ($(PROJECT_TYPE),lib)
CXX_DLL_FLAG= -D_LIB
CC_DLL_FLAG= -D_LIB
endif

#编译用的编译器参数
export PRO_CXX_FLAGS = $(IOS_FLAG) $(PROJECT_BIT) $(PRO_INCLUDE) \
	$(CXX_DLL_FLAG)  -Wall $(PROJECT_DEF) $(PLATFORM_DEF) \
	-Wno-reorder \
	-Wno-conversion-null \
	 -DE15_PRO_AUTHOR=\"$(PROJECT_AUTHOR)\" \
	 -DE15_PRO_VERSION=\"$(PROJECT_VERSION)\" \
	 -DE15_PRO_BUILD_TIME=\"$(PRO_DBUILD_TIME)\"

export PRO_CC_FLAGS = $(IOS_FLAG) $(PROJECT_BIT) $(PRO_INCLUDE) \
		$(CC_DLL_FLAG) -Wall $(PROJECT_DEF)  $(PLATFORM_DEF)\
		-DE15_PRO_AUTHOR=\"$(PROJECT_AUTHOR)\" \
		-DE15_PRO_VERSION=\"$(PROJECT_VERSION)\" \
		-DE15_PRO_BUILD_TIME=\"$(PRO_DBUILD_TIME)\"

#链接用的参数
export EXE_LINK_FLAGS =$(PROJECT_BIT) \
	-Wl,-rpath,./ 
export DLL_LINK_FLAGS = $(PROJECT_BIT) \
	-Wl,-rpath,./ -rdynamic -shared  -lpthread

default: debug

all: debug release

.PHONY :debug
debug: 
	@echo $(PRO_DBUILD_TIME)

	@for arch in $(BUILD_ARCHS) ; \
	do \
	mkdir -p $(PRO_PATH)/$$arch ; \
	mkdir -p $(PRO_OUT_PATH)/debug/$$arch; \
	make -j $(thread) PRO_ARCH=$$arch -f $(e15_tool)/platform/ios/makefile.debug ; \
	done

	$(e15_tool)/sh/lipo.sh $(OBJ_PATH) $(CODE_TYPE) $(PROJECT_BASENAME)  lib$(PROJECT_BASENAME)D-$(PROJECT_VERSION).a

.PHONY: release 
release: 
	@for arch in $(BUILD_ARCHS) ; \
	do \
	mkdir -p $(PRO_PATH)/$$arch ; \
	mkdir -p $(PRO_OUT_PATH)/release/$$arch; \
	make -j $(thread) PRO_ARCH=$$arch  -f $(e15_tool)/platform/ios/makefile.release  ; \
	done

	$(e15_tool)/sh/lipo.sh $(OBJ_PATH) $(CODE_TYPE) $(PROJECT_BASENAME) lib$(PROJECT_BASENAME)-$(PROJECT_VERSION).a

.PHONY :clean
clean: clean-d clean-r

.PHONY :clean-d
clean-d:
	@for arch in $(BUILD_ARCHS) ; \
	do \
	make PRO_ARCH=$$arch  -f $(e15_tool)/platform/ios/makefile.debug  clean; \
	done
	@-rm -rf $(PRO_OUT_PATH)/debug

.PHONY :clean-r
clean-r:
	@for arch in $(BUILD_ARCHS) ; \
	do \
	make PRO_ARCH=$$arch  -f $(e15_tool)/platform/ios/makefile.release  clean; \
	done
	@-rm -rf $(PRO_OUT_PATH)/release
	
rebuild: clean all

