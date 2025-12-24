#ifndef __Trade_Data_H
#define __Trade_Data_H

#include "E15_queue.h"
#include "E15_pool.h"

#include "E15_log.h"

#include "E15_trade_api.h"
#include "trade_record.h"
#include "trade_limit.h"

class RateQueryDelayItem;
class ProductUserDataBundle;
class InstrumentUserDataBundle;

class MarginCommisionQueryTask : public E15_Object
{
public:
	MarginCommisionQueryTask()
	{
		Reset();
	}
	virtual ~MarginCommisionQueryTask()
	{
		Reset();
	}
	virtual void Reset()
	{
		query_type = 0;
		qry_id = "";
		trading_day = 0;
		item = 0;
		bundle.product = 0;
		bundle.ins = 0;
	}

public:
	int query_type;
	const char * qry_id ;
	unsigned long trading_day;
	RateQueryDelayItem * item;
	struct
	{
		ProductUserDataBundle * product;
		InstrumentUserDataBundle * ins; //按合约查询时，直接赋值
	}bundle;
};


class RateQueryDelayItem : public E15_QueueItem
{
public:
	E15_Id task_id;
	MarginCommisionQueryTask * task;

	RateQueryDelayItem()
	{
		task = 0;
	}
	virtual ~RateQueryDelayItem(){};
	
};

#endif


