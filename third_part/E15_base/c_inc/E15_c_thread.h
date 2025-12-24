#ifndef _E15_c_thread_H
#define _E15_c_thread_H

#include "E15_c_object.h"

#ifdef __cplusplus
extern "C" {
#endif

#ifdef WIN32
        typedef void * E15_thread_handle;
#else
        typedef unsigned long int E15_thread_handle;
#endif

#define E15_thread_infinite_wait -1

//E15_object_Create(E15_lock)
//E15_object_Create(E15_event) == E15_object_CreateP(E15_event,0) == E15_object_CreateP(E15_event,E15_event_CreateParams __cp = {1,0})
//E15_object_Create(E15_mutex) == E15_object_CreateP(E15_mutex,0) == E15_object_CreateP(E15_mutex,E15_mutex_CreateParams __cp = {0,0})
//E15_object_Create(E15_semaphore) == E15_object_CreateP(E15_semaphore,0) == E15_object_CreateP(E15_semaphore,E15_semaphore_CreateParams __cp = {100,100,0})
//E15_object_Create(E15_thread)	== E15_object_CreateP(E15_thread,0)	== E15_object_CreateP(E15_thread,"anonymous")

E15_object_oitf(E15_lock);
E15_object_oitf(E15_event);
E15_object_oitf(E15_mutex);
E15_object_oitf(E15_semaphore);
E15_object_oitf(E15_thread);


typedef struct E15_lock_*  E15_lock;

typedef struct E15_lock_
{
	void (*Lock)(E15_lock * );	//加锁
	void (*Unlock)(E15_lock * );	//解锁
	void (*Lock2)(E15_lock * itf,const char * fn,long line);	//加锁
	void (*Unlock2)(E15_lock * itf,const char * fn,long line);	//解锁
}E15_lock_;


//////////////////////////////////////////////////////////////////////////
typedef struct E15_event_ * E15_event;
typedef struct E15_event_CreateParams
{
	int bManualReset; //手工复位标志，非0表示手工，0表示自动复位,默认为1
	int bInitialState;//初始化时的状态
}E15_event_CreateParams;

typedef struct E15_event_
{
	void (*Set)(E15_event *);
	void (*Reset)(E15_event *);
	//改变下策略，wait > 0 成功，= 0 超时
	int (*Wait)(E15_event * obj,unsigned long dwMilliseconds); //等待事件触发，最大等待dwMilliseconds毫秒，如果 dwMilliseconds == -1,无限等待

	void *(*GetHandle)(E15_event * obj);//获得事件的句柄，特殊接口将来考虑废除
}E15_event_;

///////////////////////////////////////////////////////////////////
typedef struct E15_mutex_ * E15_mutex;

typedef struct E15_mutex_CreateParams
{
	int bInitialOwner; //初始时是否拥有
	const char* mutexName;   //命名
}E15_mutex_CreateParams;

typedef struct E15_mutex_
{
	int (*Lock)(E15_mutex *,unsigned long delay);//加锁，获取控制，delay表示等待时间，delay = -1表示无限等待
	int (*Unlock)(E15_mutex *);
	int (*IsLocked)(E15_mutex *);
}E15_mutex_;


//////////////////////////////////////////////////

typedef struct E15_semaphore_ * E15_semaphore;

typedef struct E15_semaphore_CreateParams
{
	unsigned int initsps; //初始信号数
	unsigned int maxsps;  //最大信号数
	const char *spName; //命名信号

}E15_semaphore_CreateParams;

typedef struct E15_semaphore_
{
	int (*Wait)(E15_semaphore *,unsigned long delay);//加锁，获取控制，delay表示等待时间，delay = -1表示无限等待
	int (*Post)(E15_semaphore *);
	int (*PostN)(E15_semaphore *,unsigned int sps); //sps 信号数量，默认为1
}E15_semaphore_;


//////////////////////////////////////////////

typedef unsigned long (* E15_threadfunc)(void*);

typedef struct E15_thread_ * E15_thread;

/*
typedef struct E15_thread_CreateParams
{
	E15_threadfunc aFunc; //线程函数
	void * aParam; //线程函数的启动参数,
	const char *thrName; //线程的名称,默认NULL
	void * aStack; //自定义堆栈，默认NULL,使用系统默认
	unsigned int aStackSize;//设置堆栈大小，默认为0，使用系统默认值
}E15_thread_CreateParams;
*/

typedef const char * E15_thread_CreateParams;
//用于堆栈信息输出
typedef struct E15_Thread_StackInfo
{
	volatile unsigned long lwp;
	volatile long  lastActiveTime;
    volatile char  isRunning;
	char name[255];
	struct
	{
		short  status; //begin,end
		short    type;
		struct
		{
				long long    tv_sec;         /* seconds */
				long long    tv_usec;        /* and microseconds */
		}time;
		long long tv_sec; //消息时间戳
		long long tv_usec;
		unsigned long 	msg;
		long	      	submsg;
		E15_id	      	sender;
		E15_id			receiver;
		char stack[512];
	}msg;//消息
	unsigned long long total_msg;
	unsigned long long queue_msg;
}E15_Thread_StackInfo;

typedef struct E15_thread_
{
	//初始化部分函数，需要在resume之前调用
	void (*Init)(E15_thread * obj,E15_threadfunc aFunc,void * aParam);//指定运行函数，参数
	void (*InitWithStack)(E15_thread * obj,E15_threadfunc aFunc,void * aParam,void * aStack,unsigned int aStackSize);//暂时未实现

	unsigned long (*GetCurrentId)(E15_thread * obj);//获得当前线程的ID
	unsigned long (*GetId)(E15_thread *); //获得线程ID
	E15_thread_handle (*GetHandle)(E15_thread * obj); //获得线程句柄（windows下有句柄）

	unsigned long (*Suspend)(E15_thread * obj);//挂起线程，暂停执行
	unsigned long (*Resume)(E15_thread * obj); //继续执行线程

	int (*WaitFor)(E15_thread *,unsigned long  ms ); //等待线程安全退出，如果超过ms时间未退出则强行杀死线程
	short (*Kill)(E15_thread * obj,unsigned long exitCode);//强制杀死线程，并设置线程退出码
	short (*IsRunning)(E15_thread * obj); //线程是否在运行中

	int (*GetPriority)(E15_thread *); //获取线程优先级
	int (*SetPriority)(E15_thread *,int NewPri);//设置线程优先级

	int (*GetExitCode)(E15_thread * obj, unsigned long * dwExitCode );//获得线程的退出码

	const char * (*Name)(E15_thread * obj); //获得线程名称
	unsigned long (*LastActiveTime)(E15_thread *obj); //上一次激活时间
	void (*NotifyQuit)(E15_thread * obj);	//通知线程退出，对于有大量线程的情况，可以加快线程退出速度
	unsigned long (*GetLWP)(E15_thread * obj);
	E15_Thread_StackInfo * (*GetStackInfo)(E15_thread * itf);
}E15_thread_;


#ifdef __cplusplus
 }
#endif

#endif //__E15_BaseObject_H

