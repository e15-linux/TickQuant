#ifndef __VIX_H
#define __VIX_H

#include "dia_base.h"

#define VIX_Cnt 8

class E15_dia_plugin_API VIXHandler : public DiaHandler
{
public:
VIXHandler();
	virtual ~VIXHandler();

	virtual void Reset();
	virtual void Init(E15_ContractInfo *ins,DiaType * driver,DiaType * self,DiaHistoryNeed * history); //初始化，生成对应的合约数据，加载历史数据等操作
	virtual DiaData * OnData(DiaDriverData * driver);
	virtual void ReadIni(E15_Ini * ini);

private:
	DiaTag * m_tag;

	unsigned int trading_day;
	E15_StockDataUUID time_stamp;
	
	int price_index;
	long long nPrice[120];
	long long nMoneyDelta[120]; //资金变动

	long long MoneyDetalTotal[VIX_Cnt]; //5,10,15,30,60 秒的波动幅度
	int amp_dir[VIX_Cnt]; //5,10,15,30,60 秒的波动幅度方向
	int amp_val[VIX_Cnt]; //5,10,15,30,60 秒的波动幅度方向
	int money_dir[VIX_Cnt]; //5,10,15,30,60 秒的波动幅度方向
	int money_dir_delta[VIX_Cnt]; //5,10,15,30,60 秒的波动幅度方向
	
	int is_full;
	int dir_state;
	int dir_index;

	long long pricePre;

	int dir_money;
	int dir_amp;
};


#endif
