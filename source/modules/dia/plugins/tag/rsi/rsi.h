#ifndef __RSI_H
#define __RSI_H

#include "dia_base.h"

class RSI_ValItem ;

class E15_dia_plugin_API RsiHandler : public DiaHandler
{
public:
	RsiHandler();
	virtual ~RsiHandler();

	virtual void Reset();
	virtual void Init(E15_ContractInfo *ins,DiaType * driver,DiaType * self,DiaHistoryNeed * history); //初始化，生成对应的合约数据，加载历史数据等操作
	virtual DiaData * OnData(DiaDriverData * driver);

private:
	DiaTag * m_tag;
	RSI_ValItem * m_last;

	long long pre_close;

	long 	  rsi_param;
	long long sum_red;
	long long sum_total;
};


#endif
