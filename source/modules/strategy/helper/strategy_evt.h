#ifndef __Strategy_Evt_H
#define __Strategy_Evt_H

#include "E15_value.h"
#include "E15_dispatch.h"

#include "E15_strategy.h"
#include "dia_base.h"

class InstrumentStrategyInfoRef : public E15_QueueItem
{
public:
	InstrumentStrategyInfo * info;

public:
	InstrumentStrategyInfoRef(){};
	virtual ~InstrumentStrategyInfoRef(){};
};

class E15_DepthZipApi;

class E15_StrategyModuleEvent : public E15_Object
{
public:
	E15_Queue * info_list;
	E15_String * data;

	E15_Value * t;
	DiaItem * dia;

//	MarketDepthData * tick;
	DiaType * dt;
	int mode;
	int history_flag;

	DiaTypeMap *m_type_src;//原始的type描述
	DiaTypeMap *m_driver;

	int min_block_item_cnt;
public:
	E15_StrategyModuleEvent();
	virtual ~E15_StrategyModuleEvent();
};

class E15_StrategyModuleEvent3 : public E15_Object
{
public:
	InstrumentStrategyInfo * info;
	E15_StrategyTriger * triger;
	TradeUUID2 uuid;

public:
	E15_StrategyModuleEvent3();
	virtual ~E15_StrategyModuleEvent3();
};

class E15_StrategyPythonSupport;

class E15_StrategyModuleDelObj : public E15_Object
{
public:
	void * obj;
	void (*func)(void * );

	E15_Dispatch   		**dispatch;
	int cnt;
	int index;

public:
	E15_StrategyModuleDelObj();
	virtual ~E15_StrategyModuleDelObj();
};

class E15_StrategyPluginObjItem;
class E15_StrategyUserEvt : public E15_Object
{
public:
	E15_StrategyPluginObjItem * pi;
	E15_TradeUser * user;
	ExchangeTimeStamp * sync_time;
	E15_StrategyBundle * bundle;
	TradePosition * position;
	long long price;
	int Trade_Volume;
	TradeTaskCallback *cb;
	E15_Id id;
public:
	E15_StrategyUserEvt(E15_StrategyPluginObjItem * item);
	virtual ~E15_StrategyUserEvt();
};

class E15_ProductInsStatusEvt : public E15_Object
{
public:
	E15_StrategyPluginObjItem * pi;
	E15_String id;
	int status;
	unsigned int day;
	unsigned int hhmiss;
public:
	E15_ProductInsStatusEvt(E15_StrategyPluginObjItem * item);
	virtual ~E15_ProductInsStatusEvt();
};


class E15_StrategyAdminEvt : public E15_Object
{
public:
	E15_String * cmd;
	E15_Queue * plugins;
	int thread_index;

public:
	E15_StrategyAdminEvt(E15_String * s);
	virtual ~E15_StrategyAdminEvt();
};


class TradeTimeRangeNode : public E15_QueueItem
{
public:
	TradeTimeRange range;
public:
	TradeTimeRangeNode();
	virtual ~TradeTimeRangeNode();
};

class TradeTimeRangeGroup : public E15_QueueItem
{
public:
	StrategyTradeTimeInfo * info;
public:
	void AddRange(TradeTimeRange * r);
	void CheckTime(unsigned int t);
public:
	TradeTimeRangeGroup(const char * name);
	virtual ~TradeTimeRangeGroup();

private:
	const TradeTimeRange *TradeTimeRange_Calc(const TradeTimeRange * range ,unsigned int t,TradeTimeType & tt);

	StrategyTradeTimeInfo m_info;
	TradeTimeRange *range[5];
	int range_cnt;

	TradeTimeRange  disable;

	TradeTimeType pre_state;
	const char * g_name;
};

#endif
