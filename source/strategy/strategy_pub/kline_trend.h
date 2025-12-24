#ifndef __Kline_Trend_H
#define __Kline_Trend_H

#include "E15_queue.h"
#include "stock_data.h"

class KlineTrend
{
public:
	KlineTrend();
	~KlineTrend();

public:

	void Init(int left,int right);

	long long UpdateUp(long long top,long long bottom);
	long long UpdateDown(long long top,long long bottom);

	long long Top();
	long long Bottom();

	int CheckUpBreak(long long price);
	int CheckDownBreak(long long price);


	E15_Deque left; 	//计算平仓价
	E15_Deque right; 	//计算平仓价

	long long left_high;
	long long right_high;

	long long GetStopPrice();

	long long GetProfitBackLimit();
	unsigned int index;

private:
	long long price_left;
	long long price_right;



};


#endif
