#ifndef __K_Avg_Triangle_H
#define __K_Avg_Triangle_H

#include "dia_base.h"
#include "E15_queue.h"

class KAvgTriangleTag : public DiaTag
{
public:
	virtual void DumpPrivate(E15_String * buffer) const; //继承对象的数据输出
	virtual const char * GetPrivate(long * len) const;
	DiaAvgTriangle  triangle;
public:
	KAvgTriangleTag();
	virtual ~KAvgTriangleTag();
};

class E15_dia_plugin_API KAvgTriangleHandler : public DiaHandler
{
public:
	virtual void Reset();
	virtual void Init(E15_ContractInfo *ins,DiaType * driver,DiaType * self,DiaHistoryNeed * history); //初始化，生成对应的合约数据，加载历史数据等操作
	virtual DiaData * OnTag(DiaDriverData * driver);

public:
	KAvgTriangleHandler();
	virtual ~KAvgTriangleHandler();

private:

	void CheckUp(DiaDriverData * driver,DiaKlineData * data,const DiaTag * tag);
	void CheckDown(DiaDriverData * driver,DiaKlineData * data,const DiaTag * tag);

	long long m_up_total;
	KAvgTriangleTag * m_up;
	int up_state;
	long long m_down_total;
	KAvgTriangleTag * m_down;
	int down_state;

	long long k_height_avg;

	struct 
	{
		long long uuid;
		long long top;
		long long bottom;
		long long avg;
		long long dea;
	}pre_kline;

	long kline_up_index;
	long kline_down_index;
};

#endif
