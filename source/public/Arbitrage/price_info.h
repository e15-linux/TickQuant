#ifndef __Price_Info_H
#define __Price_Info_H

#include "E15_queue.h"

#include "stock_data.h"
#include "instrument_mgr.h"

class PriceItem : public E15_QueueItem
{
public:
	union
	{
		struct
		{
			long long price;
			long long ask;
			long long bid;
		};
		long long p[3];
	};
	long long old_ask;
	long long old_bid;

	long long upper; //涨停
	long long lower; //跌停

	int vol_ask;
	int vol_bid;
	unsigned int nTime;
	unsigned int nTradingDay;

	unsigned long index;
	E15_StockDataUUID dt;
public:
	PriceItem();
	virtual ~PriceItem();


};


class Arbitrage_Instrument : public E15_QueueItem
{
public:
	union
	{
		struct
		{
			E15_QIF_Instrument * ins1;
			E15_QIF_Instrument * ins2;
		};
		E15_QIF_Instrument * ins[2];
	};
	PriceItem price;	//价格信息
	const char * product;
public:
	Arbitrage_Instrument();
	virtual ~Arbitrage_Instrument();
};


#endif
