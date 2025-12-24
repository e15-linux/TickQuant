#ifndef __E15_system_H
#define __E15_system_H

#include "E15_string.h"
#include "E15_string_array.h"
#include "E15_value.h"

typedef struct E15_DiskIDCallback
{
	void (*on_id)(E15_String * id,const char * model,void * param);
	void * param;
	int flip_flag; //window NT下老程序兼容用,0 or 1
}E15_DiskIDCallback;

struct tm ;
class E15_cxx_object_API E15_SystemApi
{
public:
    enum ByteOrder
    {
        SameHost	= 0,	//特殊的类型，表示同主机
        BigEndians ,
        LittleEndians ,
        MiddleEndians ,
    };

	static const char *  ExePathName(E15_String *oname);
	static const char *  ExeName(E15_String *oname);
	static const char *  ExePath(E15_String *oname);

	static const char *  CurrentDir(E15_String *oname);

	static long     gettimeofday(long * tv_sec,long * tv_usec);

	static double  difftimeval(long tv_sec1,long tv_usec1,long tv_sec2,long tv_usec2);

	static struct tm * localtime(long long *timep,struct tm * ptm );

	static unsigned long long GetTickCount();
	static unsigned long   Sleep(long ms);

	static int GetDiskInfo(const char *path,long long *blocksize,long long *block_count,long long * block_free);

	static void * LoadDll(const char * dllname);
	static void   UnloadDll(void * dll);
	static void * Function(void * dll,const char * func_name);
	static ByteOrder	  GetByteOrder();	//主机字节顺序类型
	static unsigned long CurrentThreadId();
	static unsigned long CurrentProcessId();

	static unsigned int NextDate(unsigned int date);//date = 0,表示当天
	static unsigned int PreDate(unsigned int date);//date = 0,表示当天
	static int GetDayWeek(unsigned int date = 0);//date = 0,表示当天,1~7
	static int DateDiff(unsigned int date1,unsigned int date2);
	static void GetDayTime(unsigned int * day_yyyymmdd,unsigned int * time_hhmissmss);
	static long DiffTime(unsigned long hhmissms1,unsigned long hhmissms2);
	static int CalcPriceRound(long long price_tick,long magnification);
	static long long Str2ll(const char * str);
	static long Random();

	//获取硬件信息
	static int CPU_id(E15_StringArray * id_list);
	static int Disk_id(E15_StringArray * id_list,const E15_DiskIDCallback * cb= 0);
	static int MAC_addr(E15_StringArray * id_list,char sepch = ':');
	//生成RSA加密密码
	static void RSA_key(E15_String * pub,E15_String * pri);

	static unsigned long GetLWP();
	static int IP_addr(E15_StringArray * ip_list); //单独ip,
	static int Mac_IP_addr(E15_Value * mac_ip,char sepch);//mac-->ip_list 地址	
	static void * LoadDllEx(const char * dllname,int mode); //特殊情况下，需要用到 dll load的特性
	static int GetLastError();
	static void SetLastError(int err);
	static int OpenBrowser(const char * url);

	static void FormatThreadCallStack(const char * fmt,...);
	static void FormatThreadCallStackV(const char * fmt,va_list ap);
	static const char * GetThreadCallStack();
};


#endif
