#ifndef __Dia_Shuttle_H
#define __Dia_Shuttle_H

#include "dia_base.h"
#include "stock_data.h"

class E15_dia_plugin_API DiaShuttleHandler : public DiaHandler
{
public:
	DiaShuttleHandler();
	virtual ~DiaShuttleHandler();

	virtual void Reset();
	virtual void Init(E15_ContractInfo *ins,DiaType * driver,DiaType * self,DiaHistoryNeed * history);

	virtual DiaData * OnData(DiaDriverData * driver);

	//以下数据只有驱动数据原数据为tick的数据处理器才会被调用，tag的只能被动获得历史数据
	virtual DiaData * OnHistoryBar(DiaDriverData * driver,const DiaKlineData * k,DiaType * dt);

private:
	long long GetPrice(DiaKlineData *tlb,const MarketDepthFull * raw_tick);
	void locationMinMaxPrice();
	DiaKlineData * NewTLB(const MarketDepthFull * raw_tick,long long price_x);

	DiaType * dt_self;

	E15_Queue 	*m_tlbs; //包含关系处理缓冲区，保留3根处理后的新价线
	DiaKlineData *current;
	DiaKlineData *pre;
	int vol_total;

	long long max_price;
	long long min_price;

	long long price;
	int		 shuttle_dir;
};


#endif
