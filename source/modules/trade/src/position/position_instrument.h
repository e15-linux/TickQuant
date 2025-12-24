#ifndef __Position_Instrument_H
#define __Position_Instrument_H

#include "E15_queue.h"
#include "instrument_mgr.h"
#include "E15_trade.h"

class Trader_Position : public E15_QueueItem
{
public:
	E15_String 		TradeID;
	long long  		price;	//价格
	unsigned long 	volume;	//量
	union
	{
		struct
		{
			unsigned int 	date;		//成交日期
			unsigned int 	time;		//成交时间
		};
		long long daytime;
	};
public:

	Trader_Position(){};
	virtual ~Trader_Position(){};
};

class InstrumentUserDataBundle;
class Trader_History;
class HistoryPosRef : public E15_QueueItem
{
public:
	InstrumentUserDataBundle * item;
	Trader_History * history;

public:
	HistoryPosRef();
	virtual ~HistoryPosRef();
};

class Trader_HistoryPosition : public E15_QueueItem
{
public:
	union
	{
		struct
		{
			unsigned int 	date;		//成交日期
			unsigned int 	time;		//成交时间
		};
		long long daytime;
	};
	long long  		price;	//价格
	long 			volume;	//量
	unsigned long long TradeID;
public:
	Trader_HistoryPosition();
	virtual ~Trader_HistoryPosition();
};

class Trader_History : public E15_QueueItem
{
public:
	E15_Queue * m_buy_pre; //多仓列表
	E15_Queue * m_sell_pre;//空仓列表

	E15_Queue * m_buy_today; //多仓列表
	E15_Queue * m_sell_today;//空仓列表

	TradePosition * pos;
	HistoryPosRef * ref;

	long long settlement;
	long long total;
	long long margin;

	void PutBuyToday(Trader_HistoryPosition * pos);
	void PutBuyPre(Trader_HistoryPosition * pos);
	void PutSellToday(Trader_HistoryPosition * pos);
	void PutSellPre(Trader_HistoryPosition * pos);

public:
	Trader_History(TradePosition * pos);
	virtual ~Trader_History();

};


class E15_Zip;
class E15_String;
//加载历史数据(开平仓)
struct HistoryLoadParams
{
	E15_Zip * zip;
	E15_String * s;
	long long profit;
	long 	  cnt;
};

#endif
