#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "dia_brick2.h"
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

DiaBrick2Handler::DiaBrick2Handler()
{
	pre_vol_total = 0;
	current_vol_total = 0;

	pre_pv = 0;
	current_pv = 0;

	current = 0;
	m_date = 0;
	m_brick = 0;

	macd_p_s = 12;
	macd_p_l = 26;
	macd_p_m = 9;
	brick_level = 0;
	pre = 0;

	m_brick_top = 0;
	m_brick_bottom = 0;
	brick_type = 1;
}


DiaBrick2Handler::~DiaBrick2Handler()
{
	delete pre;
	if( current != pre )
		delete current;

	pre = 0;
	current = 0;

}

void DiaBrick2Handler::ReadIni(E15_Ini * ini)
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

void DiaBrick2Handler::Init(E15_ContractInfo *ins,DiaType * driver,DiaType * self,DiaHistoryNeed * history) //初始化，加载历史数据等操作
{
	Multiple = ins->product->price_tick;

	brick_level = self->param;

	history->bar_cnt = 60;
	history->data_cnt = 1;
}


int DiaBrick2Handler::calc_brick(long long price)
{
	if( !Multiple )
		return 0;

	if( m_brick == 0 )
	{
		m_brick = (price/Multiple) >>  brick_level ;
		m_brick_bottom = (m_brick << brick_level)*Multiple;
		m_brick_top = m_brick_bottom + (1 << brick_level)*Multiple - Multiple;

		brick_type = 1;
		return 1;
	}
	if( brick_type > 0 )
	{
		do
		{
			if( price > m_brick_top )
				break;
			if( price < (m_brick_bottom - (1 << brick_level)*Multiple ) )
				break;
			return 0;
		}while(0);

		do
		{
			if( !pre )
				break;
			if( price > m_brick_top )
			{
				if( price > (pre->kdata.max_item.price + (1 << brick_level)*Multiple ) )
					break;
				return 0;
			}
			if( price < (m_brick_bottom - (1 << brick_level)*Multiple ) )
			{
				if( (price+ (1 << brick_level)*Multiple ) < pre->kdata.min_item.price )
					break;
				return 0;
			}
		}while(0);
	}
	else
	{
		do
		{
			if( price < m_brick_bottom )
				break;
			if( price > (m_brick_top + (1 << brick_level)*Multiple ) )
				break;
			return 0;
		}while(0);

		do
		{
			if( !pre )
				break;
			if( price > (m_brick_top + (1 << brick_level)*Multiple ) )
			{
				if( price > (pre->kdata.max_item.price + (1 << brick_level)*Multiple ) )
					break;
				return 0;
			}
			if( price < m_brick_bottom )
			{
				if( (price+ (1 << brick_level)*Multiple ) < pre->kdata.min_item.price )
					break;
				return 0;
			}
		}while(0);
	}
	long brick = (price/Multiple) >>  brick_level ;

	if( brick != m_brick )
	{
		brick_type = brick - m_brick;
		m_brick = brick;
		m_brick_bottom = (brick << brick_level)*Multiple;
		m_brick_top = m_brick_bottom + (1 << brick_level)*Multiple - Multiple ;
		return 1;
	}
	return 0 ;
}

DiaData * DiaBrick2Handler::OnHistoryBar(DiaDriverData * driver,const DiaKlineData * k,DiaType * dt)
{
	DiaKlineData * new_k = realOnData(driver,current);
	if( !new_k )
		return 0;

	if( new_k == current)
		return 0;

	if( current && current->base._state != 2 )//避免历史数据重新计算
	{
		current->base._state = 2;
//		TrigerNotify(driver,current,2);
	}

	delete pre;
	pre = current;

	current = new_k;

	return 0;
}

void DiaBrick2Handler::Reset()
{
	delete pre;
	if( current != pre )
		delete current;

	pre = 0;
	current = 0;

	m_date = 0;

	m_date = 0;
	m_brick = 0;
	brick_type = 1;
}


DiaData * DiaBrick2Handler::OnData(DiaDriverData * driver) //输入一个数据，可能产生一个新的数据,用来做链式反应
{
	DiaKlineData * new_k = realOnData(driver,current);
	if( !new_k )
		return 0;

	if( new_k == current)
		return new_k;

	if( current && current->base._state != 2 )//避免历史数据重新计算
	{
		current->base._state = 2;
		TrigerNotify(driver,current,2);
	}

	delete pre;
	pre = current;

	current = new_k;

	return new_k;
}

