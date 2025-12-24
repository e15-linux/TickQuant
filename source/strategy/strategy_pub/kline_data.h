#ifndef __Kline_Data_H
#define __Kline_Data_H

#include "E15_queue.h"


class StrategyKlineInfo : public E15_QueueItem
{
public:
	long long Amplitude;	//振幅
	long	  vol; //成交量
	int type;	//> 0, red < 0 ,green

	long long top;
	long long bottom;

public:
	StrategyKlineInfo();
	virtual ~StrategyKlineInfo();

};


class StrategyKlineAvg
{
public:
	StrategyKlineAvg();
	~StrategyKlineAvg();

public:
	void Init(int cnt,int del = 0);
	StrategyKlineInfo * Update(StrategyKlineInfo * info);

	void Clear();
public:
	struct AvgInfo
	{
		E15_Deque data; //计算k线振幅和成交量的均值
		long long Amplitude;
		long volume;
		long long AvgA;
		long AvgV;

		long RedV;		//红K线的量
		long GreenV;	//绿K线的量
	}latest,pre;

	int del_flag;

private:
};

#endif
