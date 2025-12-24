#ifndef __E15_c_log_H
#define __E15_c_log_H


#include <stdarg.h>

#include "E15_c_object.h"

#ifdef __cplusplus
extern "C" {
#endif

//Create( int threadSafe_flag);
E15_object_oitf(E15_log);

typedef struct E15_log_ *   E15_log;

typedef struct E15_log_
{
	void (*Init)(E15_log * obj,const char * pre,int level ); //default 1000
	void (*SizeLimit)(E15_log * obj,int s_limit);
	void (*LineLimit)(E15_log * obj,int l_limit);


	void (*Printf)(E15_log * obj,int level,const char * fmt,...);
	void (*vPrintf)(E15_log * obj,int level,const char * fmt,va_list ap);

	void (*Printf_t)(E15_log * obj,long long itime,int level,const char * fmt,...);
	void (*vPrintf_t)(E15_log * obj,long long itime,int level,const char * fmt,va_list ap);

	void (*HexLog)(E15_log * obj,int level,const char * data,int datalen,const char * infofmt,...);
	void (*HexPrint)(E15_log * obj,int level,const char * data,int datalen,const char * infofmt,va_list ap);

	void (*Write)(E15_log * obj,const char * data);
	void (*Level)(E15_log * obj,int level);

	void (*MainDir)(E15_log * obj,const char * dir,...);

	const char * (*DirInfo)(E15_log * obj);

	void	(*FFlush)(E15_log * obj);
	void	(*CheckFile)(E15_log * obj);
	void (*MainDirV)(E15_log * obj,const char * dir,va_list ap);
	void (*SetTimeFormat)(E15_log * obj,int day ,int ms ,int thread );

	void (*vPrintf_pre)(E15_log * obj,long long itime,int level,const char * fmt,va_list ap,const char * fmt_pre,va_list pre_ap);
	void (*Write2)(E15_log * obj,unsigned int day,unsigned int ms,long thrid,int level,const char * data,long len);
}E15_log_;

#ifdef __cplusplus
 }
#endif

#endif
