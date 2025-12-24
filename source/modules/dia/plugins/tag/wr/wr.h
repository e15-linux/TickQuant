#ifndef __WR_H
#define __WR_H

#include "dia_base.h"

class WR_ValItem ;

class E15_dia_plugin_API WR_Handler : public DiaHandler
{
public:
	WR_Handler();
	virtual ~WR_Handler();

	virtual void Reset();
	virtual void Init(E15_ContractInfo *ins,DiaType * driver,DiaType * self,DiaHistoryNeed * history); //初始化，生成对应的合约数据，加载历史数据等操作
	virtual DiaData * OnData(DiaDriverData * driver);

private:
	E15_Deque m_cache; //根据需要来缓存数据


	DiaTag * m_tag;
	WR_ValItem * m_last;

	long long pre_close;

	long 	  wr_param;
	long long top;
	long long bottom;
};


#endif
