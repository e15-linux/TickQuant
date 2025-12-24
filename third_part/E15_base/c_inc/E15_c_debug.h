#ifndef __E15_c_debug_H
#define __E15_c_debug_H

#ifdef E15_c_object_export
        #ifndef E15_c_object_API
                #ifdef WIN32
                        #define E15_c_object_API __declspec(dllexport)
                #else
                        #define E15_c_object_API __attribute__((visibility("default")))
                #endif
        #endif
#else
        #ifndef E15_c_object_API
                #ifdef WIN32
                        #define E15_c_object_API __declspec(dllimport)
                #else
                        #define E15_c_object_API
                #endif
        #endif
#endif


#include <stdarg.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct E15_debug E15_debug;
E15_c_object_API extern const E15_debug * E15_debug_api;


struct E15_debug
{
	void (*Init)();
	void (*UnInit)();

	void (*Charset)(int charset); // 0 utf8; 1 gb18030
	void (*Printf)(int level,const char * fmt,...); //界面输出函数，默认不输出
	void (*vPrintf)(int level,const char * fmt,va_list); //界面输出函数，默认不输出

	void (*log)(int level,const char * fmt,...); //日志输出函数，默认输出到系统日志
	void (*vlog)(int level,const char * fmt,va_list); //日志输出函数，默认输出到系统日志

	void (*SetPrint)(void (* pfunc)(int level,const char * fmt,va_list));//更改打印输出方式，如果 pfunc == 0 ,恢复默认
	void (*SetLog)(void (* pfunc)(int level,const char * fmt,va_list) );//更改日志输出方式，pfunc == 0 ,恢复默认

	void (*SetPrintObj)(void * obj);//更改打印输出方式，如果 pfunc == 0 ,恢复默认
	void (*SetLogObj)(void * obj);//更改日志输出方式，pfunc == 0 ,恢复默认

	void *(*GetPrintObj)();//更改打印输出方式，如果 pfunc == 0 ,恢复默认
	void *(*GetLogObj)();//更改日志输出方式，pfunc == 0 ,恢复默认

	void (*PrintfNoTime)(int level,const char * fmt,...); //界面输出函数，不加前导时间
	void (*vPrintfNoTime)(int level,const char * fmt,va_list); //界面输出函数，，不加前导时间

	void (*SetPrintObj2)(void * obj,void (* pfunc)(void * obj,int level,const char * fmt,va_list));//更改打印输出方式，如果 pfunc == 0 ,恢复默认
	void (*SetLogObj2)(void * obj,void (* pfunc)(void * obj,int level,const char * fmt,va_list));//更改日志输出方式，pfunc == 0 ,恢复默认

	void (*GBK_Printf)(int level,const char * fmt,...); //界面输出函数，默认不输出
	void (*GBK_PrintfV)(int level,const char * fmt,va_list); //界面输出函数，默认不输出

	void (*GBK_PrintfNT)(int level,const char * fmt,...); //界面输出函数，默认不输出
	void (*GBK_PrintfVNT)(int level,const char * fmt,va_list); //界面输出函数，默认不输出

	void (*GBK_Log)(int level,const char * fmt,...); //日志输出函数，默认输出到系统日志
	void (*GBK_LogV)(int level,const char * fmt,va_list); //日志输出函数，默认输出到系统日志	
};

#ifdef __cplusplus
 };
#endif

#endif
