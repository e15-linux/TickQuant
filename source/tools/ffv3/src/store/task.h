#ifndef __Task_H
#define __Task_H

#include "E15_queue.h"
#include "E15_string_array.h"

#include "instrument_mgr.h"
#include "dia_base.h"

#include "depth_load_req.h"

typedef enum
{
	DepthLoaderMsg_TimerTriger = 0,
	DepthLoaderMsg_SetSpeed,
	DepthLoaderMsg_SetRange,
	DepthLoaderMsg_AddTask,
	DepthLoaderMsg_AddTaskAll,
	DepthLoaderMsg_AddTaskMain,
	DepthLoaderMsg_AddTaskMain2,
	DepthLoaderMsg_DepthLoadOk,
	DepthLoaderMsg_DominantList,
	DepthLoaderMsg_DominantList2,
	DepthLoaderMsg_PrintInstrument,
	DepthLoaderMsg_SetCsv,

}DepthLoaderMsg;

class DepthPushTask ;


class InstrumentTaskRef;

class InstrumentTaskReal : public E15_QueueItem 
{
public:
	E15_QIF_Instrument * ins;

	unsigned int day_start; //任务截止日期
	unsigned int day_finish; //任务截止日期

	unsigned int day_current;
public:
	InstrumentTaskReal();
	~InstrumentTaskReal();

};

class InstrumentTask : public E15_QueueItem
{
public:
	unsigned long depth_cnt;
	DepthPushTask * owner;
	
	E15_QIF_Instrument * ins;

	unsigned int day_start;
	unsigned int day_finish;

	E15_Queue * sub_list;
	InstrumentTaskReal * current_sub;

	DepthLoaderCache * sending; //待发送的数据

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

	E15_Queue * m_sub_map; //子任务的mapinfo;
	InstrumentTask *  find_task(const char * id);

	int dominant;

	long long need_send_cnt;
	int is_csv;

	E15_Id req_user;
	E15_Id req_obj;
	int    req_task_last;
	int    req_task_index;
	long long task_tick_cnt;

public:
	DepthPushTask();
	virtual ~DepthPushTask();
};

#endif
