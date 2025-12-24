#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "dia_kinetic.h"
#include "E15_debug.h"
#include "E15_system.h"

/*

DIFF线 收盘价短期、长期指数平滑移动平均线间的差
DEA线  DIFF线的M日指数平滑移动平均线
MACD线 DIFF线与DEA线的差，彩色柱状线
参数：SHORT(短期)、LONG(长期)、M 天数，一般为12、26、9
公式如下所示：
加权平均指数（ＤＩ）=（当日最高指数+当日收盘指数+2倍的当日最低指数）

十二日平滑系数（Ｌ１２）=2/（12+1）=0.1538
二十六日平滑系数（Ｌ２６）=2/（26+1）=0.0741
十二日指数平均值（１２日ＥＭＡ）=L12×当日收盘指数+11/（12+1）×昨日的12日EMA
二十六日指数平均值（２６日ＥＭＡ）=L26×当日收盘指数+25/（26+1）×昨日的26日EMA
差离率（ＤＩＦ）=12日EMA-26日EMA 九日DIF    平均值（DEA） =最近9日的DIF之和/9
柱状值（ＢＡＲ）=DIF-DEA
ＭＡＣＤ=（当日的DIF-昨日的DIF）×0.2+昨日的MACD
*/


class MarketKineticItem : public E15_QueueItem
{
public:
	double kinetic;
public:
	MarketKineticItem(){kinetic = 0;};
	virtual ~MarketKineticItem(){};
};

MarketKineticHandler::MarketKineticHandler()
{
	pre_vol_total = 0;
	current_vol_total = 0;

	pre_pv = 0;
	current_pv = 0;

	current = 0;
	m_date = 0;

	macd_p_s = 12;
	macd_p_l = 26;
	macd_p_m = 9;

	pre = 0;
	kinetics = new E15_Queue(0,0);

	kh = new MarketKineticItem ;
	kh->kinetic = 0;
	kinetics->PutTail(kh);

	kv[0] = 0;
	kv[1] = 0;
	kv[2] = 0;

	volume = 0;
}


MarketKineticHandler::~MarketKineticHandler()
{
	delete pre;
	if( current != pre )
		delete current;

	pre = 0;
	current = 0;

	delete kinetics;
}

void MarketKineticHandler::ReadIni(E15_ContractInfo * contract,MarketDataType * parent,E15_Ini * ini)
{
	if( !ini->SetSection("MACD") )
		return ;

	ini->Read("short",macd_p_s);
	ini->Read("long",macd_p_l);
	ini->Read("m",macd_p_m);

	if( macd_p_m < 2 )
		macd_p_m = 2;
	if( macd_p_s <= macd_p_m )
		macd_p_s = macd_p_m+3;
	if( macd_p_l <= macd_p_s )
	{
		macd_p_l = macd_p_s*2 + 2;
	}
}

void MarketKineticHandler::Init(E15_ContractInfo * contract,MarketDataType * parent) //初始化，加载历史数据等操作
{
	MarketDataTriger * triger = GetTriger();
	MarketDataType * dt = DataType();
	k_cnt = dt->param;

	if( k_cnt < 1 )
		k_cnt = 1;
	if( k_cnt > 100000 )
		k_cnt = 100000;
	triger->LoadHistory(this,1,contract,dt,0);
}

int MarketKineticHandler::calc_brick(MarketRawData * raw_tick)
{
	volume += raw_tick->base._volume_tick;
	if( volume * 10000 < (k_cnt * raw_tick->depth->base.OpenInterest ) )
		return 0;

	volume = 0;
	return 1;

/*	MarketKineticItem * k = new MarketKineticItem ;
	k->kinetic = raw_tick->money_flow;
	kinetics->PutTail(k);
	if( kinetics->Count() > k_cnt )
	{
		kv[1] -= kh->kinetic;
		kv[0] -= kh->kinetic;
		delete kh;
		kh = (MarketKineticItem*)kinetics->Head(0);
	}

	kv[2] = kv[1];
	kv[1] = kv[0];
	kv[0] += raw_tick->money_flow;
	if( kv[0] > 0 )
	{
		if( kv[1] > 0 && kv[2] < 0)
			return 1;
	}
	else if( kv[1] < 0 && kv[2] > 0)
		return 1;

	if( !current )
		return 1;
	double pre_kv = current->kdata.money_flow;

	current->kdata.money_flow += raw_tick->money_flow;

	if( current->kdata.money_flow > 0 )
	{
		if( pre_kv < 0 )
			return 1;
	}
	else if( pre_kv > 0 )
		return 1;*/

	return 0;
}

