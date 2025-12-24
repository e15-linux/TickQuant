#ifndef __Dia_K_Line_H
#define __Dia_K_Line_H

#include "dia_base.h"


class E15_dia_plugin_API DiaKlineHandler : public DiaHandler
{
public:
	DiaKlineHandler();
	virtual ~DiaKlineHandler();

	virtual void Reset();
	virtual void Init(E15_ContractInfo *ins,DiaType * driver,DiaType * self,DiaHistoryNeed * history);

	virtual DiaData * OnData(DiaDriverData * driver);
	virtual DiaData * OnStatus(DiaDriverData * driver,const TradeStatus * Status);

	//以下数据只有驱动数据原数据为tick的数据处理器才会被调用，tag的只能被动获得历史数据
	virtual DiaData * OnHistoryBar(DiaDriverData * driver,const DiaKlineData * k,DiaType * dt);
	virtual void ReadIni(E15_Ini * ini);

private:

	DiaData * RawHandleOnData(DiaDriverData * driver);
	DiaKlineData * realOnData(DiaDriverData * driver,DiaKlineData * kline,const DiaDataTrigerDepthInfo * raw_tick,const DiaKlineData * k = 0,DiaType * dt = 0);

	void init_time_stamp_type(DiaType * self);
	int calc_time_stamp(DiaDriverData * driver,unsigned int date,unsigned int ms);

private:
	//MACD计算
	void CalcMACD(DiaKlineData * data,DiaKlineData * pre);
	void CalcATR(DiaKlineData * data,DiaKlineData * pre);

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

	long 	  Multiple;
	unsigned long time_stamp;
	unsigned long m_multi;
	unsigned int m_date;
	unsigned int m_week;//每周最后一天

	int time_stamp_type;
	long time_stamp_param;
	unsigned int dia_seq;

	long long ll_temp;
	long m_ticks;
private:
	unsigned int night_close_time; //夜盘收盘时间，默认230000
	DiaType * self_type;
};


#endif
