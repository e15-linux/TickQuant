#ifndef __Depth_Copy_Server_H
#define __Depth_Copy_Server_H

#include "task.h"
#include "E15_dispatch.h"
#include "E15_server.h"
#include "stock_history.h"
#include "E15_zip.h"
#include "E15_value.h"
#include "instrument_mgr.h"

#include "store_engine.h"
#include "zip_store_api.h"
#include "broker_ctrl.h"

class E15_Tree ;
class DepthLoader;

#define Max_Load_Threads 8

class Depth_Copy : public E15_Server
{
public:
	Depth_Copy();
	virtual ~Depth_Copy();

public:
	/* server callback */
	virtual int OnOpen(E15_ServerInfo * info,E15_String *& json);
	virtual int OnClose(E15_ServerInfo * info);
	virtual void OnRequest(E15_ServerInfo * info,E15_ServerRoute * rt,E15_ServerCmd * cmd,E15_String *& data);
	virtual void OnResponse(E15_ServerInfo * info,E15_ServerRoute * rt,E15_ServerCmd * cmd,E15_String *& data) ;
	virtual void OnNotify(E15_ServerInfo * info,E15_ServerRoute * rt,E15_ServerCmd * cmd,E15_String *& data);

	void AddSubTask(DepthPushTask * task,E15_QIF_Instrument * pstock ,int warning = 0);
	virtual void OnTimer(E15_ServerInfo * info,E15_TimerInfo*ti,E15_ServerCmd * cmd,E15_String *& data);
	virtual void OnSelfCall(E15_ServerInfo * info,E15_ServerCmd * cmd,E15_Object * data);
private:
//	E15_Dispatch 		* m_dispatch;
//	DepthLoader * m_loader; //行情数据加载处理器

	E15_Dispatch 	* m_dispatch[Max_Load_Threads];
	DepthLoader * 	m_loader[Max_Load_Threads]; //行情数据加载处理器	//4线程同时加载

	E15_Queue * m_task;

	void doTimerDriver(int print_flag);

	void doSend(E15_DepthZipBlock *& depth,int print_flag);

	void StartTask(DepthPushTask * task);
	void doAddTask(E15_String *& data,unsigned int day1 = 0,unsigned int day2 = 0);
	void doSpliteTask(E15_String *& data,unsigned int day1 ,unsigned int day2 );

	void doAddTaskP(E15_String *& data,unsigned int day1 = 0,unsigned int day2 = 0);
	void doSpliteTaskP(E15_String *& data,unsigned int day1 ,unsigned int day2 );
	void doAddTaskAll(unsigned int day1 = 0,unsigned int day2 = 0);
	void CreateTaskByDay(unsigned int day1,unsigned int day2);

	void UpdateLoadStatus(InstrumentTask * task);
	int CheckSecondLoader(InstrumentTask * task);
	int doCheckSecondLoader(InstrumentTask * task);
	unsigned int m_day_s;
	unsigned int m_day_e;

	unsigned int m_task_seq;

	long CalcSpeedTimer();
	//速率控制

	long m_speed_limit; //在交易时间，对速度进行限制
	long m_speed ;
	long m_timer_ms;
	long m_real_ms;
	E15_Id   				 m_timer_id;

	unsigned long  m_speed_multi;
	unsigned int   m_speed_adjust;

	E15_InstrumentCache * m_stock;
	E15_Value m_instrument_list;
	E15_String     m_instrument_buffer; //合约列表的序列化数据
	E15_Zip 			m_zip_src;
	E15_Zip 			m_zip_save;
	int need_re_zip;

	DepthPushTask * m_current; //正再发送的任务

	E15_Queue * m_instrument_info; //所有合约的信息

	E15_DepthStore * m_store;	//目标
	E15_StoreEngine m_engine;

	int doLoadDepth(InstrumentTask *task);

	void doSetSpeed(long speed);
private:
	unsigned long long  m_elapse;
	unsigned int m_Parallelism;

	E15_BrokerCtrl * time_ctrl;
};

#endif
