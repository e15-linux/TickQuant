#ifndef __Trade_Task_H
#define __Trade_Task_H

#include "E15_queue.h"
#include "E15_map.h"

#include "stock_data.h"
#include "E15_zip.h"

#include "instrument_mgr.h"

class Trader_UserTask;

class Trader_Item;

class Trader_OrderItem;
class InstrumentUserDataBundle;
class E15_ArbitrageTrade;
class E15_ArbitrageTradeRef;

//任务分成临时任务(只对本次order有效)和session任务（完整匹配开平仓）
class Trader_UserTask : public E15_QueueItem
{
public:
	const char * user;
	InstrumentUserDataBundle * bundle;
	unsigned int TradingDay; //交易日，用于平仓判断
	TradeTaskRequest2  req;//请求的信息

	TradeTaskStatus  pos;
	TradeTaskCallback callback;
//	long long 	task_price;		//任务开仓价位

	Trader_OrderItem * open_order; //开仓订单
	E15_String uuid_fmt;

	E15_Queue * position;
	E15_Queue * delay_order;
	E15_Queue * order_list;

	int reopen_cnt;

	int arbitrage;

	E15_ArbitrageTrade * ar_trade;
	E15_ArbitrageTrade * ar_ref;

	int user_temp;

public:

	void RemoveHash(const char * sys_id );
	int is_close_finish();
	int is_open_finish();

	int close_volume_available();

	//void UpdatePosition();

public:
	Trader_UserTask();
	virtual ~Trader_UserTask();
};


class ReTryTask : public E15_QueueItem
{
public:
	TradeUUID2  uid;
	unsigned int tradingDay;
	union
	{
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
	int is_timer_retry;
public:
	ReTryTask()
	{
		is_timer_retry = 0;
		tradingDay = 0;
	}
};


#endif
