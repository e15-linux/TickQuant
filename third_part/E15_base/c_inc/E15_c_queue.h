/****************************************************
 * file E15_c_string.h dclare string interface      *
 * Author   E15(易尧武)                            *
 * Date     2013-10-14                              *
 * EMail	e15.com@126.com                     *
 * version	0.9.0                               *
 ****************************************************/
#ifndef __E15_c_queue_H
#define __E15_c_queue_H

#include <stdarg.h>


#include "E15_c_object.h"

#ifdef __cplusplus
extern "C" {
#endif

//无创建参数
E15_object_oitf(E15_queue_item);

//E15_object_Create(E15_queue) = E15_object_CreateP(E15_queue,0) 创建一个线程安全，具备事件等待的队列
//E15_queue_00 ,表示非线程安全，非事件等待队列，
//typedef struct E15_queue_CreateParams
//{
//	short thread_safe_flag;
//	short event_sync_flag;
//}E15_queue_CreateParams;
E15_object_oitf(E15_queue);

typedef struct E15_queue_ *   E15_queue;
typedef struct E15_queue_item_ * E15_queue_item;

/**************************************
  队列元素的接口
**************************************/

typedef struct E15_queue_item_
{
	//获得元素所在队列的对象
	E15_queue * (*Queue)(E15_queue_item * );
	//元素脱离队列
	void (*Remove)(E15_queue_item * );
	//把元素移动到队头
	void (*ToHead)(E15_queue_item * );
	//把元素移动到队尾
	void (*ToTail)(E15_queue_item * );

	//队列元素绑定一个数据对象，并返回原来绑定的对象（如果原来没有绑定则为NULL）,del 为删除该对象的方法
	void * (*Attach)( E15_queue_item * ,void * obj ,void (* del)(void *) );
	//返回元素绑定的数据对象
	void * (*GetAttach)(E15_queue_item * );

	//获得排在自己后面的元素
	E15_queue_item * (*Next)(const E15_queue_item *);
	//获得排在自己前面的元素
	E15_queue_item * (*Pre)(const E15_queue_item * );
	//插入元素在自己前面（自己必须已经在队列中）
	E15_queue_item * (*AddBefore)(const E15_queue_item *  tree_node,E15_queue_item * );
	//插入元素到自己后面（自己必须已经在队列中）
	E15_queue_item * (*AddAfter)(const E15_queue_item *  tree_node,E15_queue_item * );

}E15_queue_item_;

/**************************************
  队列的接口
**************************************/

typedef int (*E15_queue_obj_compare)(void * obj1, void * obj2,void * param);

typedef struct E15_queue_CreateParams
{
	short thread_safe_flag;
	short event_sync_flag;
}E15_queue_CreateParams;

E15_c_object_API extern E15_queue_CreateParams * E15_queue_00;

typedef struct E15_queue_
{
	//初始化为线程安全和事件同步队列,请务必在队列为空的状态下操作，否则不保证安全性
	void (*ThreadSafe)(E15_queue * obj,int thread_safe_flag); //队列是否线程安全
	void (*EventSync)(E15_queue * obj,int event_sync_flag); //队列进行事件同步

	//快速排序
	void (*QSort)(E15_queue *, E15_queue_obj_compare pfunc ,void * compare_param );
	//获得队列大小
	unsigned long (*Count)(E15_queue * );
	//删除所有队列元素
	void (*RemoveAll)(E15_queue * );

	//等待队列可用,>0 队列可用
	int (*Wait)(E15_queue * ,unsigned long ms);//等待队列有元素
	//设置队列可用信号
	void (*Set)(E15_queue * ); //触发等待返回

	//在指定位置插入数据，0表示在队列头，-1表示队尾，其他为队列中的位置，如果order_index >= 队列元素量，则插入队尾
	E15_queue_item * (*InsertAt)(E15_queue*,E15_queue_item *item,unsigned long z_order_index);
	//InsertAt的特殊参数函数
	E15_queue_item * (*PutHead)(E15_queue * ,E15_queue_item *item);
	E15_queue_item * (*PutTail)(E15_queue* ,E15_queue_item *item);

	void * (*PeekObj)(E15_queue *,unsigned long z_order_index,unsigned long waitTime_ms );

	//获取指定位置的队列元素，0表示在队列头，-1表示队尾，其他为队列中的位置，如果order_index >= 队列元素量，返回NULL
	E15_queue_item * (*At)(E15_queue *,unsigned long z_order_index,unsigned long waitTime_ms );
	E15_queue_item * (*Head)(E15_queue * ,unsigned long waitTime_ms);
	E15_queue_item * (*Tail)(E15_queue * ,unsigned long waitTime_ms);

	//获得指定位置元素并且从队列移除该元素
	E15_queue_item * (*RemoveAt)(E15_queue * ,unsigned long z_order_index,unsigned long waitTime_ms);
	E15_queue_item * (*RemoveHead)(E15_queue * ,unsigned long waitTime_ms);
	E15_queue_item * (*RemoveTail)(E15_queue * ,unsigned long waitTime_ms);

	//遍历队列并执行相关函数，当f 返回值非0时，表示终止遍历操作
	long (*each)(E15_queue * obj,int (*f)(void * obj,void * param), void * param);
	long (*Range)(E15_queue * obj,unsigned long z_order_index,int cnt,int (*f)(void * obj,void * param), void * param);

	//CXX
	void (* SetOnSwap)(E15_queue* itf,void (*f)(void * ,void *));
	E15_queue_item * (*RemoveHead2)(E15_queue * ,unsigned long waitTime_ms,unsigned long *cnt);
	long (*each2)(E15_queue * obj,int (*f)(void * obj,void * param,int isLast), void * param);
}E15_queue_;


#ifdef __cplusplus
 }
#endif

#endif
