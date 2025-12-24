######################################################################
#--------------以下内容不需要修改------------------------------------#
######################################################################
export PROJECT_CC= $(BUILD_TOOLS_DIR)$(BUILD_PREFIX)gcc
export PROJECT_CXX= $(BUILD_TOOLS_DIR)$(BUILD_PREFIX)g++
export PROJECT_LINKER= $(BUILD_TOOLS_DIR)$(BUILD_PREFIX)g++
export PROJECT_AR= $(BUILD_TOOLS_DIR)$(BUILD_PREFIX)ar rv

#在include的路径前增加-I
la=(
lb=\(
ra=)
rb=\)


PLATFORM_INC000 := $(subst <platform>,$(e15_target),$(PLATFORM_INCLUDE) )
PLATFORM_INC00 :=$(shell echo $(PLATFORM_INC000) |sed 's/\\$$/&/')
PLATFORM_INC0 :=$(foreach dir,$(PLATFORM_INC00),$(shell echo $(dir) |sed 's/^/-I&/') )
PLATFORM_INC1 := $(subst $(la),$(lb),$(PLATFORM_INC0) )
PLATFORM_INC := $(subst $(ra),$(rb),$(PLATFORM_INC1) )

PROJECT_INC000 := $(subst <platform>,$(e15_target),$(PROJECT_INCLUDE) )
PROJECT_INC00 := $(shell echo $(PROJECT_INC000) |sed 's/\\$$/&/')

PRO_INC0 :=$(foreach dir,$(PROJECT_INC00),$(shell echo $(dir) |sed 's/^/-I&/') )
PRO_INC1 := $(subst $(la),$(lb),$(PRO_INC0) )
PRO_INCLUDE := $(subst $(ra),$(rb),$(PRO_INC1) ) $(PLATFORM_INC)


OBJ_PATH := $(subst <platform>,$(e15_target),$(PROJECT_PATH) )
ifeq ($(strip $(OBJ_PATH)),)
OBJ_PATH=../out/$(e15_target)/
endif
export PRO_PATH=$(strip $(OBJ_PATH))

ifeq ($(strip $(PRO_OUT_BASE)),)
user= $(shell whoami )
#PRO_OUT_BASE=/tmp/$(user)
PRO_OUT_BASE=${HOME}/.E15_build/
endif
export PRO_OUT_PATH=$(PRO_OUT_BASE)/$(e15_target)/$(PROJECT_BASENAME)/$(PRODUCT_VERSION)/

ifeq ($(strip $(PRO_ARCH)),)
else
export PRO_OUT_PATH=$(PRO_OUT_BASE)/$(PROJECT_BASENAME)/$(e15_target)/$(PRO_ARCH)/$(PRODUCT_VERSION)/
endif

ifneq ($(strip $(QT_FILES_DIR)),)
export QT_objs=$(PRO_OUT_PATH)/qt/e15_qt.lib
export QT_dep=$(PRO_OUT_PATH)/qt/e15_qt.d