void MarketKineticHandler::OnHistoryData(MarketAnalyseDataBase * base,const char * ext_data,int ext_len,MarketDataType * dt)
{
	if( current )
		return;

	if( ext_len !=  sizeof(MarketAnalyseKline) )
		return;

	InitSeq(base->_date,base->_seq+1);

	current = new MarketKlineData(this) ;

	current->base = *base;
	memcpy((char *)&current->kdata,ext_data,ext_len);
}

void MarketKineticHandler::Clear()
{
	delete pre;
	if( current != pre )
		delete current;

	pre = 0;
	current = 0;
	m_date = 0;

	MarketHandler::Clear();
}

MarketDataItem * MarketKineticHandler::RawHandleOnData(MarketDataItem * pItem)
{
	MarketKlineData * new_k = realOnData(current,(MarketRawData*)pItem);
	if( !new_k )
		return 0;

	if( new_k == current)
		return new_k;

	if( current && current->base._state != 2 )//避免历史数据重新计算
	{
		current->base._state = 2;
		current->TrigerNotify(2);
	}

	delete pre;
	pre = current;

	current = new_k;

	return new_k;
}

MarketDataItem * MarketKineticHandler::OnData(MarketDataItem * pItem) //输入一个数据，可能产生一个新的数据,用来做链式反应
{
	MarketDataItem * ret = RawHandleOnData(pItem);
	return ret;
}


