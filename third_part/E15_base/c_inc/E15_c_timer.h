#ifndef __E15_c_timer_H
#define __E15_c_timer_H

#include "E15_c_object.h"

#include "E15_c_value.h"

#ifdef __cplusplus
extern "C" {
#endif

//E15_object_Create(E15_timer);
E15_object_oitf(E15_timer);

typedef struct E15_timer_ * E15_timer;

typedef struct E15_timer_callback
{
    E15_id * timerid;
    unsigned long repeat;
    unsigned long long elapse;
	unsigned long delay_cnt;//堆积待处理的定时器(比如gdb时造成时间堆积)
    short closed;
    void * userdata;
}E15_timer_callback;

typedef void (* E15_timer_OnTimer)(E15_timer * timer,E15_timer_callback * cbdata);

typedef struct E15_timer_
{
	void    (*Start)(E15_timer * obj,const char * name); //启动定时器服务
	void	(*Stop)(E15_timer * obj); //停止定时器服务

	//set系列函数，返回 0失败，返回非0成功
	//设定一次的定时器,为了提高效率，cbdata多次拷贝，该指针对象被直接存放入定时器系统，在定时器失效后自动删除,id 为输出的定时器唯一标识
	int (*SetTimer)(E15_timer * obj,unsigned long ms,E15_timer_OnTimer f_triger,E15_id * id,void * cbdata,void (*del_cb)(void *) );

	//设定重复多次的定时器，如果repeatCount = 0,则无限重复，为了提高效率，避免const E15_value_table * param的拷贝过多，该指针对象被直接存放入定时器系统，上层不能再使用
	int (*SetRepeatTimer)(E15_timer * obj,unsigned long repeatCount,unsigned long ms,E15_timer_OnTimer f_triger,E15_id * id,void * cbdata,void (*del_cb)(void *) );
	//设定重复多次的定时器，如果repeatCount = 0,则无限重复,delta_ms 表示后一次定时器与前一次定时器的时间调整计算方式，为了提高效率，避免const E15_value_table * param的拷贝过多，该指针对象被直接存放入定时器系统，上层不能再使用
	int (*SetRepeatTimerDelta)(E15_timer * obj,unsigned long repeatCount,unsigned long ms,E15_timer_OnTimer f_triger,unsigned long (*delta_ms)(E15_id * id,unsigned long rc,unsigned long raw_ms,void * obj) ,E15_id * id,void * cbdata,void (*del_cb)(void *) );

	void (*ClearTimer)(E15_timer * obj,const E15_id * id);
	int (*ResetTimer)(E15_timer * obj,const E15_id * id,unsigned long ms);

	unsigned long long (*StopWatch)(E15_timer * obj,const E15_id * id,int clear);

	int (*SetTimer0)(E15_timer * obj,unsigned long ms,E15_timer_OnTimer f_triger);//最简单的定时器
	int (*SetTimer1)(E15_timer * obj,unsigned long ms,E15_timer_OnTimer f_triger,E15_id * id );//需要返回id
	int (*SetTimer2)(E15_timer * obj,unsigned long ms,E15_timer_OnTimer f_triger,void * cbdata,void (*del_cb)(void *));//需要返回id

	//设定重复多次的定时器，如果repeatCount = 0,则无限重复，为了提高效率，避免const E15_value_table * param的拷贝过多，该指针对象被直接存放入定时器系统，上层不能再使用
	int (*SetRepeatTimer0)(E15_timer * obj,unsigned long repeatCount,unsigned long ms,E15_timer_OnTimer f_triger);
	int (*SetRepeatTimer1)(E15_timer * obj,unsigned long repeatCount,unsigned long ms,E15_timer_OnTimer f_triger,E15_id * id );
	int (*SetRepeatTimer2)(E15_timer * obj,unsigned long repeatCount,unsigned long ms,E15_timer_OnTimer f_triger,void * cbdata,void (*del_cb)(void *) );
	//设定重复多次的定时器，如果repeatCount = 0,则无限重复,delta_ms 表示后一次定时器与前一次定时器的时间调整计算方式，为了提高效率，避免const E15_value_table * param的拷贝过多，该指针对象被直接存放入定时器系统，上层不能再使用
	int (*SetRepeatTimerDelta0)(E15_timer * obj,unsigned long repeatCount,unsigned long ms,E15_timer_OnTimer f_triger,unsigned long (*delta_ms)(E15_id * timerid,unsigned long repeatCount,unsigned long raw_ms,void * userdata));
	int (*SetRepeatTimerDelta1)(E15_timer * obj,unsigned long repeatCount,unsigned long ms,E15_timer_OnTimer f_triger,unsigned long (*delta_ms)(E15_id * timerid,unsigned long repeatCount,unsigned long raw_ms,void * userdata),E15_id * id);
	int (*SetRepeatTimerDelta2)(E15_timer * obj,unsigned long repeatCount,unsigned long ms,E15_timer_OnTimer f_triger,unsigned long (*delta_ms)(E15_id * timerid,unsigned long repeatCount,unsigned long raw_ms,void * userdata),void * cbdata,void (*del_cb)(void *));
}E15_timer_;


#ifdef __cplusplus
 }
#endif

#endif
