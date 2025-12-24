#ifndef __Kline_E_Average_H
#define __Kline_E_Average_H

#include "dia_base.h"

class KAV_HistoryItem ;

class EAverageTag : public DiaTag
{
public:
	virtual void DumpPrivate(E15_String * buffer) const; //继承对象的数据输出
	DiaTrend trend;
public:
	EAverageTag();
	virtual ~EAverageTag();
};

class E15_dia_plugin_API E_AverageHandler : public DiaHandler
{
public:
	E_AverageHandler();
	virtual ~E_AverageHandler();

	virtual void Reset();
	virtual void Init(E15_ContractInfo *ins,DiaType * driver,DiaType * self,DiaHistoryNeed * history); //初始化，生成对应的合约数据，加载历史数据等操作
	virtual DiaData * OnData(DiaDriverData * driver);

private:

	EAverageTag * m_tag;
	int k_cnt;
};


#endif
