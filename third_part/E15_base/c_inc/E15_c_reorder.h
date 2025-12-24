#ifndef __E15_c_reorder_H
#define __E15_c_reorder_H

#include "E15_c_object.h"


#ifdef __cplusplus
extern "C" {
#endif

//无创建参数
E15_object_oitf(E15_reorder)

typedef struct E15_reorder_ * E15_reorder;

typedef struct E15_reorder_
{
	void (*Init)(E15_reorder * obj,int size, void (*)( void * ),int max_wait );//初始化缓冲大小，对象删除函数,最大延迟数

	void (*SetFirstSeq)(E15_reorder * obj,unsigned int seq); //可以设置期望收到或者发送的第一个seq
	void (*SetMaxwait)(E15_reorder * obj,int maxwait);//设置最大延迟数(对于接收缓冲有用)

	//用作voip等流媒体数据接收缓冲，对于允许丢包以及本地补偿的情况,如果data == 0,追加到末尾,返回值大于0才成功（data)被使用
	int (*CacheItem)(E15_reorder * obj,unsigned int seq, void * data,int discard );
	//从缓冲区接收数据，cache_size表示队列中需要等待的数据数量,当数据个数小于cache_size时，不返回数据
	void * (*GetItemWait)(E15_reorder * obj,unsigned int * seq,int cache_size,int * wait_flag );


	//用作重要数据传输的接收，保证数据完整性，必须网络重传来确保数据完整性
	int (*SafeCache)(E15_reorder * obj,unsigned int seq, void * data);//
	void * (*SafeGet)(E15_reorder * obj,unsigned int * seq); //获得有效数据
	unsigned int (*GetNok)(E15_reorder * obj); //当前正期待的数据的seq

	//完整性数据传输的发送控制
	int (*SafeWait)(E15_reorder * obj,unsigned int * seq,void * data);// 自动排到最大序列号
	unsigned int (*GetNck)(E15_reorder * obj); //获取当前最新未ack数据的seq)

	//on_data 返回1，表示data已经被上层代码处理掉，无须底层调用delete动作
	int (*Ack)(E15_reorder * obj,unsigned int seq,int (*on_data)(unsigned int seq,void * data,void * params),void * params );//对序列号 在seq之前（含seq) 的数据进行确认
	unsigned int (*GetSendSeq)(E15_reorder * obj); //获取下一个发送数据的seq
	int (*IsEmpty)(E15_reorder * obj); //是否有未确认的发送数据
	int (*IsFull)(E15_reorder * obj); //是否有未确认的发送数据
	void * (*PeekData)(E15_reorder * obj,unsigned seq); //是否有未确认的发送数据

    //处理所有发送缓存的数据,比如重发等
	void (*each)(E15_reorder * obj, int (*on_data)(unsigned int seq,void * data,void * params),void * params );

	void (*each_nok)(E15_reorder * obj, int (*on_data)(unsigned int seq,void * data,void * params),void * params );

}E15_reorder_;

#ifdef __cplusplus
}
#endif

#endif