export QT_ui:=$(foreach dir,$(QT_FILES_DIR),$(wildcard $(dir)/*.ui))
export QT_h:=$(foreach dir,$(QT_FILES_DIR),$(wildcard $(dir)/*.h))
export QT_qrc:=$(foreach dir,$(QT_FILES_DIR),$(wildcard $(dir)/*.qrc))
export QT_moc:=$(foreach dir,$(QT_FILES_DIR),$(shell find $(dir)/*.h -exec $(e15_tool)/sh/qobject.sh {} \;))

PRO_INCLUDE :=$(PRO_INCLUDE) -I$(PRO_OUT_PATH)/qt/
PROJECT_DEF :=$(PROJECT_DEF) -DQT_DEPRECATED_WARNINGS -DQT_NO_DEBUG -DQT_WIDGETS_LIB -DQT_GUI_LIB -DQT_CORE_LIB -D_REENTRANT
PRE_MAKE_LIST := $(e15_tool)/platform/$(e15_target)/makefile.qt
endif

#需要考虑自动添加-L

ifeq ($(strip $(PROJECT_LINK_DIR)),)
export PRO_LINK_DIR:=
else
LINK_DIR0 := $(subst <platform>,$(e15_target),$(PROJECT_LINK_DIR) )
LINK_DIR00:=$(shell echo $(LINK_DIR0)  |sed 's/\\$$/&/')
LINK_DIR1=$(foreach dir,$(LINK_DIR00),$(shell echo $(dir) |sed 's/^[^-]/-L&/') )
LINK_DIR2 := $(subst $(la),$(lb),$(LINK_DIR1) )

ifeq ($(strip $(PRO_ARCH)),)
export PRO_LINK_DIR := $(subst $(ra),$(rb),$(LINK_DIR2) )
else
#PRO_LINK_DIR_X := $(foreach dir,$(LINK_DIR3),$(dir)/$(PRO_ARCH) )
export PRO_LINK_DIR= $(foreach dir,$(LINK_DIR2),$(dir)/$(PRO_ARCH) )

endif
endif


ifeq ($(strip $(PROJECT_LINK_DIR_DEBUG)),)
export PRO_LINK_DIR_DEBUG:= 
else
LINK_DIRD0 := $(subst <platform>,$(e15_target),$(PROJECT_LINK_DIR_DEBUG) )
LINK_DIRD00 := $(shell echo $(LINK_DIRD0) |sed 's/\\$$/&/')
LINK_DIRD1=$(foreach dir,$(LINK_DIRD00),$(shell echo $(dir) |sed 's/^[^-]/-L&/') )
LINK_DIRD2 := $(subst $(la),$(lb),$(LINK_DIRD1) )

ifeq ($(strip $(PRO_ARCH)),)
export PRO_LINK_DIR_DEBUG := $(subst $(ra),$(rb),$(LINK_DIRD2) )
else
#PRO_LINK_DIR_X := $(foreach dir,$(LINK_DIR3),$(dir)/$(PRO_ARCH) )
export PRO_LINK_DIR_DEBUG= $(foreach dir,$(LINK_DIRD2),$(dir)/$(PRO_ARCH) )
endif
endif


ifeq ($(strip $(PLATFORM_LINK_DIR)),)
export PLAT_LINK_DIR:= 
else
LINK_DIRP0 := $(subst <platform>,$(e15_target),$(PLATFORM_LINK_DIR) )
LINK_DIRP00 := $(shell echo $(LINK_DIRP0) |sed 's/\\$$/&/')
LINK_DIRP1=$(foreach dir,$(LINK_DIRP00),$(shell echo $(dir) |sed 's/^[^-]/-L&/') )
LINK_DIRP2 := $(subst $(la),$(lb),$(LINK_DIRP1) )

ifeq ($(strip $(PRO_ARCH)),)
export PLAT_LINK_DIR := $(subst $(ra),$(rb),$(LINK_DIRP2) )
else
export PLAT_LINK_DIR= $(foreach dir,$(LINK_DIRP2),$(dir)/$(PRO_ARCH) )
endif
endif


ifeq ($(strip $(PLATFORM_LINK_DIR_DEBUG)),)
export PLAT_LINK_DIR_DEBUG:= 
else

LINK_DIRPD0 := $(subst <platform>,$(e15_target),$(PLATFORM_LINK_DIR_DEBUG) )
LINK_DIRPD00 := $(shell echo $(LINK_DIRPD0) |sed 's/\\$$/&/')
LINK_DIRPD1=$(foreach dir,$(LINK_DIRPD00),$(shell echo $(dir) |sed 's/^[^-]/-L&/') )
LINK_DIRPD2 := $(subst $(la),$(lb),$(LINK_DIRPD1) )

ifeq ($(strip $(PRO_ARCH)),)
export PLAT_LINK_DIR_DEBUG := $(subst $(ra),$(rb),$(LINK_DIRPD2) )
else
export PLAT_LINK_DIR_DEBUG= $(foreach dir,$(LINK_DIRPD2),$(dir)/$(PRO_ARCH) )
endif
endif



ifeq ($(strip $(PROJECT_LINK_DIR_RELEASE)),)
export PRO_LINK_DIR_RELEASE:= 
else
LINK_DIRR0 := $(subst <platform>,$(e15_target),$(PROJECT_LINK_DIR_RELEASE) )
LINK_DIRR00 := $(shell echo $(LINK_DIRR0) |sed 's/\\$$/&/')
LINK_DIRR1=$(foreach dir,$(LINK_DIRR00),$(shell echo $(dir) |sed 's/^[^-]/-L&/') )
LINK_DIRR2 := $(subst $(la),$(lb),$(LINK_DIRR1) )

ifeq ($(strip $(PRO_ARCH)),)
export PRO_LINK_DIR_RELEASE := $(subst $(ra),$(rb),$(LINK_DIRR2) )
else
#PRO_LINK_DIR_X := $(foreach dir,$(LINK_DIR3),$(dir)/$(PRO_ARCH) )
export PRO_LINK_DIR_RELEASE= $(foreach dir,$(LINK_DIRR2),$(dir)/$(PRO_ARCH) )
endif
endif

ifeq ($(strip $(PLATFORM_LINK_DIR_RELEASE)),)
export PLAT_LINK_DIR_RELEASE:= 
else
LINK_DIRPR0 := $(subst <platform>,$(e15_target),$(PLATFORM_LINK_DIR_RELEASE) )
LINK_DIRPR00 := $(shell echo $(LINK_DIRPR0) |sed 's/\\$$/&/')
LINK_DIRPR1=$(foreach dir,$(LINK_DIRPR00),$(shell echo $(dir) |sed 's/^[^-]/-L&/') )
LINK_DIRPR2 := $(subst $(la),$(lb),$(LINK_DIRPR1) )

ifeq ($(strip $(PRO_ARCH)),)
export PLAT_LINK_DIR_RELEASE := $(subst $(ra),$(rb),$(LINK_DIRPR2) )
else
export PLAT_LINK_DIR_RELEASE= $(foreach dir,$(LINK_DIRPR2),$(dir)/$(PRO_ARCH) )
endif
endif


export LINK_DIR_ALL_DEBUG := $(PLAT_LINK_DIR) $(PLAT_LINK_DIR_DEBUG) $(PRO_LINK_DIR) $(PRO_LINK_DIR_DEBUG)
export LINK_DIR_ALL_RELEASE := $(PLAT_LINK_DIR) $(PLAT_LINK_DIR_RELEASE) $(PRO_LINK_DIR) $(PRO_LINK_DIR_RELEASE)

export QT_FILES_DIR

CXX_DLL_FLAG=
CC_DLL_FLAG=

export PRO_BUILD_TIME=`date '+%Y-%m-%d_%H:%M:%S'`
export VER_FLAG=\
		-DE15_PRO_NAME=\"$(PROJECT_BASENAME)\" \
		-DE15_PRO_AUTHOR=\"$(PROJECT_AUTHOR)\" \
		-DE15_PRO_VERSION=\"$(PROJECT_VERSION)\" \
		-DE15_PRO_BUILD_TIME=\"$(PRO_BUILD_TIME)\" \
		-DE15_PRO_PRODUCT_VERSION=\"$(PRODUCT_VERSION)\"

PLATFORM_SRC000 := $(subst <platform>,$(e15_target),$(PROJECT_SOURCE) )

ALL_SOURCE_DIR= $(PLATFORM_SRC000) $(PLATFORM_SOURCE)

#PROJECT源文件列表 
PRO_CPP_FILES :=$(foreach dir,$(ALL_SOURCE_DIR),$(wildcard $(dir)/*.cpp))
PRO_CXX_FILES :=$(foreach dir,$(ALL_SOURCE_DIR),$(wildcard $(dir)/*.cxx))
PRO_CC_FILES :=$(foreach dir,$(ALL_SOURCE_DIR),$(wildcard $(dir)/*.cc))
PRO_MM_FILES :=$(foreach dir,$(ALL_SOURCE_DIR),$(wildcard $(dir)/*.mm))

PRO_M_FILES :=$(foreach dir,$(ALL_SOURCE_DIR),$(wildcard $(dir)/*.m))
PRO_C_FILES :=$(foreach dir,$(ALL_SOURCE_DIR),$(wildcard $(dir)/*.c))
PRO_S_FILES :=$(foreach dir,$(ALL_SOURCE_DIR),$(wildcard $(dir)/*.S))

PRO_CXX_ALL= $(PRO_CPP_FILES) $(PRO_CXX_FILES) $(PRO_CC_FILES) $(PRO_MM_FILES)

ifeq ($(strip $(PRO_CXX_ALL)),)
#当不存在C++文件时，使用gcc连接，减少依赖
	PROJECT_LINKER=$(PROJECT_CC)
endif

ifeq ($(strip $(e15_target)),linux)
$(shell mkdir -p $(PRO_OUT_PATH)/ver/)
$(shell cp $(e15_tool)/public/so_main.c  $(PRO_OUT_PATH)/ver/so_main.c)
PRO_C_FILES := $(PRO_C_FILES) $(PRO_OUT_PATH)/ver/so_main.c
endif

ifeq ($(strip $(e15_target)),win32)
$(shell mkdir -p $(PRO_OUT_PATH)/ver/)
$(shell cp $(e15_tool)/public/so_main.c  $(PRO_OUT_PATH)/ver/so_main.c)
PRO_C_FILES := $(PRO_C_FILES) $(PRO_OUT_PATH)/ver/so_main.c
endif

ifeq ($(strip $(e15_target)),win64)
$(shell mkdir -p $(PRO_OUT_PATH)/ver/)
$(shell cp $(e15_tool)/public/so_main.c  $(PRO_OUT_PATH)/ver/so_main.c)
PRO_C_FILES := $(PRO_C_FILES) $(PRO_OUT_PATH)/ver/so_main.c
endif


PRO_CPP_DEP := $(PRO_CPP_FILES:%.cpp=%.d)
PRO_CXX_DEP := $(PRO_CXX_FILES:%.cxx=%.d)
PRO_CC_DEP := $(PRO_CC_FILES:%.cc=%.d)
PRO_MM_DEP := $(PRO_MM_FILES:%.mm=%.d)
PRO_M_DEP := $(PRO_M_FILES:%.m=%.d)
PRO_C_DEP := $(PRO_C_FILES:%.c=%.d)
PRO_S_DEP := $(PRO_S_FILES:%.S=%.d)


export PRO_SRC_FILES :=$(PRO_CPP_FILES) $(PRO_CXX_FILES) $(PRO_C_FILES) $(PRO_CC_FILES) $(PRO_MM_FILES) $(PRO_M_FILES) $(PRO_S_FILES)
export PRO_DEPS := $(PRO_CPP_DEP) $(PRO_CXX_DEP) $(PRO_C_DEP) $(PRO_CC_DEP) $(PRO_MM_DEP) $(PRO_M_DEP) $(PRO_S_DEP)
export PRO_OBJS := $(PRO_DEPS:%.d=%.o)

#分析版本信息
empty:=
space:= $(empty) $(empty)
VERSION_TEMP:= $(subst .,$(space),$(PROJECT_VERSION))
export VERSION_MAJOR = $(word 1,$(VERSION_TEMP))
export VERSION_MINOR = $(word 2,$(VERSION_TEMP) )

export PRO_INCLUDE

export PROJECT_DEF:= $(PROJECT_DEF)	\
			-Wno-unused-variable \
			-Wno-parentheses \
			-Wno-sign-compare \
			-Wno-unknown-pragmas \
			-Wno-unused-value \
			-Wno-attributes \
			-ftree-vectorize 

#			-fopt-info-vec
#			-mavx2 \

#			-Wno-unused-but-set-variable \
#			-Wno-stringop-truncation \
#			-Wno-format-truncation \
#			-Wrestrict \

