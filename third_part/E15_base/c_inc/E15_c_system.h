#ifndef __E15_c_system_H
#define __E15_c_system_H

#include "E15_c_string_array.h"
#include "E15_c_value.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct E15_system_api_ E15_system_api_;
//函数型接口
E15_c_object_API extern const E15_system_api_ *  E15_system_api;

typedef enum E15_ByteOrder
{
	ByteOrder_SameHost	= 0,	//特殊的类型，表示同主机
	ByteOrder_BigEndians ,
	ByteOrder_LittleEndians ,
	ByteOrder_MiddleEndians ,
}E15_ByteOrder;

typedef struct E15_c_DiskIDCallback
{
	void (*on_id)(E15_string * id,const char * model,void * param);
	void * param;
	int flip_flag; //window NT下老程序兼容用,0 or 1
}E15_c_DiskIDCallback;

struct tm ;
struct E15_system_api_
{
	const char *  (*ExePathName)(E15_string *oname);
	const char *  (*ExeName)(E15_string *oname);
	const char *  (*ExePath)(E15_string *oname);

	const char *  (*CurrentDir)(E15_string *oname);

	long     (*gettimeofday)(long * tv_sec,long * tv_usec);

	double  (*difftimeval)(long tv_sec1,long tv_usec1,long tv_sec2,long tv_usec2);

	struct tm * (*localtime)(long long *timep,struct tm * ptm );

	unsigned long long  (*GetTickCount)();
	unsigned long   (*Sleep)(long ms);

	int (*GetDiskInfo)(const char *path,long long *blocksize,long long  *block_count,long long * block_free);

	void * (*LoadDll)(const char * dllname);
	void   (*UnloadDll)(void * dll);
	void * (*Function)(void * dll,const char * func_name);
	E15_ByteOrder	   (*ByteOrder)();	//主机字节顺序类型

	unsigned long (*CurrentThreadId)();
	unsigned long (*CurrentProcessId)();

	long (*Random)();
	unsigned int (*NextDate)(unsigned int date);//date = 0,表示当天
	unsigned int (*PreDate)(unsigned int date);//date = 0,表示当天
	int (*GetDayWeek)(unsigned int date); //date = 0 ，表示获取当天的星期
	int (*DateDiff)(unsigned int date1,unsigned int date2);
	void (*GetDayTime)(unsigned int * day_yyyymmdd,unsigned int * time_hhmissmss);
	long (*DiffTime)(unsigned int hhmissms1,unsigned int hhmissms2);
	int (*CalcPriceRound)(long long price_tick,long magnification);
	long long (*Str2ll)(const char * str);
	//获取硬件信息
	int (*CPU_id)(E15_string_array * id_list);
	int (*Disk_id)(E15_string_array * id_list,const E15_c_DiskIDCallback * callback );
	int (*MAC_addr)(E15_string_array * id_list,char sepch);
	//生成RSA加密密码
	void (*RSA_key)(E15_string * pub,E15_string * pri);
	unsigned long (*GetLWP)();

	int (*IP_addr)(E15_string_array * ip_list); //单独ip,
	int (*Mac_IP_addr)(E15_value * mac_ip,char sepch);//mac-->ip_list 地址
	void * (*LoadDllEx)(const char * dllname,int mode); //特殊情况下，需要用到 dll load的特性
	int (*GetLastError)();
	void (*SetLastError)(int err);
	int (*OpenBrowser)(const char * url);

	void (*FormatThreadCallStack)(const char * fmt,...);
	void (*FormatThreadCallStackV)(const char * fmt,va_list ap);
	const char * (*GetThreadCallStack)();
};


#define E15_RTLD_LOCAL 0 
#define E15_RTLD_LAZY  1  /* Lazy function call binding.  */
#define E15_RTLD_NOW   2  /* Immediate function call binding.  */
#define E15_RTLD_BINDING_MASK  0x3 	/* Mask of binding time value.  */
#define E15_RTLD_NOLOAD  0x00004 	/* Do not load the object.  */
#define E15_RTLD_DEEPBIND  0x00008 	/* Use deep binding.  */
#define E15_RTLD_GLOBAL  0x00100

#ifdef __cplusplus
 };
#endif

#endif
