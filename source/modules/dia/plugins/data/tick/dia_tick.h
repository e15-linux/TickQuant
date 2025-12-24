#ifndef __Dia_Tick_H
#define __Dia_Tick_H

#include "dia_base.h"


class E15_dia_plugin_API DiaTickHandler : public DiaHandler
{
public:
	DiaTickHandler();
	virtual ~DiaTickHandler();

	virtual void Reset();
	virtual void Init(E15_ContractInfo *ins,DiaType * driver,DiaType * self,DiaHistoryNeed * history);

	virtual DiaData * OnData(DiaDriverData * driver);
	virtual DiaData * OnStatus(DiaDriverData * driver,const TradeStatus * Status);

	//以下数据只有驱动数据原数据为tick的数据处理器才会被调用，tag的只能被动获得历史数据
	virtual void ReadIni(E15_Ini * ini);

private:
	DiaTickData * current;
	int do_on_depth(const MarketDepthFull * depth);
private:
	DiaType * self_type;
	unsigned int tradingDay;
	long long iTurnover;
	long long iVolume;
	long long nPrice;

	MarketDepthFull depth_buffer;
	MarketDepthMinuteInfo minute;

};


#endif
