#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "E15_debug.h"
#include "E15_system.h"

#include "dia_brick_p.h"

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


class DiaBrickItem : public E15_QueueItem
{
public:
	long long top;
	long long bottom;
public:
	DiaBrickItem(){};
	virtual ~DiaBrickItem(){};
};

DiaBrickPHandler::DiaBrickPHandler()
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
	brick_level = 0;
	pre = 0;

	m_brick_top = 0;
	m_brick_bottom = 0;
	m_step = 0;

	bricks = new E15_Queue(0,0);
	b4 = 0;

	ka = 0;
	kb = 0;
}


DiaBrickPHandler::~DiaBrickPHandler()
{
	delete pre;
	if( current != pre )
		delete current;

	pre = 0;
	current = 0;

	delete bricks;
}

void DiaBrickPHandler::ReadIni(E15_Ini * ini)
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

void DiaBrickPHandler::Init(E15_ContractInfo *ins,DiaType * dt,DiaType * self,DiaHistoryNeed * history) //初始化，加载历史数据等操作
{
	Multiple = ins->product->price_tick;

	brick_level = self->param;
	if( brick_level < 1 )
		brick_level = 1;
	if( Multiple == 0 )
		Multiple = 1;

	int c = self->param / 25;
	if( c > 8 )
		c = 8;
	history->bar_cnt = 1 << (c);
	history->data_cnt = 32; //确保macd比较接近l

}

void DiaBrickPHandler::calc_brick_h(const MarketDepthFull* tick)
{
	if( m_date != tick->base->nTradeDay )
	{
		m_brick_h = (tick->fix->PreClose * brick_level)/ 10000;
		m_brick_h = (m_brick_h / Multiple ) * Multiple;
		m_date  = tick->base->nTradeDay;
	}
}

int DiaBrickPHandler::calc_brick(const MarketDepthFull * tick)
{
	if( m_brick_bottom == 0 )
	{
		long long h = (tick->base->nPrice - tick->fix->PreClose);

		m_brick_bottom = tick->fix->PreClose + (h / m_brick_h )*m_brick_h; //对齐
		m_brick_top = m_brick_bottom + m_brick_h;

		if( tick->base->nPrice > (m_brick_bottom + m_brick_h/2 ) )
		{
			m_brick_top += m_brick_h;
			m_brick_bottom += m_brick_h;
		}
		if( (tick->base->nPrice + m_brick_h/2 ) < (m_brick_bottom ) )
		{
			m_brick_bottom -= m_brick_h;
			m_brick_top -= m_brick_h;
		}
		return 1;
	}

	do
	{
		if( tick->base->nPrice > m_brick_top )
			break;
		if( tick->base->nPrice < (m_brick_bottom - m_brick_h ) )
			break;
		return 0;
	}while(0);

	do
	{
		if( !pre )
			break;
/*		if( (pre->kdata.max_item.price - pre->kdata.min_item.price ) > 4* m_brick_h )
			break;*/
		if( tick->base->nPrice > (pre->kdata.max_item.price + m_brick_h ) )
		{
			break;
			if( current->kdata.open_item.price > pre->kdata.max_item.price )
				break;
			if( tick->base->nPrice > (pre->kdata.max_item.price + 2*m_brick_h ) ) //(current->kdata.min_item.price + 3*m_brick_h) ) //
				break;
			return 0;
		}
		if( (tick->base->nPrice + m_brick_h) < pre->kdata.min_item.price )
		{
			break;
			if( current->kdata.open_item.price < pre->kdata.min_item.price )
				break;
			if( (tick->base->nPrice + 2*m_brick_h) < pre->kdata.min_item.price ) //current->kdata.max_item.price)//
				break;
			return 0;

/*			if( !b4 )
				break;
			if( (tick->base->nPrice + m_brick_h) < b4->bottom )
				break;*/
		}
		return 0;
	}while(0);

	do
	{
		long long h = (tick->base->nPrice - tick->fix->PreClose);
		m_brick_bottom = tick->fix->PreClose + (h / m_brick_h )*m_brick_h; //对齐
		m_brick_top = m_brick_bottom + m_brick_h;
		if( tick->base->nPrice > (m_brick_bottom + m_brick_h/2 ) )
		{
			m_brick_top += m_brick_h;
			m_brick_bottom += m_brick_h;
		}
		if( (tick->base->nPrice + m_brick_h/2 ) < (m_brick_bottom ) )
		{
			m_brick_bottom -= m_brick_h;
			m_brick_top -= m_brick_h;
		}

	}while(0);

	return 1;
}

