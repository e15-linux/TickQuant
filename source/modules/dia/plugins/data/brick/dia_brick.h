#ifndef __Dia_Brick_H
#define __Dia_Brick_H

#include "dia_base.h"

class E15_dia_plugin_API DiaBrickHandler : public DiaHandler
{
public:
	DiaBrickHandler();
	virtual ~DiaBrickHandler();

	virtual void Reset();
	//初始化，生成对应的合约数据，通过返回值指定需要多少条driver数据
	virtual void Init(E15_ContractInfo *ins,DiaType * driver,DiaType * self,DiaHistoryNeed * history);

	virtual DiaData * OnData(DiaDriverData * driver);

	//以下数据只有驱动数据原数据为tick的数据处理器才会被调用，tag的只能被动获得历史数据
	virtual DiaData * OnHistoryBar(DiaDriverData * driver,const DiaKlineData * k,DiaType * dt);
	virtual void ReadIni(E15_Ini * ini);

private:
	DiaKlineData * realOnData(DiaDriverData * driver);
	DiaKlineData * NewBrick(DiaDriverData * driver,long long refp);
private:

	void CalcMACD(DiaKlineData * );

	int macd_p_s;
	int macd_p_l;
	int macd_p_m;

	struct
	{
		int is_ok;
		long long dea;
		long long ema12;
		long long ema26;
	}macd;
private:

	long long price_top;
	long long price_bottom;

	long long price_ref;

	long long price_tick;
	long brick_h;

	DiaKlineData m_brick;

};


#endif
