#ifndef __Market_Kinetic_H
#define __Market_Kinetic_H

#include "dia_base.h"

class MarketKineticItem;
class E15_market_plugins_API MarketKineticHandler : public MarketDataHandler
{
public:
	MarketKineticHandler();
	virtual ~MarketKineticHandler();

	virtual void Clear();
	virtual void Init(E15_ContractInfo * contract,MarketDataType * parent); //初始化，加载历史数据等操作
	virtual void OnHistoryData(MarketAnalyseDataBase * base,const char * ext_data,int ext_len,MarketDataType * dt);

	virtual void ReadIni(E15_ContractInfo * contract,MarketDataType * parent,E15_Ini * ini);

protected:
	virtual MarketDataItem * OnData(MarketDataItem * new_data) ; //输入一个数据，可能产生一个新的数据,用来做链式反应

private:

	MarketDataItem * RawHandleOnData(MarketDataItem * new_data);
	MarketKlineData * realOnData(MarketKlineData * kline,MarketRawData * raw_tick);

	int calc_brick(MarketRawData * raw_tick);

private:
	//MACD计算
	void CalcMACD(MarketKlineData * );

	int macd_p_s;
	int macd_p_l;
	int macd_p_m;

	MarketKlineData * pre;
	__int64 pre_vol_total;
	__int64 pre_pv;

	MarketKlineData * current;
	__int64 current_vol_total;
	__int64 current_pv;
private:
	int			k_cnt;//默认选3tick
	unsigned int m_date;

	E15_Queue * kinetics;

	double kv[3];//当前的k值
	MarketKineticItem * kh;
	long volume;
};


#endif
