#项目类型(可执行程序exe,静态库lib,动态库dll,so)
export PROJECT_TYPE=so
export PROJECT_AUTHOR=E15
export PROJECT_VERSION=1.0.0.0

#对于dll，是否生成.lib,.def,.map文件 yes/no
export OUTPUT_DLL_LIB=no

#项目输出文件主名称(不带后缀）
export PROJECT_BASENAME = E15_store_distributed
export PROJECT_ALIAS_NAME= 
export PROJECT_SO_SIMPLE=yes
export PROJECT_ALIAS_NAME= E15_store_distributed.dll

#项目编译输出路径 <platform>根据编译目标平台自动替换
export PROJECT_PATH = ../../../../../../dist/<platform>/runtime/E15_stock

#工程的宏定义
export PROJECT_DEF= -DE15_Stock_History_export

export PROJECT_DEF_DEBUG=-DDEBUG
export PROJECT_DEF_RELEASE= -DNDEBUG
#工程需要链接的其他动态库
export PROJECT_IMPORT_DLL= 

# debug 工程需要链接的其他静态库文件列表
export PROJECT_IMPORT_LIB= \
				-lE15_cxx_object \
				-lE15_dia_base \
				-lE15_InstrumentMgr \


# debug 工程需要链接的其他静态库文件列表
export PROJECT_IMPORT_LIB_DEBUG=
# release 工程需要链接的其他静态库文件列表
export PROJECT_IMPORT_LIB_RELEASE=

#连接库所在路径
export PROJECT_LINK_DIR= 
#debug连接库所在路径
export PROJECT_LINK_DIR_DEBUG= ../../../../../../dist/<platform>/runtime/E15_base/debug \
                                ../../../../../../dist/<platform>/runtime/E15_stock/debug
#release连接库所在路径
export PROJECT_LINK_DIR_RELEASE= ../../../../../../dist/<platform>/runtime/E15_base/release \
                                ../../../../../../dist/<platform>/runtime/E15_stock/release
