#ifndef __Dia_Brick2_H
#define __Dia_Brick2_H

#include "dia_base.h"

class E15_dia_plugin_API DiaBrick2Handler : public DiaHandler
{
public:
	DiaBrick2Handler();
	virtual ~DiaBrick2Handler();

	virtual void Reset();
	//初始化，生成对应的合约数据，通过返回值指定需要多少条driver数据
	virtual void Init(E15_ContractInfo *ins,DiaType * driver,DiaType * self,DiaHistoryNeed * history);

	virtual DiaData * OnData(DiaDriverData * driver);

	//以下数据只有驱动数据原数据为tick的数据处理器才会被调用，tag的只能被动获得历史数据
	virtual DiaData * OnHistoryBar(DiaDriverData * driver,const DiaKlineData * k,DiaType * dt);
	virtual void ReadIni(E15_Ini * ini);

private:
	DiaKlineData * realOnData(DiaDriverData * new_data,DiaKlineData * kline);

	int calc_brick(long long price);

private:
	//MACD计算
	void CalcMACD(DiaKlineData * );

	int macd_p_s;
	int macd_p_l;
	int macd_p_m;

	DiaKlineData * pre;
	__int64 pre_vol_total;
	__int64 pre_pv;

	DiaKlineData * current;
	__int64 current_vol_total;
	__int64 current_pv;
private:
	long long  Multiple;
	int		  brick_level;
	long m_brick;

	long long m_brick_top;
	long long m_brick_bottom;
	int brick_type ;

	unsigned int m_date;

};


#endif
