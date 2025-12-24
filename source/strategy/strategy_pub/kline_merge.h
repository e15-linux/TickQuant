#ifndef __Kline_Merge_H
#define __Kline_Merge_H

#include "E15_queue.h"

#include "stock_data.h"

#include "kline_data.h"

class MergeKlineInfo : public E15_QueueItem
{
public:
	E15_StockDataUUID uuid;
	long long top;
	long long bottom;
	long	  vol; //成交量

	int trend;
	int dir;
	unsigned int index;

	int need_merge;

	int twins;

private:
	MergeKlineInfo();
	virtual ~MergeKlineInfo();

	friend class MergeKline;
};


class MergeKline
{
public:
	MergeKline();
	~MergeKline();

public:
	void Init(int up,int down);

	int CheckPrice(long long price);
	int CheckPrice(MarketDepthData2 * depth); //检查当前趋势是否终结
	MergeKlineInfo *  Update(long long uuid,DiaKline * kline,long vol);

private:
	MergeKlineInfo * Update(long long uuid,long long top,long long bottom,long vol);
	MergeKlineInfo * realUpdate(long long uuid,long long top,long long bottom,long vol);

	MergeKlineInfo * doUpdateUp(long long uuid,long long top,long long bottom,long vol);
	MergeKlineInfo * doUpdateDown(long long uuid,long long top,long long bottom,long vol);

	MergeKlineInfo * ResetUp(long long uuid,long long top,long long bottom,long vol);
	MergeKlineInfo * ResetDown(long long uuid,long long top,long long bottom,long vol);

private:
	void CheckSpliteUp(MergeKlineInfo * k);
	void CheckSpliteDown(MergeKlineInfo * k);

	void doSpliteUp(MergeKlineInfo * k);
	void doSpliteDown(MergeKlineInfo * k);

public:
	struct
	{
		E15_Queue *list;	//用来计算趋势和平均价格
		MergeKlineInfo * tail;
		long long avg;
		int limit;
		long long top;
		long long bottom;
		E15_StockDataUUID uuid; //第一根K线的uuid
	}up,down;

	int trend;

	StrategyKlineAvg avg;
};

#endif
