#ifndef __E15_c_app_H
#define __E15_c_app_H

#include "E15_c_object.h"

#include <stdarg.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct E15_app_
{
	void (*SetInfo)(const char * version,const char * author,const char * build_time);
	void (*AddCmd)(const char * cmd,const char * cmd_short ,void (*)(const char * cmdline) ,const char * comment);

	int (*Run)(int argc,char * argv[],int (*app_init)(int argc,char * argv[]),void (*end_app)() ); //default console

	void (*Register)(const char * name,void * obj,void (* del_obj)(void * obj));
	void * (*Find)(const char * name);

	int (*ArgK)(const char ** cmd_line  ,const char ** pname );
	int (*ArgV)(const char ** cmd_line ,const char ** pvalue );
	void (*AddObjCmd)(void * obj,const char * cmd,const char * cmd_short ,void (*)(const char * cmdline,void * obj) ,const char * comment);
	void (*SetPrompt)(const char * s);
	void (*SetDefaultLogDir)(const char * s);
	void (*SetProduct)(const char * product);
	void (*Stop)();
	void (*CmdPreHandler)(int (*handler)( const char * cmd,const char * params,void * obj),void * obj);//命令行预处理,当handler返回值为非0时，则不再进行其他注册命令的查找，否则查找AddCmd对应的处理器
	void (*SetCmdComfirm)(const char * cmd,int need_comfirm); //设置命令执行是否需要二次确认
	const char *(*GetDefaultLogDir)();
}E15_app_;

E15_c_object_API extern const E15_app_ * E15_app;


#ifdef __cplusplus
 };
#endif


#endif
