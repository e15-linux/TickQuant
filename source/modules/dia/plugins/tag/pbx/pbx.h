#ifndef __PBX_H
#define __PBX_H

#include "dia_base.h"

class PBX_ValItem ;

class PBXTag : public DiaTag
{
public:
	virtual void DumpPrivate(E15_String * buffer) const; //继承对象的数据输出
	DiaTrend trend;
public:
	PBXTag();
	virtual ~PBXTag();
};

class E15_dia_plugin_API PBXHandler : public DiaHandler
{
public:
	PBXHandler();
	virtual ~PBXHandler();

	virtual void Reset();
	virtual void Init(E15_ContractInfo *ins,DiaType * driver,DiaType * self,DiaHistoryNeed * history); //初始化，生成对应的合约数据，加载历史数据等操作
	virtual DiaData * OnData(DiaDriverData * driver);

private:

	E15_Deque m_cache; //根据需要来缓存数据

	PBXTag * m_tag;

	DiaTrend m_trend;
	long long m_tag3[3]; //最近3个数据，用来计算趋势和速率
	PBX_ValItem * m_last;

	long long ema; //收盘价的M1日指数移动平均;
	long long ma2; //收盘价的M1*2日简单移动平均;
	long long sum_ma2;

	long long ma4; //收盘价的M1*4日简单移动平均;
	long long sum_ma4;
	long long pbx;

	E15_Deque m_cache2;
	E15_Deque m_cache4;

	long 	  pbx_param;
};


#endif
