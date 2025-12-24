#ifndef __E15_dispatch_H
#define __E15_dispatch_H

#include "E15_object.h"
#include "E15_thread.h"
enum E15_Msg_Type
{
	E15_Msg_Type_Send,
	E15_Msg_Type_Push,
	E15_Msg_Type_Post,
	E15_Msg_Type_Timer,
};

class E15_String;
class E15_Value;
class E15_ValueTable;
class E15_Queue ;
class E15_StringArray;

typedef struct E15_MsgTimer
{
    E15_Id * timerid;
    unsigned long repeat;	//当前触发次数
    unsigned long long elapse;
	unsigned long delay_cnt;//堆积待处理的定时器(比如gdb时造成时间堆积)
    short closed;
    void * userdata;
}E15_MsgTimer;

typedef struct E15_Msg
{
	E15_Msg_Type    type;
	unsigned long 	msg;
	long	      	submsg;

	E15_Id	      	*sender;
	E15_Id			*receiver;
	union
	{
		void * ptr;
		E15_Object * params;
		E15_Object * o;
		//常用类型，这里枚举出来，方便程序编写
		E15_String * s;
		E15_StringArray * sa;
		E15_Value * v;
		E15_ValueTable * t;
		E15_Queue * q;
	};
	E15_MsgTimer * timer;
	unsigned long msg_cnt_in_queue;
}E15_Msg;


class E15_cxx_object_API E15_DispatchHandler : public E15_Object
{
public:
    E15_DispatchHandler();
    virtual ~E15_DispatchHandler();

    static void Return(const E15_Msg * msg,long ret);//msg是在OnMessage中回调事件，复制无效。

    virtual long OnMessage(E15_Msg * msg) = 0;
    virtual void Notify();
};

class E15_cxx_object_API E15_Dispatch : public E15_Object
{
	//设置事件处理器的对象，处理函数，处理器运行所在的线程ID
public:
    E15_Dispatch();
    virtual ~E15_Dispatch();

    //使用内部创建线程来分发事件,name_fmt,...用来标示线程名字，方便调试
	void Start(E15_DispatchHandler * handler_obj,const char * name_fmt,...);
	//使用外部线程自行获取事件处理,//利用已经存在的线程，可以防止多线程问题，thd_id = E15_SystemApi::GetLWP()
	void Start(E15_DispatchHandler * handler_obj,unsigned long thd_id ,const char *thr_name);//参数 thd_id为了匹配是否在同一线程中运行

	void Stop(); //

	//同步调用，等待返回,E15_Object 调用者不可再使用
	long Send(E15_Id * sender,E15_Id * receiver,unsigned long msgid,long sub_msgid,E15_Object * params = 0,unsigned short del_params = 1 );
	//异步调用，立即返回，对于事件太多，可能被抛弃,E15_Object 调用者不可再使用
	long Post(const E15_Id * sender,const E15_Id * receiver,unsigned long msgid,long sub_msgid,E15_Object * params = 0,unsigned short del_params = 1);
	//异步调用，立即返回，并且不可抛弃,E15_Object 调用者不可再使用
	long Push(const E15_Id * sender,const E15_Id * receiver,unsigned long msgid,long sub_msgid,E15_Object * params = 0,unsigned short del_params = 1);

	//相对第一个(first 与 first之间会按顺序进行处理)
	long SendFirst(E15_Id * sender,E15_Id * receiver,unsigned long msgid,long sub_msgid,E15_Object * params = 0 ,unsigned short del_params = 1);
	//异步调用，立即返回，对于事件太多，可能被抛弃,E15_Object 调用者不可再使用
	long PostFirst(const E15_Id * sender,const E15_Id * receiver,unsigned long msgid,long sub_msgid,E15_Object * params = 0,unsigned short del_params = 1);
	//异步调用，立即返回，并且不可抛弃,E15_Object 调用者不可再使用
	long PushFirst(const E15_Id * sender,const E15_Id * receiver,unsigned long msgid,long sub_msgid,E15_Object * params = 0,unsigned short del_params = 1);

	int TryMsg(unsigned int wait_ms);//当Start指定了线程时，就再线程中用这个来逐一处理消息

