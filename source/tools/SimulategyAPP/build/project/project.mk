#项目类型(可执行程序exe,静态库lib,动态库dll,so)
export PROJECT_TYPE=exe
export PROJECT_AUTHOR=E15
export PROJECT_VERSION=1.0.0.0

#对于dll，是否生成.lib,.def,.map文件 yes/no
export OUTPUT_DLL_LIB=no

#项目输出文件主名称(不带后缀）
export PROJECT_BASENAME = mgr
export PROJECT_ALIAS_NAME= 

#项目编译输出路径 <platform>根据编译目标平台自动替换
export PROJECT_PATH = ../../../../../../../exe/<platform>/ShareMarket/

#工程的宏定义
export PROJECT_DEF= -fPIC -std=c++11 

#-isystem /usr/include/qt5 -isystem /usr/include/qt5/QtWidgets -isystem /usr/include/qt5/QtGui -isystem /usr/include/qt5/QtCore -I. -isystem /usr/include/libdrm -I. -I/usr/lib64/qt5/mkspecs/linux-g++

export PROJECT_DEF_DEBUG=-DDEBUG
export PROJECT_DEF_RELEASE= -DNDEBUG
#工程需要链接的其他动态库
export PROJECT_IMPORT_DLL= -lcairo -lQt5Widgets -lQt5Gui -lQt5Core -lQt5Multimedia -lQt5Network


#工程需要链接的其他静态库文件列表
export PROJECT_IMPORT_LIB=\
				-lE15_cxx_object \
				-lE15_dia_base \
				-lE15_InstrumentMgr \
				-ldia_draw \
				-ltrade_module \
				-lstrategy_module \
				-lE15_cxx_http
				
# debug 工程需要链接的其他静态库文件列表
export PROJECT_IMPORT_LIB_DEBUG=
# release 工程需要链接的其他静态库文件列表
export PROJECT_IMPORT_LIB_RELEASE=

#连接库所在路径
export PROJECT_LINK_DIR= /data/runtime/<platform>/so/E15_base
#debug连接库所在路径
export PROJECT_LINK_DIR_DEBUG= /data/runtime/<platform>/so/E15_base/debug \
                                /data/runtime/<platform>/so/stock/debug
#release连接库所在路径
export PROJECT_LINK_DIR_RELEASE= /data/runtime/<platform>/so/E15_base/release \
                                /data/runtime/<platform>/so/stock/release
