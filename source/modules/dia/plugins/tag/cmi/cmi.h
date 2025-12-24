#ifndef __CMI_H
#define __CMI_H

#include "dia_base.h"

class E15_CMI_Ref : public E15_QueueItem
{
public:
	E15_CMI_Ref(){};
	virtual ~E15_CMI_Ref(){};

	__int64 value;
	long long top;
	long long bottom;
};

#define cmi_segement 1

class E15_dia_plugin_API CMI_Handler : public DiaHandler
{
public:
	virtual void Reset();
	virtual void Init(E15_ContractInfo *ins,DiaType * driver,DiaType * self,DiaHistoryNeed * history); //初始化，生成对应的合约数据，加载历史数据等操作
	virtual DiaData * OnData(DiaDriverData * driver);

public:
	CMI_Handler();
	virtual ~CMI_Handler();

private:

	E15_CMI_Ref * OnRef(E15_CMI_Ref * ref,int index);

	struct
	{
		E15_Queue * cache;
		long long top;
		long long bottom;
		long long height_sum; //高度总和
		long long cmi;//均值
	}range;//[cmi_segement];

	int ref_size;

	DiaTag m_tag;
};

#endif