DiaData * DiaBrickPHandler::OnHistoryBar(DiaDriverData * driver ,const DiaKlineData * k,DiaType * dt)
{
	//假定输入只有brickP/25
	return OnData(driver);
}

void DiaBrickPHandler::Reset()
{
	delete pre;
	if( current != pre )
		delete current;

	pre = 0;
	current = 0;
	m_date = 0;
}

DiaData * DiaBrickPHandler::OnData(DiaDriverData * driver) //输入一个数据，可能产生一个新的数据,用来做链式反应
{
	DiaKlineData * new_k = realOnData(current,driver->depth_info->tickdata);
	if( !new_k )
		return 0;

	if( new_k == current)
		return new_k;

	if( current && current->base._state != 2 )//避免历史数据重新计算
	{
		current->base._state = 2;
		TrigerNotify(driver,current,2);

		long long h = current->kdata.max_item.price -  current->kdata.min_item.price;
		if( h < m_brick_h/2 || h > 3* m_brick_h )
		{
			//出现跳空或反转
			b4 = 0;
			bricks->RemoveAll();
		}
		else
		{
			DiaBrickItem * b = new DiaBrickItem;
			b->top = current->kdata.max_item.price;
			b->bottom = current->kdata.min_item.price;
			bricks->PutTail(b);
			if( bricks->Count() > 2 )
				delete bricks->Head(0);
		}
		b4 = (DiaBrickItem *)bricks->Head(0);
	}

	delete pre;
	pre = current;

	current = new_k;

	return new_k;
}


