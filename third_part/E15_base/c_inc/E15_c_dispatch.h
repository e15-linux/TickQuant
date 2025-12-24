#ifndef __E15_c_dispatch_H
#define __E15_c_dispatch_H

#include "E15_c_object.h"
#include "E15_c_value.h"
#include "E15_c_thread.h"

#ifdef __cplusplus
extern "C" {
#endif

//不需要创建参数
E15_object_oitf(E15_dispatch)

typedef struct E15_dispatch_ * E15_dispatch;

typedef enum E15_msg_type
{
	E15_msg_type_send,
	E15_msg_type_push,
	E15_msg_type_post,
	E15_msg_type_timer,
}E15_msg_type;

typedef struct E15_msg_timer
{
    E15_id * timerid;
    unsigned long repeat;	//当前触发次数
    unsigned long long elapse;
	unsigned long delay_cnt;//堆积待处理的定时器(比如gdb时造成时间堆积)
    short closed;
    void * userdata;
}E15_msg_timer;

typedef struct E15_msg
{
	E15_msg_type    type;
	unsigned long 	msg;
	long	      	submsg;

	E15_id	      	*sender;
	E15_id			*receiver;
	union
	{
		E15_value       * value;
		E15_string 		* data;
		E15_value_table * table;
		void			* ptr;
		unsigned long	  flag;
		unsigned long long* plong;
	}params;
	const E15_msg_timer * timer;//type = E15_msg_type_timer 定时器事件时才有效
	unsigned long msg_cnt_in_queue;//反映当前队列大小，用于流量控制
}E15_msg;

typedef long (*E15_msg_handler)(void * obj,E15_msg * msg);
typedef void (*E15_dispatch_busy)(void * obj,long busy_flag);
typedef unsigned long (*E15_dispatch_delta_ms)(E15_id * timerid,unsigned long repeatCount,unsigned long raw_ms,void * userdata);

typedef struct E15_dispatch_call_param
{
	E15_msg_handler handler;
	void * handler_obj;
	E15_id * sender;
	E15_id * receiver;
	unsigned long msgid;
	long sub_msgid;
	void * data;
	void (*del_data)(void*);
	union 
	{
		/* data */
		int flags;
		struct
		{
			char syn;//同步 or 异步,0 post,1,push,2,send
			char discard; //可丢弃
			char first; //0普通，1优先，2绝对优先
			char unuse;
		};
	};
}E15_dispatch_call_param;

typedef struct E15_dispatch_timer_param
{
    unsigned long repeat_cnt;
	unsigned long ms;
	E15_id   *id;
	E15_dispatch_delta_ms delta;
}E15_dispatch_timer_param;

typedef struct E15_dispatch_callback
{
	void * handler_obj;
	E15_msg_handler handler;
	void (*OnStart)(void * obj,unsigned long  thd_id,const char * name); //开始
	void (*OnStop)(void * obj,unsigned long  thd_id,const char * name);	//终止
	void (*OnBusy)(void * obj,unsigned long  thd_id,const char * name,unsigned long msg_cnt_in_queue);

	//当利用别的线程时
	void (*Notify)(void *);
	unsigned long  thd_id;
	
}E15_dispatch_callback;

typedef struct E15_dispatch_
{
	//设置事件处理器的对象，处理函数，处理器运行所在的线程ID
	void (*Start)(E15_dispatch * itf,void * handler_obj,E15_msg_handler handler,const char * name_fmt,...);
	void (*StartV)(E15_dispatch * itf,void * handler_obj,E15_msg_handler handler,const char * name_fmt,va_list ap);

	//利用已经存在的线程，可以防止多线程问题，thd_id = E15_system_api->GetLWP()
	void (*Start2)(E15_dispatch * itf,void * handler_obj,unsigned long  thd_id,void (*Notify)(void *),E15_msg_handler handler,const char *thr_name );
	void (*Stop)(E15_dispatch * itf);

	//同步调用，等待返回
	long (*Send)(E15_dispatch * itf,E15_id * sender,E15_id * receiver,unsigned long msgid,long sub_msgid,void * data,void (*del_data)(void*));
	//异步调用，立即返回，对于事件太多，可能被抛弃
	long (*Post)(E15_dispatch * itf,const E15_id * sender,const E15_id * receiver,unsigned long msgid,long sub_msgid,void * data,void (*del_data)(void*));
	//异步调用，立即返回，并且不可抛弃
	long (*Push)(E15_dispatch * itf,const E15_id * sender,const E15_id * receiver,unsigned long msgid,long sub_msgid,void * data,void (*del_data)(void*));

	int (*try_once)(E15_dispatch * itf,unsigned int wait_ms);//当Start指定了线程时，就再线程中用这个来逐一处理消息

	//同步调用，等待返回
	long (*SendFirst)(E15_dispatch * itf,E15_id * sender,E15_id * receiver,unsigned long msgid,long sub_msgid,void * data,void (*del_data)(void*),int absolute);
	//异步调用，立即返回，对于事件太多，可能被抛弃
	long (*PostFirst)(E15_dispatch * itf,const E15_id * sender,const E15_id * receiver,unsigned long msgid,long sub_msgid,void * data,void (*del_data)(void*),int absolute);
	//异步调用，立即返回，并且不可抛弃
	long (*PushFirst)(E15_dispatch * itf,const E15_id * sender,const E15_id * receiver,unsigned long msgid,long sub_msgid,void * data,void (*del_data)(void*),int absolute);

    int (*IsSameThread)(E15_dispatch * itf);

	long (*Send2)(E15_dispatch * itf,void * handler_obj,E15_id * sender,E15_id * receiver,unsigned long msgid,long sub_msgid,void * data,void (*del_data)(void*));
	//异步调用，立即返回，对于事件太多，可能被抛弃
	long (*Post2)(E15_dispatch * itf,void * handler_obj,const E15_id * sender,const E15_id * receiver,unsigned long msgid,long sub_msgid,void * data,void (*del_data)(void*));
	//异步调用，立即返回，并且不可抛弃
	long (*Push2)(E15_dispatch * itf,void * handler_obj,const E15_id * sender,const E15_id * receiver,unsigned long msgid,long sub_msgid,void * data,void (*del_data)(void*));

	//同步调用，等待返回
	long (*SendFirst2)(E15_dispatch * itf,void * handler_obj,E15_id * sender,E15_id * receiver,unsigned long msgid,long sub_msgid,void * data,void (*del_data)(void*),int absolute);
	//异步调用，立即返回，对于事件太多，可能被抛弃
	long (*PostFirst2)(E15_dispatch * itf,void * handler_obj,const E15_id * sender,const E15_id * receiver,unsigned long msgid,long sub_msgid,void * data,void (*del_data)(void*),int absolute);
	//异步调用，立即返回，并且不可抛弃
	long (*PushFirst2)(E15_dispatch * itf,void * handler_obj,const E15_id * sender,const E15_id * receiver,unsigned long msgid,long sub_msgid,void * data,void (*del_data)(void*),int absolute);

    long (*SetTimer)(E15_dispatch * itf,void * handler_obj,E15_id * sender,E15_id * receiver,
    		unsigned long msgid,long sub_msgid,void * data,void (*del_data)(void*),
    		unsigned long repeat_cnt,unsigned long ms,E15_id * id,E15_dispatch_delta_ms delta);
    int (*ResetTimer)(E15_dispatch * obj,const E15_id * id,unsigned long ms);
    void (*ClearTimer)(E15_dispatch * itf,const E15_id * id);
    unsigned long long (*Watch)(E15_dispatch * obj,const E15_id * id,int clear);//查看定时器时间
	unsigned long long (*QueueInfo)(E15_dispatch * itf,unsigned long long* total_msg); //获取运行信息，总消息数，当前队列数
	void (*Suspend)(E15_dispatch * itf,int mode); //mode = 0,抛弃所有未处理消息，和新消息，mode = 1：消息挂起，新消息进入队列不处理
	void (*Resume)(E15_dispatch * itf);
	void (*SetDefaultObj)(E15_dispatch * itf,void * handler_obj);
	
	//通用接口,可以覆盖(Send[First][2],Post[First][2],Push[First][2],SetTimer调用，)
	long (*Call)(E15_dispatch * itf,E15_dispatch_call_param * p,E15_dispatch_timer_param * timer); //当timer 非 0，表示设置定时器
	void (*StartWithInfo)(E15_dispatch * itf,E15_dispatch_callback *cb,const char * name_fmt,...);
	void (*StartWithInfoV)(E15_dispatch * itf,E15_dispatch_callback *cb,const char * name_fmt,va_list ap);
}E15_dispatch_;

E15_c_object_API void E15_dispatch_Return(const E15_msg * msg,long ret);

#ifdef __cplusplus
}
#endif

#endif

