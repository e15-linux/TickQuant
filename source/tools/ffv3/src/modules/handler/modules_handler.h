#ifndef __Modules_Handler_H
#define __Modules_Handler_H

#include "E15_dispatch.h"
#include "E15_value.h"

#include "modules_msg.h"
#include "tick_store.h"
#include "task.h"

class E15_StockModuleBundle;

class AppModulesHandler : public E15_DispatchHandler
{
public:
	virtual long OnMessage(E15_Msg * msg);
public:
	AppModulesHandler(E15_StockModuleBundle * m);
	virtual ~AppModulesHandler();

	E15_StockModuleBundle * modules;
private:
	long OnUserMsg(E15_Msg * msg);
	long OnDepthMsg(E15_Msg * msg);
	long OnDiaMsg(E15_Msg * msg);
	long OnStrategyMsg(E15_Msg * msg);
	long OnHttpMsg(E15_Msg * msg);

private:
	int task_state; //如果正在测试中，不能启动新的测试
	int pause_flag;

	unsigned int m_task_seq;
	E15_Queue * 	m_task;
	DepthPushTask * m_current; //正再发送的任务
	long long task_tick_cnt;
	
	void StartBacktest();
	void StopBacktest();

	void doSpliteTask(E15_String * data);
	void AddSubTask(DepthPushTask * task,E15_QIF_Instrument * pstock ,int warning = 0);

	void StartTask(DepthPushTask * task);
	void StopTask(DepthPushTask * task);
	void UpdateLoadStatus(InstrumentTask * task);
	int CheckSecondLoader(InstrumentTask * task);
	int doCheckSecondLoader(InstrumentTask * task);
	TickStore   * m_store;
	MarketDepthFull depth_full;
	MarketDepthMinuteInfo minute;

	E15_DepthMinBlock * PeekDepthBlock(InstrumentTask * ptask);
	int handlerTick(E15_DepthMinBlock *& depth,int print_flag);
private:
	void OnTimer(E15_MsgTimer * info);
	void doSetSpeed(long speed);
	long CalcSpeedTimer();
	void doTimerDriver(int print_flag);
	
	E15_Id   				 m_timer_id;

	long m_timer_ms;
	long m_real_ms;

	long        m_speed;
	long 		m_speed_limit;
	unsigned long  m_speed_multi;
	unsigned int   m_speed_adjust;
	unsigned long long  m_elapse;

	int test_suspend;

	DiaDataTrigerDepthInfo triger_no_dia;
	MarketDepthFull depth_tail;
};

#endif
