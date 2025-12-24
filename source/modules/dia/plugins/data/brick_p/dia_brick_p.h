#ifndef __Dia_BrickP_H
#define __Dia_BrickP_H

#include "dia_base.h"
class DiaBrickItem;
class E15_dia_plugin_API DiaBrickPHandler : public DiaHandler
{
public:
	DiaBrickPHandler();
	virtual ~DiaBrickPHandler();


	virtual void Reset();
	virtual void Init(E15_ContractInfo *ins,DiaType * dt,DiaType * tt,DiaHistoryNeed * history); //初始化，生成对应的合约数据，加载历史数据等操作

	virtual DiaData * OnHistoryBar(DiaDriverData * driver ,const DiaKlineData * k,DiaType * dt);

	virtual DiaData * OnData(DiaDriverData * driver);

	virtual void ReadIni(E15_Ini * ini);

private:
	DiaKlineData * realOnData(DiaKlineData * kline,const MarketDepthFull * tick);

	int calc_brick(const MarketDepthFull * tick);
	void calc_brick_h(const MarketDepthFull * tick);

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
	long long	Multiple;
	int			brick_level;

	long long 	m_brick_h;
	long long 	m_brick_top;
	long long 	m_brick_bottom;

	unsigned int m_date;

	long m_step;
	E15_Queue * bricks;

	DiaBrickItem * b4;

	double ka;
	double kb;

};


#endif
