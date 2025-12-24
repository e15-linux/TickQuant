#ifndef __Dia_Staff_H
#define __Dia_Staff_H

#include "dia_base.h"
#include "stock_data.h"


struct StaffLevel
{
	long long price;
	long long price_up;
	long long price_down;

	long long price_max;
	long long price_min;

	int type;
};

class E15_dia_plugin_API DiaStaffHandler : public DiaHandler
{
public:
	DiaStaffHandler();
	virtual ~DiaStaffHandler();

	virtual void Reset();
	virtual void Init(E15_ContractInfo *ins,DiaType * driver,DiaType * self,DiaHistoryNeed * history);

	virtual DiaData * OnData(DiaDriverData * driver);

	//以下数据只有驱动数据原数据为tick的数据处理器才会被调用，tag的只能被动获得历史数据
	virtual DiaData * OnHistoryBar(DiaDriverData * driver,const DiaKlineData * k,DiaType * dt);

private:
	long long GetPrice(DiaKlineData *tlb,const MarketDepthFull * raw_tick);
	void locationMinMaxPrice();
	DiaKlineData * NewTLB(const MarketDepthFull * raw_tick);

	DiaType * dt_self;

	DiaKlineData *current;
	DiaKlineData *pre;
	int vol_total;

	long long price;

	unsigned int staff_day;
	int staff_level;//-5~5
	long long staff_step1;
	long long staff_step2;

	StaffLevel  staff_list[15];

private:
	void UpdateCurrent(DiaDriverData * driver);
};


#endif
