#ifndef __Callback_Obj_H
#define __Callback_Obj_H

#include "E15_queue.h"
#include "E15_string.h"

#include "dia_base.h"
#include "E15_strategy_module.h"
#include "E15_quote_api.h"

class E15_DiaCallback
{
public:
	InstrumentUserInfo * si;
	E15_Queue * data;		//图表
	E15_Queue * old;		//图表旧的数据

	int history_flag;
public:
	E15_DiaCallback();
	virtual ~E15_DiaCallback();

	DiaItem * GetItem(DiaType * dt,unsigned long long uuid);
	DiaItem * PeekItem(DiaType * dt,unsigned long long uuid);

	void  Clear();
private:
	DiaItem * cur;
};

class InstrumentStrategyInfo;
class E15_StrategyCallback
{
public:
	E15_StrategyCallback(){si = 0;depth=0;};
	~E15_StrategyCallback(){};

public:
	InstrumentUserInfo * si;
	MarketDepthData2 * depth;
};

class StrategyCallbackInfo
{
public:
	E15_StrategyBundle	* bundle;
	E15_StrategyCallback * cb;

public:
	StrategyCallbackInfo();
	virtual ~StrategyCallbackInfo();
};

class InstrumentUserInfo
{
public:
	struct
	{
		E15_DiaBundle	* bundle;
		E15_DiaCallback cb;
	}dia;

	StrategyCallbackInfo * strategy[1024];
	E15_StrategyBundle	* bundle[1024];
	int bundle_cnt;
	E15_Queue * m_pos_free; //持仓信息对象的存放处
	long long price;

	int is_need;
public:
	InstrumentUserInfo();
	virtual ~InstrumentUserInfo();

};

void Delete_InstrumentUserInfo(void * );

class E15_TradeUserCallback : public E15_QueueItem
{
public:
	E15_TradeUserCallback();
	virtual ~E15_TradeUserCallback();

public://
	int selected;

	E15_TradeUser * user;
	E15_Value strategy_info;
	E15_StrategyTriger		*strategy_triger;		//策略信号响应,下单/显示
	E15_StrategyPluginObj   * plugin;

	E15_Queue * tasks;	//当前正进行的开仓任务
	E15_Queue * orders;	//当前所有挂单
	E15_Queue * position;	//持仓列表
	E15_Queue * print_task;
	E15_Queue * print_order;
	struct
	{
		E15_Value position;
		E15_Value task;
	}json_cache;

	unsigned int im_day;
	unsigned int im_ms;

	int followed ;
};

struct InitTradeCallbackParams
{
	E15_StrategyModule * strategy;
	E15_TradeUserCallback * cb;
	E15_QIF_Instrument * ins;
};

int InitTradeCallback(E15_TradeUserCallback * cb,InitTradeCallbackParams * p);
int InitInsTradeCB(E15_QIF_Instrument * ins,InitTradeCallbackParams * p);

class InstrumentInitEvt : public E15_Object
{
public:
	const E15_QIF_Instrument * trade_ins;
	E15_Event * e;
	const E15_QIF_DepthData * depth;
	E15_QIF_Instrument * ins;
public:
	InstrumentInitEvt();
	virtual ~InstrumentInitEvt();
};

class DepthEvt : public E15_Object
{
public:
	E15_QIF_Instrument * ins;
	E15_QIF_DepthData * depth;
public:
	DepthEvt();
	virtual ~DepthEvt();
};

class TS_PrintItemRef;

class TS_PrintItem : public E15_QueueItem
{
public:
	E15_String display;
	TS_PrintItemRef * ref;

public:
	TS_PrintItem();
	virtual ~TS_PrintItem();
};

class TS_TaskItem : public TS_PrintItem
{
public:
	E15_TradeUser * user;
	E15_QIF_Instrument * ins;
	TradeUUID2 uuid;
	int open_complete;

	int Direct;			//1:多仓，-1:空仓
	int Task_Volume;	//下单总量
	int Volume_Opened;	//已开仓总量
	int Volume_Closed;	//已经平仓
	int Volume_Closing; //平仓中(挂单)
	long long order_price;	//下单价格
	long long task_open_price;	//成交均价
	long long task_close_price;
	const char * uuid_fmt;

public:
	TS_TaskItem(){};
	virtual ~TS_TaskItem(){};
};



class TS_OrderItem : public TS_PrintItem
{
public:
	E15_TradeUser * user;
	E15_QIF_Instrument * ins;
	TradeUUID2 uuid;//对应任务ID
	union
	{
		//本地编号
		struct
		{
			long FrontID;
			long SessionID;
			long OrderRef;
		};
		union
		{
			long order_id[3];
			long sid[3];
		};
	};

	short open_close;
	short dir; //

	long long price;
	E15_String price_str;
	int VolumeTotalOriginal;
	int VolumeTraded;
	unsigned int order_day;		//报单日期
	unsigned int order_time;	//报单时间

	int is_cancel;
	E15_String OrderSysID;
public:
	TS_OrderItem();
	virtual ~TS_OrderItem();
};

class TS_PrintItemRef : public E15_QueueItem
{
public:
	union
	{
		TS_PrintItem * item;
		TS_TaskItem *  task;
		TS_OrderItem * order;
	};
public:
	TS_PrintItemRef(TS_PrintItem * it);
	virtual ~TS_PrintItemRef();
};

class TS_PositionItem : public E15_QueueItem
{
public:
	E15_TradeUser * user;
	E15_QIF_Instrument * ins;
	const InstrumentTradeInfoByUser * info;
	int vol;
	HistoryPositionInfo pre;	//昨仓
	HistoryPositionInfo today;	//今仓
public:
	TS_PositionItem(){};
	virtual ~TS_PositionItem(){};
};




#endif
