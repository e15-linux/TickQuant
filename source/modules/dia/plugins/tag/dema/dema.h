#ifndef __Kline_E_DEMA_H
#define __Kline_E_DEMA_H

#include "dia_base.h"

class EPBX_Item ;

class E15_dia_plugin_API EPBXHandler : public DiaHandler
{
public:
	EPBXHandler();
	virtual ~EPBXHandler();

	virtual void Reset();
	virtual void Init(E15_ContractInfo *ins,DiaType * driver,DiaType * self,DiaHistoryNeed * history); //初始化，生成对应的合约数据，加载历史数据等操作
	virtual DiaData * OnData(DiaDriverData * driver);
	virtual void ReadIni(E15_Ini * ini);

private:
	DiaTag * m_tag;
	EPBX_Item *m_item[2];
};


#endif
