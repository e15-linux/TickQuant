#项目类型(可执行程序exe,静态库lib,动态库dll,so)
export PROJECT_TYPE=exe
export PROJECT_AUTHOR=E15
export PROJECT_VERSION=1.1.0.2

#项目输出文件主名称(不带后缀）
export PROJECT_BASENAME = ff
export PROJECT_ALIAS_NAME= 

#项目编译输出路径 <platform>根据编译目标平台自动替换
export PROJECT_PATH = ../../../../../dist/<platform>/exe/ff/bin/


#工程的宏定义
export PROJECT_DEF=

export PROJECT_DEF_DEBUG=
export PROJECT_DEF_RELEASE=
#工程需要链接的其他动态库
export PROJECT_IMPORT_DLL= \
		-lgtk-3 -lgdk-3 \
		-lcairo -lpangocairo-1.0 -lcairo-gobject \
		-lpango-1.0 \
		-latk-1.0 \
		-lgdk_pixbuf-2.0 -lgio-2.0 \
		-lgobject-2.0 -lglib-2.0


# 工程需要链接的其他静态库文件列表
export PROJECT_IMPORT_LIB= -lE15_cxx_object -lE15_InstrumentMgr -lE15_dia_base -ldia_draw -lstrategy_module -lzip_store_api -lE15_ffi_db -lE15_BrokerControl
# debug 工程需要链接的其他静态库文件列表
export PROJECT_IMPORT_LIB_DEBUG=
# release 工程需要链接的其他静态库文件列表
export PROJECT_IMPORT_LIB_RELEASE=

#连接库所在路径
export PROJECT_LINK_DIR= 
#debug连接库所在路径
export PROJECT_LINK_DIR_DEBUG= ../../../../../dist/<platform>/runtime/E15_base/debug \
                               ../../../../../dist/<platform>/runtime/E15_stock/debug
#release连接库所在路径
export PROJECT_LINK_DIR_RELEASE= ../../../../../dist/<platform>/runtime/E15_base/release \
                                ../../../../../dist/<platform>/runtime/E15_stock/release
