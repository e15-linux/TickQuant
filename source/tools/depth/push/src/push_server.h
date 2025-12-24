#ifndef __Push_Server_H
#define __Push_Server_H

#include "E15_dispatch.h"
#include "E15_server.h"

#include "E15_zip.h"
#include "E15_value.h"

#include "dia_base.h"

#include "instrument_mgr.h"
#include "task.h"
#include "zip_store_api.h"

#include "store_engine.h"
#include "broker_ctrl.h"

class DepthLoader;

extern int Max_Load_Threads ;

class DepthPrintItem : public E15_QueueItem
{
public:
	MarketDepthBase2 base;
};

class Push_Server : public E15_Server
{
public:
	Push_Server();
	virtual ~Push_Server();

public:
	/* server callback */
	virtual int OnOpen(E15_ServerInfo * info,E15_String *& json);
	virtual int OnClose(E15_ServerInfo * info);
	virtual void OnRequest(E15_ServerInfo * info,E15_ServerRoute * rt,E15_ServerCmd * cmd,E15_String *& data);
	virtual void OnResponse(E15_ServerInfo * info,E15_ServerRoute * rt,E15_ServerCmd * cmd,E15_String *& data) ;
	virtual void OnNotify(E15_ServerInfo * info,E15_ServerRoute * rt,E15_ServerCmd * cmd,E15_String *& data);
	virtual void OnTimer(E15_ServerInfo * info,E15_TimerInfo*ti,E15_ServerCmd * cmd,E15_String *& data);
	virtual void OnSelfCall(E15_ServerInfo * info,E15_ServerCmd * cmd,E15_Object * data);
	void AddSubTask(DepthPushTask * task,E15_QIF_Instrument * pstock ,int warning = 0);

private:
	int m_recv_cnt;

	E15_Dispatch 	** m_dispatch;
	DepthLoader ** 	m_loader; //行情数据加载处理器	//4线程同时加载

	E15_Queue * 	m_task;

	void doTimerDriver(int print_flag);

	E15_ServerCmd m_notify_cmd;
	E15_Id m_notify_id;
	int doSend(E15_DepthZipBlock *& depth,int print_flag);

	void StartTask(DepthPushTask * task);
	void StopTask(DepthPushTask * task);

	void doAddTask(E15_String *& data,E15_ServerInfo * info,E15_ServerCmd * cmd);
	void doSpliteTask(E15_String *& data,E15_ServerInfo * info,E15_ServerCmd * cmd,unsigned int day1 ,unsigned int day2);


	// void doAddTask(E15_String *& data,int is_csv,unsigned int day1 = 0,unsigned int day2 = 0);
	// void doSpliteTask(E15_String *& data,unsigned int day1 ,unsigned int day2 ,int is_csv);
	void doAddTaskAll(unsigned int day1 = 0,unsigned int day2 = 0);
	void doAddTaskMain(unsigned int day1 = 0,unsigned int day2 = 0);
	void doAddTaskMain2(unsigned int day1 = 0,unsigned int day2 = 0);
	void CreateTaskByDay(unsigned int day1,unsigned int day2);
	void GetDominantByDay(unsigned int day,int minor = 0);
	void doAddTaskMainByDay(unsigned int day,E15_Value * list,int doninant_flag = 1);

	void UpdateLoadStatus(InstrumentTask * task);
	int CheckSecondLoader(InstrumentTask * task);
	int doCheckSecondLoader(InstrumentTask * task);
	void doCancelTask();

	unsigned int m_day_s;
	unsigned int m_day_e;

	unsigned int m_task_seq;

	long CalcSpeedTimer();
	//速率控制

	long m_speed ;
	long m_timer_ms;
	long m_real_ms;
	E15_Id   				 m_timer_id;

	unsigned long  m_speed_multi;
	unsigned int   m_speed_adjust;

	E15_InstrumentCache * m_cache;
	E15_Value 		m_instrument_list;
	E15_String     		m_instrument_buffer; //合约列表的序列化数据
	E15_Zip 			m_zip;
	int zip_method;

	DepthPushTask * m_current; //正再发送的任务

	void update_ins_list();
	int doLoadDepth(InstrumentTask *task);

	E15_String temp;

private:
	long m_speed_limit;
	void doSetSpeed(long speed);
	unsigned long long  m_elapse;

	void PrintInstrument(const char * cmd);
	DepthPrintItem * print_di;

	E15_StoreEngine csv_engine;
	E15_DepthStore * csv_store;

	int stop_status;

	E15_ServerCmd cmd_notify_proc;
	long long task_tick_cnt;
	E15_Value * notify_info;

	E15_BrokerCtrl * time_ctrl;
};


#endif
