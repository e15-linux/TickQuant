#pragma once

#include "E15_queue.h"
#include "E15_string_array.h"

#include "stock_data.h"
#include "instrument_mgr.h"
#include "dia_base.h"
#include "depth_load_req.h"

typedef enum
{
	DepthLoaderMsg_TimerTriger = 0,
	DepthLoaderMsg_SetSpeed,
	DepthLoaderMsg_SetRange,
	DepthLoaderMsg_AddInsTask,
	DepthLoaderMsg_AddProductTask,
	DepthLoaderMsg_AddProductDominant,
	DepthLoaderMsg_AddTaskAll,
	DepthLoaderMsg_DepthLoadOk,
	DepthLoaderMsg_SetParallelism,
	DepthLoaderMsg_UpdateDominant,
}DepthLoaderMsg;

class DepthPushTask ;

class InstrumentTaskRef;

class ProductInfo;
class InstrumentTask : public E15_QueueItem
{
public:
	unsigned long depth_cnt;
	DepthPushTask * owner;

	E15_QIF_Instrument * ins;		//真正的合约
	E15_QIF_Instrument * task_ins; //发起任务的合约，可能是真正合约，也可能是主连

	unsigned int day_current;
	unsigned int day_finish; //任务截止日期

	DepthLoaderCache * sending;//待发送的数据
	
	DepthLoaderParam loader;
	InstrumentTaskRef * m_ref;
	unsigned int map_id;

	InstrumentTask();
	virtual ~InstrumentTask();
};

class InstrumentTaskRef : public E15_QueueItem
{
public:
	InstrumentTask * task;
};


class ProductInfo
{
public:
	int market;
	const char * product; //产品
	const char * name;
	const char * exchange;//市场SH;SZ;DCE...
	long price_tick;    //每跳数值,原始值的10000倍，避免浮点运算
	long Multiple;      //合约乘数
	E15_InstrumentType   product_type;
	E15_ExchangeId exchange_type;
};

void Delete_ProductInfo(void * o);


class DepthPushTask : public E15_QueueItem
{
public:

	E15_String * id_cmd;
	unsigned long depth_cnt;
	E15_StringArray id_list;
	unsigned int seq; //任务流水号
	int  status; //任务状态
	unsigned int day1; //任务开始日期
	unsigned int day2; //任务截止日期
	E15_Queue * m_data; //待发送的合约列表

	E15_Queue * m_depth; //待发送的合约列表

	InstrumentTaskRef * current; //当前要发送的数据
	unsigned int m_ParalleIndex ;

	E15_Queue * m_sub_map; //子任务的mapinfo;
	InstrumentTask *  find_task(const char * id);
public:
	DepthPushTask();
	virtual ~DepthPushTask();
};