DiaKlineData * DiaBrickPHandler::realOnData(DiaKlineData * kline,const MarketDepthFull * tick)
{
	calc_brick_h(tick);
	if( m_brick_h == 0 )
		return 0;


	long long money_flow = 0;
	if( pre )
		money_flow = (tick->base->nPrice - pre->kdata.close_item.price)*tick->base->tick_volume;

	int new_k_cycle = calc_brick(tick); // - tick->depth->ext.OpenPrice
	if( !kline || new_k_cycle )
    {
		ka = 0;
		kb = 0;
		pre_vol_total = current_vol_total ;
		pre_pv = current_pv ;

		DiaKlineData * new_k = new DiaKlineData;

		kline = new_k;

		kline->base._volume_tick = tick->base->tick_volume;

		if( tick->base->iTurnover > pre_pv )
			kline->base._pv_tick = tick->base->iTurnover - pre_pv;
		else
			kline->base._pv_tick = tick->base->iTurnover;

		current_vol_total = tick->base->iVolume;
		current_pv = tick->base->iTurnover;

		kline->base._date = tick->base->nTradeDay;
		kline->base._seq = NextTicks(tick->base->nTradeDay);

		kline->base._volume_total = tick->base->iVolume;
		kline->base._value = tick->base->nPrice;
		kline->base.OpenInterest = tick->base->OpenInterest;
		kline->base._time = tick->base->nTime;
		kline->base._trade_date = tick->base->nTradeDay;

		kline->kdata.open_item.price = tick->base->nPrice;
		kline->kdata.open_item.date = tick->base->nTradeDay;
		kline->kdata.open_item.time = tick->base->nTime;
		kline->kdata.open_item.seq = tick->base->nTime;

		kline->kdata.close_item.price = tick->base->nPrice;
		kline->kdata.close_item.date = tick->base->nTradeDay;//tick->base->_date;
		kline->kdata.close_item.time = tick->base->nTime;
		kline->kdata.close_item.seq = tick->base->nTime;

		kline->kdata.max_item.price = tick->base->nPrice;
		kline->kdata.max_item.date = tick->base->nTradeDay;//tick->base->_date;
		kline->kdata.max_item.time = tick->base->nTime;
		kline->kdata.max_item.seq = tick->base->nTime;

		kline->kdata.min_item.price = tick->base->nPrice;
		kline->kdata.min_item.date = tick->base->nTradeDay;//tick->base->_date;
		kline->kdata.min_item.time = tick->base->nTime;
		kline->kdata.min_item.seq = tick->base->nTime;

		if( money_flow >= 0 )
			ka += money_flow;
		if( money_flow <= 0 )
			kb -= money_flow;//tick->money_flow;

		kline->kdata.money_flow = 0;
		if( (ka + kb ) > 0 )
			kline->kdata.money_flow = ka / (ka+kb) - 0.5;

		CalcMACD(kline);

		kline->kdata.time = 1;

		kline->kdata.av_tick = kline->base._volume_tick ;
		return kline;
    }

	current_vol_total = tick->base->iVolume;
	if( tick->base->iTurnover > current_pv )
		kline->base._pv_tick += tick->base->iTurnover - current_pv;
	current_pv = tick->base->iTurnover;

	kline->base._volume_tick += tick->base->tick_volume;
	kline->base._volume_total = tick->base->iVolume;

	if( money_flow >= 0 )
		ka += money_flow;//tick->base->_pv_tick;//tick->money_flow;
	if( money_flow <= 0 )
		kb -= money_flow;//tick->base->_pv_tick;//tick->money_flow;
	kline->kdata.money_flow = 0;
	if( (ka + kb ) > 0 )
		kline->kdata.money_flow = ka / (ka+kb) -0.5;

	int do_calc_macd = kline->kdata.close_item.price != tick->base->nPrice;

	kline->kdata.close_item.price = tick->base->nPrice;
	kline->kdata.close_item.date = tick->base->nTradeDay;//tick->base->_date;
	kline->kdata.close_item.time = tick->base->nTime;
	kline->kdata.close_item.seq = tick->base->nTime;

	kline->base._value = tick->base->nPrice;
	kline->base.OpenInterest = tick->base->OpenInterest;
	kline->base._time = tick->base->nTime;
	kline->base._trade_date = tick->base->nTradeDay;//tick->base->_trade_date;

	if( tick->base->nPrice >= kline->kdata.max_item.price )
    {
		  kline->kdata.max_item.price = tick->base->nPrice;
		  kline->kdata.max_item.date = tick->base->nTradeDay;//tick->base->_date;
		  kline->kdata.max_item.time = tick->base->nTime;
		  kline->kdata.max_item.seq = tick->base->nTime;
	}
	if( tick->base->nPrice <= kline->kdata.min_item.price )
    {
		  kline->kdata.min_item.price = tick->base->nPrice;
		  kline->kdata.min_item.date = tick->base->nTradeDay;//tick->base->_date;
		  kline->kdata.min_item.time = tick->base->nTime;
		  kline->kdata.min_item.seq = tick->base->nTime;
	}
	if( do_calc_macd )
		CalcMACD(kline);

	kline->kdata.time++;

	kline->kdata.av_tick = kline->base._volume_tick / kline->kdata.time;
	return kline;
}

void DiaBrickPHandler::CalcMACD(DiaKlineData * data)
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
    return new DiaBrickPHandler;
}

static DiaTypeInfo l_info = {DiaDrawType_Data,0,0,-1,1};

E15_dia_plugin_API const DiaTypeInfo * GetDiaTypeInfo()
{
	return &l_info;
}
