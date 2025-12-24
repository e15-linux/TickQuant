#ifndef _Position_H_
#define _Position_H_

#include "E15_map.h"

#include "E15_queue.h"
#include "E15_tree.h"
#include "E15_value.h"

#include "stock_data.h"

class InstrumentQuoteInfo;

//策略的持仓信息
class StrategyPositionItem : public E15_QueueItem
{
public:
	TradeUUID2  uuid;
	unsigned int volume;
	long long 	price; //开仓价
	int 		dir;		//多空

	InstrumentQuoteInfo * ins;
	E15_Id resid;

	E15_Value uuid_fmt;

public:
	StrategyPositionItem();
	virtual ~StrategyPositionItem();
};

class StrategyPositionById : public E15_QueueItem
{
public:
	E15_Intmap  *m_hash; //根据交易uuid来查找
	InstrumentQuoteInfo * price;
	StrategyPositionById();
	virtual ~StrategyPositionById();
};

struct PositionVPInfo
{
	long long 		buy_price;//多仓平均价
	int  			volume_buy;//多仓总量

	long long 		sell_price;//空仓平均价
	int  			volume_sell;//空仓总量
};

struct PostionProfitCache
{
	long long settlement;
	long long total;
	long long margin;
	int is_change;
};

class PositionItem : public E15_QueueItem
{
public:
	InstrumentQuoteInfo * price;

	PositionVPInfo today;	//今仓
	PositionVPInfo pre;		//昨仓

	PostionProfitCache cache; //中间计算的数据

	PositionItem();
	virtual ~PositionItem();
};

#endif
