#ifndef __Kline_Average_H
#define __Kline_Average_H

#include "dia_base.h"

class KAV_HistoryItem ;

class KAverageTag : public DiaTag
{
public:
	virtual void DumpPrivate(E15_String * buffer) const; //继承对象的数据输出
	DiaTrend trend;
public:
	KAverageTag();
	virtual ~KAverageTag();
};

class E15_dia_plugin_API K_AverageHandler : public DiaHandler
{
public:
	K_AverageHandler();
	virtual ~K_AverageHandler();

	virtual void Reset();
	virtual void Init(E15_ContractInfo *ins,DiaType * driver,DiaType * self,DiaHistoryNeed * history); //初始化，生成对应的合约数据，加载历史数据等操作
	virtual DiaData * OnData(DiaDriverData * driver);

private:

	E15_Deque m_cache; //根据需要来缓存数据

	__int64 total_price;

	KAverageTag * m_tag;

	DiaTrend m_trend;
	long long m_tag3[3]; //最近3个数据，用来计算趋势和速率
	KAV_HistoryItem * m_last;


};


#endif
