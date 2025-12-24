#项目类型(可执行程序exe,静态库lib,动态库dll,so)
export PROJECT_TYPE=so
export PROJECT_AUTHOR=E15
export PROJECT_VERSION=1.0.0.0

#对于dll，是否生成.lib,.def,.map文件 yes/no
export OUTPUT_DLL_LIB=no


#项目输出文件主名称(不带后缀）
export PROJECT_BASENAME = trade.$(broker).$(api)
export PROJECT_ALIAS_NAME= trade.dll
export PROJECT_SO_SIMPLE=yes

#项目编译输出路径 <platform>根据编译目标平台自动替换
export PROJECT_PATH = ../../../../../../../dist/<platform>/modules/broker/drivers/$(broker)/$(api)/

export PROJECT_ARCH=$(broker)/$(api)


#工程的宏定义
CTP_AUTH=-DCTP_AUTH_AppID
ifeq ($(broker),simnow)
CTP_AUTH=
PROJECT_DEF2=-DCTP_Simnow
endif


CTP_GM=
gm_helper_api=

ifeq ($(api),gmssl)
    ifeq ($(LoginSMField), 0)
        CTP_GM=-DGM_SSL -DGM_LoginSMField
    else
        CTP_GM=-DGM_SSL
    endif
gm_helper_api = -lE15_gm_helper
endif

PROJECT_DEF=-DE15_TradeInterface_export $(PROJECT_DEF2) $(CTP_AUTH) $(CTP_GM)

export PROJECT_DEF_DEBUG=-DDEBUG
export PROJECT_DEF_RELEASE= -DNDEBUG
#工程需要链接的其他动态库
export PROJECT_IMPORT_DLL=-lE15_cxx_object -lE15_BrokerControl $(gm_helper_api)


#  工程需要链接的其他静态库文件列表
export PROJECT_IMPORT_LIB=

# debug 工程需要链接的其他静态库文件列表
export PROJECT_IMPORT_LIB_DEBUG=
# release 工程需要链接的其他静态库文件列表
export PROJECT_IMPORT_LIB_RELEASE=

#连接库所在路径
export PROJECT_LINK_DIR=
#debug连接库所在路径
export PROJECT_LINK_DIR_DEBUG= ../../../../../../../dist/<platform>/runtime/E15_base/debug \
                               ../../../../../../../dist/<platform>/runtime/E15_stock/debug 
#release连接库所在路径
export PROJECT_LINK_DIR_RELEASE= ../../../../../../../dist/<platform>/runtime/E15_base/release \
                                ../../../../../../../dist/<platform>/runtime/E15_stock/release 