    long SetTimer(E15_DispatchHandler * handler_obj,E15_Id * sender,E15_Id * receiver,unsigned long msgid,long sub_msgid,
    		unsigned long ms,unsigned long repeat_cnt = 1,E15_Id * id = 0,
    		E15_Object * params = 0,int del_params = 0);

    int ResetTimer(const E15_Id * id,unsigned long ms);
    void ClearTimer(const E15_Id * id);
    unsigned long long Watch(const E15_Id * id,int clear);//查看定时器时间

	//同步调用，等待返回,E15_Object 调用者不可再使用
	long Send(E15_DispatchHandler * handler_obj,E15_Id * sender,E15_Id * receiver,unsigned long msgid,long sub_msgid,E15_Object * params = 0,unsigned short del_params = 1 );
	//异步调用，立即返回，对于事件太多，可能被抛弃,E15_Object 调用者不可再使用
	long Post(E15_DispatchHandler * handler_obj,const E15_Id * sender,const E15_Id * receiver,unsigned long msgid,long sub_msgid,E15_Object * params = 0,unsigned short del_params = 1);
	//异步调用，立即返回，并且不可抛弃,E15_Object 调用者不可再使用
	long Push(E15_DispatchHandler * handler_obj,const E15_Id * sender,const E15_Id * receiver,unsigned long msgid,long sub_msgid,E15_Object * params = 0,unsigned short del_params = 1);

	//相对第一个(first 与 first之间会按顺序进行处理)
	long SendFirst(E15_DispatchHandler * handler_obj,E15_Id * sender,E15_Id * receiver,unsigned long msgid,long sub_msgid,E15_Object * params = 0 ,unsigned short del_params = 1);
	//异步调用，立即返回，对于事件太多，可能被抛弃,E15_Object 调用者不可再使用
	long PostFirst(E15_DispatchHandler * handler_obj,const E15_Id * sender,const E15_Id * receiver,unsigned long msgid,long sub_msgid,E15_Object * params = 0,unsigned short del_params = 1);
	//异步调用，立即返回，并且不可抛弃,E15_Object 调用者不可再使用
	long PushFirst(E15_DispatchHandler * handler_obj,const E15_Id * sender,const E15_Id * receiver,unsigned long msgid,long sub_msgid,E15_Object * params = 0,unsigned short del_params = 1);

	unsigned long long QueueInfo(unsigned long long * total_msg = 0);

	//绝对第一个
	long SendFirstAbsolute(E15_Id * sender,E15_Id * receiver,unsigned long msgid,long sub_msgid,E15_Object * params = 0 ,unsigned short del_params = 1);
	//异步调用，立即返回，对于事件太多，可能被抛弃,E15_Object 调用者不可再使用
	long PostFirstAbsolute(const E15_Id * sender,const E15_Id * receiver,unsigned long msgid,long sub_msgid,E15_Object * params = 0,unsigned short del_params = 1);
	//异步调用，立即返回，并且不可抛弃,E15_Object 调用者不可再使用
	long PushFirstAbsolute(const E15_Id * sender,const E15_Id * receiver,unsigned long msgid,long sub_msgid,E15_Object * params = 0,unsigned short del_params = 1);

	long SendFirstAbsolute(E15_DispatchHandler * handler_obj,E15_Id * sender,E15_Id * receiver,unsigned long msgid,long sub_msgid,E15_Object * params = 0 ,unsigned short del_params = 1);
	//异步调用，立即返回，对于事件太多，可能被抛弃,E15_Object 调用者不可再使用
	long PostFirstAbsolute(E15_DispatchHandler * handler_obj,const E15_Id * sender,const E15_Id * receiver,unsigned long msgid,long sub_msgid,E15_Object * params = 0,unsigned short del_params = 1);
	//异步调用，立即返回，并且不可抛弃,E15_Object 调用者不可再使用
	long PushFirstAbsolute(E15_DispatchHandler * handler_obj,const E15_Id * sender,const E15_Id * receiver,unsigned long msgid,long sub_msgid,E15_Object * params = 0,unsigned short del_params = 1);

	void Suspend(); //暂停处理消息（队列中的消息和后续消息会被抛弃）
	void Resume();	//重新开启运行

	void SetHandler(E15_DispatchHandler * handler_obj);
};



#endif

