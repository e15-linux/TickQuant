#ifdef Enable_StrategyMACD

#ifndef __Triangle_MACD_H
#define __Triangle_MACD_H

#include "E15_queue.h"
#include "stock_data.h"

class StrategyMACDInfo : public E15_QueueItem
{
public:
	int type;	//> 0, red < 0 ,green
	unsigned int cnt;

	long long diff;
	long long dea;

	long long topk_max;
	long long topk_min;

	long long k_left;
	long long k_right;

	long long dea_right;

public:
	StrategyMACDInfo();
	virtual ~StrategyMACDInfo();

};


class StrategyMACD_Mgr
{
public:
	StrategyMACDInfo * Update(MarketAnalyseKline * kdata);
public:
	StrategyMACD_Mgr();
	virtual ~StrategyMACD_Mgr();

	StrategyMACDInfo * GetLatest();

private:
	void InitCurrent(MarketAnalyseKline * kdata);
	StrategyMACDInfo * doUpdate(MarketAnalyseKline * kdata);
	StrategyMACDInfo * macd;
	E15_Queue * tri;
};


#endif

#endif