MarketKlineData * MarketKineticHandler::realOnData(MarketKlineData * kline,MarketRawData * raw_tick)
{
	int new_k_cycle = calc_brick(raw_tick); // - raw_tick->depth->ext.OpenPrice
	if( !kline || new_k_cycle )
    {
		pre_vol_total = current_vol_total ;
		pre_pv = current_pv ;

		MarketKlineData * new_k = new MarketKlineData(this);

		kline = new_k;

		kline->base._volume_tick = raw_tick->base._volume_tick;

		if( raw_tick->depth->base.iTurnover > pre_pv )
			kline->base._pv_tick = raw_tick->depth->base.iTurnover - pre_pv;
		else
			kline->base._pv_tick = raw_tick->depth->base.iTurnover;

		current_vol_total = raw_tick->depth->base.iVolume;
		current_pv = raw_tick->depth->base.iTurnover;

		kline->base._date = raw_tick->depth->base.nTradeDay;
		kline->base._seq = NextTicks(raw_tick->depth->base.nTradeDay);

		kline->base._volume_total = raw_tick->base._volume_total;
		kline->base._value = raw_tick->base._value;
		kline->base.OpenInterest = raw_tick->base.OpenInterest;
		kline->base._time = raw_tick->base._time;
		kline->base._trade_date = raw_tick->base._trade_date;


		kline->kdata.open_item.price = raw_tick->depth->base.nPrice;
		kline->kdata.open_item.date = raw_tick->depth->base.nTradeDay;
		kline->kdata.open_item.time = raw_tick->depth->base.nTime;
		kline->kdata.open_item.seq = raw_tick->base._seq;

		kline->kdata.close_item.price = raw_tick->depth->base.nPrice;
		kline->kdata.close_item.date = raw_tick->depth->base.nTradeDay;//raw_tick->base._date;
		kline->kdata.close_item.time = raw_tick->depth->base.nTime;
		kline->kdata.close_item.seq = raw_tick->base._seq;

		kline->kdata.max_item.price = raw_tick->depth->base.nPrice;
		kline->kdata.max_item.date = raw_tick->depth->base.nTradeDay;//raw_tick->base._date;
		kline->kdata.max_item.time = raw_tick->depth->base.nTime;
		kline->kdata.max_item.seq = raw_tick->base._seq;

		kline->kdata.min_item.price = raw_tick->depth->base.nPrice;
		kline->kdata.min_item.date = raw_tick->depth->base.nTradeDay;//raw_tick->base._date;
		kline->kdata.min_item.time = raw_tick->depth->base.nTime;
		kline->kdata.min_item.seq = raw_tick->base._seq;

		kline->base._pv_tick = raw_tick->base._pv_tick;
		kline->kdata.money_flow = raw_tick->money_flow;

		CalcMACD(kline);

		kline->kdata.time = 1;
		kline->kdata.dp = 0;
		if( pre ) //持仓变化
			kline->kdata.dp = (long)raw_tick->base.OpenInterest - (long)pre->base.OpenInterest;

		kline->kdata.av_tick = kline->base._volume_tick ;
		return kline;
    }

	current_vol_total = raw_tick->depth->base.iVolume;
	current_pv = raw_tick->depth->base.iTurnover;

	kline->base._volume_tick += raw_tick->base._volume_tick;
	kline->base._volume_total = raw_tick->base._volume_total;
	kline->base._pv_tick += raw_tick->base._pv_tick;

	kline->kdata.money_flow += raw_tick->money_flow;

	int do_calc_macd = kline->kdata.close_item.price != raw_tick->depth->base.nPrice;

	kline->kdata.close_item.price = raw_tick->depth->base.nPrice;
	kline->kdata.close_item.date = raw_tick->depth->base.nTradeDay;//raw_tick->base._date;
	kline->kdata.close_item.time = raw_tick->depth->base.nTime;
	kline->kdata.close_item.seq = raw_tick->base._seq;

	kline->base._value = raw_tick->base._value;
	kline->base.OpenInterest = raw_tick->base.OpenInterest;
	kline->base._time = raw_tick->base._time;
	kline->base._trade_date = raw_tick->depth->base.nTradeDay;//raw_tick->base._trade_date;

	if( raw_tick->depth->base.nPrice >= kline->kdata.max_item.price )
    {
		  kline->kdata.max_item.price = raw_tick->depth->base.nPrice;
		  kline->kdata.max_item.date = raw_tick->depth->base.nTradeDay;//raw_tick->base._date;
		  kline->kdata.max_item.time = raw_tick->depth->base.nTime;
		  kline->kdata.max_item.seq = raw_tick->base._seq;
	}
	if( raw_tick->depth->base.nPrice <= kline->kdata.min_item.price )
    {
		  kline->kdata.min_item.price = raw_tick->depth->base.nPrice;
		  kline->kdata.min_item.date = raw_tick->depth->base.nTradeDay;//raw_tick->base._date;
		  kline->kdata.min_item.time = raw_tick->depth->base.nTime;
		  kline->kdata.min_item.seq = raw_tick->base._seq;
	}
	if( do_calc_macd )
		CalcMACD(kline);

	kline->kdata.time++;
	if( pre )
		kline->kdata.dp = (long)raw_tick->base.OpenInterest - (long)pre->base.OpenInterest;

	kline->kdata.av_tick = kline->base._volume_tick / kline->kdata.time;
	return kline;
}

void MarketKineticHandler::CalcMACD(MarketKlineData * data)
{
	MarketKlineData * ref_pre = pre;

	if( !ref_pre )
    {
		data->kdata.ema12 = data->kdata.close_item.price;
		data->kdata.ema26 = data->kdata.ema12;
		data->kdata.diff = 0;
		data->kdata.dea = 0;

		return ;
	}

	double  x = ref_pre->kdata.ema12 * (macd_p_s -1) + data->kdata.close_item.price *2;
	x /= (macd_p_s +1);

	data->kdata.ema12 = x;

	x = ref_pre->kdata.ema26 * (macd_p_l -1) + data->kdata.close_item.price *2;
	x /= (macd_p_l + 1 );
	data->kdata.ema26 = x;

	data->kdata.diff = data->kdata.ema12 - data->kdata.ema26;

	x = ref_pre->kdata.dea* (macd_p_m -1) + data->kdata.diff*2;
	x /= (macd_p_m + 1);
	data->kdata.dea = x;

	data->kdata.bar = data->kdata.diff - data->kdata.dea;
}

MarketDataHandler * CreateDataHandler()
{
    return new MarketKineticHandler;
}