DiaKlineData * DiaBrick2Handler::realOnData(DiaDriverData * driver,DiaKlineData * kline)
{
	int new_k_cycle = calc_brick(driver->depth_info->tickdata->base->nPrice);
	if( !kline || new_k_cycle )
    {
		pre_vol_total = current_vol_total ;
		pre_pv = current_pv ;

		DiaKlineData * new_k = new DiaKlineData();

		kline = new_k;

		kline->base._volume_tick = driver->depth_info->tickdata->base->tick_volume;

		if( driver->depth_info->tickdata->base->iTurnover > pre_pv )
			kline->base._pv_tick = driver->depth_info->tickdata->base->iTurnover - pre_pv;
		else
			kline->base._pv_tick = driver->depth_info->tickdata->base->iTurnover;

		current_vol_total = driver->depth_info->tickdata->base->iVolume;
		current_pv = driver->depth_info->tickdata->base->iTurnover;

		kline->base._date = driver->depth_info->tickdata->base->nTradeDay;
		kline->base._seq = NextTicks(driver->depth_info->tickdata->base->nTradeDay);

		kline->base._volume_total = driver->depth_info->tickdata->base->iVolume;
		kline->base._value = driver->data->base._value;
		kline->base.OpenInterest = driver->data->base.OpenInterest;
		kline->base._time = driver->data->base._time;
		kline->base._trade_date = driver->data->base._trade_date;


		kline->kdata.open_item.price = driver->depth_info->tickdata->base->nPrice;
		kline->kdata.open_item.date = driver->depth_info->tickdata->base->nTradeDay;
		kline->kdata.open_item.time = driver->depth_info->tickdata->base->nTime;
		kline->kdata.open_item.seq = driver->data->base._seq;

		kline->kdata.close_item.price = driver->depth_info->tickdata->base->nPrice;
		kline->kdata.close_item.date = driver->depth_info->tickdata->base->nTradeDay;//raw_tick->base._date;
		kline->kdata.close_item.time = driver->depth_info->tickdata->base->nTime;
		kline->kdata.close_item.seq = driver->data->base._seq;

		kline->kdata.max_item.price = driver->depth_info->tickdata->base->nPrice;
		kline->kdata.max_item.date = driver->depth_info->tickdata->base->nTradeDay;//raw_tick->base._date;
		kline->kdata.max_item.time = driver->depth_info->tickdata->base->nTime;
		kline->kdata.max_item.seq = driver->data->base._seq;

		kline->kdata.min_item.price = driver->depth_info->tickdata->base->nPrice;
		kline->kdata.min_item.date = driver->depth_info->tickdata->base->nTradeDay;//raw_tick->base._date;
		kline->kdata.min_item.time = driver->depth_info->tickdata->base->nTime;
		kline->kdata.min_item.seq = driver->data->base._seq;

		kline->base._pv_tick = driver->data->base._pv_tick;
		kline->kdata.kinetic = 0;

		CalcMACD(kline);
		return kline;
    }

	current_vol_total = driver->depth_info->tickdata->base->iVolume;
	current_pv = driver->depth_info->tickdata->base->iTurnover;

	kline->base._volume_tick += driver->data->base._volume_tick;
	kline->base._volume_total = driver->data->base._volume_total;
	kline->base._pv_tick += driver->data->base._pv_tick;

	if( pre_pv > 0 )
		kline->kdata.kinetic = (current_pv - pre_pv) - kline->kdata.open_item.price* kline->base._volume_tick*Multiple;

	int do_calc_macd = kline->kdata.close_item.price != driver->depth_info->tickdata->base->nPrice;

	kline->kdata.close_item.price = driver->depth_info->tickdata->base->nPrice;
	kline->kdata.close_item.date = driver->depth_info->tickdata->base->nTradeDay;//raw_tick->base._date;
	kline->kdata.close_item.time = driver->depth_info->tickdata->base->nTime;
	kline->kdata.close_item.seq = driver->data->base._seq;

	kline->base._value = driver->data->base._value;
	kline->base.OpenInterest = driver->data->base.OpenInterest;
	kline->base._time = driver->data->base._time;
	kline->base._trade_date = driver->depth_info->tickdata->base->nTradeDay;//raw_tick->base._trade_date;

	if( driver->depth_info->tickdata->base->nPrice >= kline->kdata.max_item.price )
    {
		  kline->kdata.max_item.price = driver->depth_info->tickdata->base->nPrice;
		  kline->kdata.max_item.date = driver->depth_info->tickdata->base->nTradeDay;//raw_tick->base._date;
		  kline->kdata.max_item.time = driver->depth_info->tickdata->base->nTime;
		  kline->kdata.max_item.seq = driver->data->base._seq;
//			kline->kdata.twist.price_max = kline->kdata.max_item.price;

	}
	if( driver->depth_info->tickdata->base->nPrice <= kline->kdata.min_item.price )
    {
		  kline->kdata.min_item.price = driver->depth_info->tickdata->base->nPrice;
		  kline->kdata.min_item.date = driver->depth_info->tickdata->base->nTradeDay;//raw_tick->base._date;
		  kline->kdata.min_item.time = driver->depth_info->tickdata->base->nTime;
		  kline->kdata.min_item.seq = driver->data->base._seq;
	//		kline->kdata.twist.price_min = kline->kdata.min_item.price;
	}
	if( do_calc_macd )
		CalcMACD(kline);

	return kline;
}

void DiaBrick2Handler::CalcMACD(DiaKlineData * data)
{
	DiaKlineData * ref_pre = pre;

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

E15_dia_plugin_API DiaHandler * CreateDiaHandler()
{
    return new DiaBrick2Handler;
}

static DiaTypeInfo l_info = {DiaDrawType_Data,0,0,-1,1};

E15_dia_plugin_API const DiaTypeInfo * GetDiaTypeInfo()
{
	return &l_info;
}
