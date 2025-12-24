#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "dia_brick.h"
#include "E15_debug.h"
#include "E15_system.h"

DiaBrickHandler::DiaBrickHandler()
{
	brick_h = 10;
	price_ref = 0;

	price_top = 0;
	price_bottom = 1;

	macd.dea = 0;
	macd.ema12 = 0;
	macd.ema26 = 0;
	macd.is_ok = 0;

	macd_p_s = 12;
	macd_p_l = 26;
	macd_p_m = 9;
}

DiaBrickHandler::~DiaBrickHandler()
{
}

void DiaBrickHandler::Init(E15_ContractInfo *ins,DiaType * driver,DiaType * self,DiaHistoryNeed * history) //初始化，加载历史数据等操作
{
	history->bar_cnt = 50;
	history->data_cnt = 1;
	price_tick = ins->product->price_tick;

	brick_h = self->param*ins->product->price_tick;
	if( brick_h < 1 )
		brick_h = 10;
	price_ref = 0;
}

void DiaBrickHandler::ReadIni(E15_Ini * ini)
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

DiaData * DiaBrickHandler::OnHistoryBar(DiaDriverData * driver,const DiaKlineData * k,DiaType * dt)
{
	realOnData(driver);
	return 0;

}


void DiaBrickHandler::Reset()
{
	macd.dea = 0;
	macd.ema12 = 0;
	macd.ema26 = 0;
	macd.is_ok = 0;
	price_ref = 0;
	price_top = 0;
	price_bottom = 1;
}


DiaData * DiaBrickHandler::OnData(DiaDriverData * driver) //输入一个数据，可能产生一个新的数据,用来做链式反应
{
	DiaKlineData * new_k = realOnData(driver);
	return new_k;
}


DiaKlineData * DiaBrickHandler::NewBrick(DiaDriverData * driver,long long refp)
{
	DiaKlineData * ret = &m_brick;

	price_ref = refp - (refp % brick_h);

	ret->kdata.open_item.date = driver->data->base._date;
	ret->kdata.open_item.seq = driver->data->base._seq;
	ret->kdata.open_item.time = driver->data->base._time;

	ret->kdata.close_item.date = driver->data->base._date;
	ret->kdata.close_item.seq = driver->data->base._seq;
	ret->kdata.close_item.time = driver->data->base._time;

	ret->kdata.max_item.date = driver->data->base._date;
	ret->kdata.max_item.seq = driver->data->base._seq;
	ret->kdata.max_item.time = driver->data->base._time;

	ret->kdata.min_item.date = driver->data->base._date;
	ret->kdata.min_item.seq = driver->data->base._seq;
	ret->kdata.min_item.time = driver->data->base._time;

	ret->kdata.open_item.price = price_ref;
	ret->kdata.close_item.price = refp;

	if( driver->depth_info->tickdata->base->nPrice >= price_ref )
	{
		ret->kdata.max_item.price = refp;
		ret->kdata.min_item.price = price_ref;
	}
	else
	{
		ret->kdata.max_item.price = price_ref;
		ret->kdata.min_item.price = refp;
	}



	ret->base._date = driver->data->base._date;
	ret->base._seq = NextTicks(ret->base._date,driver->data->base._time);

	ret->base._pv_tick = 0;
	ret->base._pv_total = 0;
	ret->base._volume_tick = 0;//driver->data->base._volume_tick;
	ret->base._volume_total = driver->data->base._volume_total;
	ret->base._value = price_ref; //driver->data->base._value;
	ret->base.OpenInterest = driver->data->base.OpenInterest;
	ret->base._time = driver->data->base._time;
	ret->base._trade_date = driver->data->base._trade_date;

	ret->base._state = 0;
	return ret;
}

DiaKlineData * DiaBrickHandler::realOnData(DiaDriverData * driver)
{
	DiaKlineData * brick = &m_brick;
	if( price_bottom > price_top  )
    {
		brick = NewBrick(driver,driver->depth_info->tickdata->base->nPrice);
		price_top = price_ref;
		price_bottom = price_ref;

		brick->base._pv_tick += driver->data->base._pv_tick;
		brick->base._pv_total = driver->data->base._pv_total;
		brick->base._volume_tick += driver->data->base._volume_tick;

		brick->kdata.ema12 = brick->kdata.close_item.price;
		brick->kdata.ema26 = brick->kdata.ema12;
		brick->kdata.diff = 0;
		brick->kdata.dea = 0;

		return brick;
    }

	int mode = 2;
	if( driver->depth_info->tickdata->base->nPrice > price_top )
	{
		brick->kdata.min_item.price = price_top;
		brick->kdata.open_item.price = price_top;

		while(driver->depth_info->tickdata->base->nPrice >= (price_top + brick_h ) )
		{
			//完成红砖
			brick->kdata.max_item.date = driver->data->base._date;
			brick->kdata.max_item.seq = driver->data->base._seq;
			brick->kdata.max_item.time = driver->data->base._time;

			brick->kdata.close_item.date = driver->data->base._date;
			brick->kdata.close_item.seq = driver->data->base._seq;
			brick->kdata.close_item.time = driver->data->base._time;

			brick->kdata.max_item.price = price_top + brick_h;
			brick->kdata.close_item.price = price_top + brick_h;

			brick->base._state = 2;
			CalcMACD(brick);
			macd.is_ok = 1;
			macd.dea = brick->kdata.dea;
			macd.ema12 = brick->kdata.ema12;
			macd.ema26 = brick->kdata.ema26;

			TrigerNotify(driver, brick, mode);
			mode = 1;
			price_bottom = price_top;
			brick = NewBrick(driver,price_top + brick_h);
			price_top = price_ref;
			if( price_bottom == price_top )
			{
				E15_Debug::Printf(0, "brick error 1\n");
				break;
			}
		}

		brick->base._pv_tick += driver->data->base._pv_tick;
		brick->base._pv_total = driver->data->base._pv_total;
		brick->base._volume_tick += driver->data->base._volume_tick;

		brick->base._volume_total = driver->data->base._volume_total;
		brick->base._value = driver->data->base._value;
		brick->base.OpenInterest = driver->data->base.OpenInterest;
		brick->base._time = driver->data->base._time;
		brick->base._trade_date = driver->data->base._trade_date;

		brick->kdata.close_item.date = driver->data->base._date;
		brick->kdata.close_item.seq = driver->data->base._seq;
		brick->kdata.close_item.time = driver->data->base._time;
		brick->kdata.close_item.price = driver->depth_info->tickdata->base->nPrice;
		if( driver->depth_info->tickdata->base->nPrice > brick->kdata.max_item.price )
		{
			brick->kdata.max_item.date = driver->data->base._date;
			brick->kdata.max_item.seq = driver->data->base._seq;
			brick->kdata.max_item.time = driver->data->base._time;
			brick->kdata.max_item.price = driver->depth_info->tickdata->base->nPrice;
		}
		CalcMACD(brick);
		return brick;
	}
	else if( driver->depth_info->tickdata->base->nPrice < price_bottom )
	{
		brick->kdata.max_item.price = price_bottom;
		brick->kdata.open_item.price = price_bottom;
		while(driver->depth_info->tickdata->base->nPrice <= (price_bottom - brick_h ) )
		{
			//完成绿砖
			brick->kdata.min_item.date = driver->data->base._date;
			brick->kdata.min_item.seq = driver->data->base._seq;
			brick->kdata.min_item.time = driver->data->base._time;

			brick->kdata.close_item.date = driver->data->base._date;
			brick->kdata.close_item.seq = driver->data->base._seq;
			brick->kdata.close_item.time = driver->data->base._time;

			brick->kdata.min_item.price = price_bottom - brick_h;
			brick->kdata.close_item.price = price_bottom - brick_h;

			brick->base._state = 2;
			CalcMACD(brick);
			macd.is_ok = 1;
			macd.dea = brick->kdata.dea;
			macd.ema12 = brick->kdata.ema12;
			macd.ema26 = brick->kdata.ema26;

			TrigerNotify(driver, brick, mode);
			mode = 1;
			price_top = price_bottom;
			brick = NewBrick(driver,price_bottom - brick_h);
			price_bottom = price_ref;
			if( price_top == price_bottom )
			{
				E15_Debug::Printf(0, "brick error 1\n");
				break;
			}
		}

		brick->base._pv_tick += driver->data->base._pv_tick;
		brick->base._pv_total = driver->data->base._pv_total;
		brick->base._volume_tick += driver->data->base._volume_tick;

		brick->base._volume_total = driver->data->base._volume_total;
		brick->base._value = driver->data->base._value;
		brick->base.OpenInterest = driver->data->base.OpenInterest;
		brick->base._time = driver->data->base._time;
		brick->base._trade_date = driver->data->base._trade_date;

		brick->kdata.close_item.date = driver->data->base._date;
		brick->kdata.close_item.seq = driver->data->base._seq;
		brick->kdata.close_item.time = driver->data->base._time;
		brick->kdata.close_item.price = driver->depth_info->tickdata->base->nPrice;

		if( driver->depth_info->tickdata->base->nPrice < brick->kdata.min_item.price )
		{
			brick->kdata.min_item.date = driver->data->base._date;
			brick->kdata.min_item.seq = driver->data->base._seq;
			brick->kdata.min_item.time = driver->data->base._time;
			brick->kdata.min_item.price = driver->depth_info->tickdata->base->nPrice;
		}
		CalcMACD(brick);
		return brick;
	}


	brick->base._pv_tick += driver->data->base._pv_tick;
	brick->base._pv_total = driver->data->base._pv_total;
	brick->base._volume_tick += driver->data->base._volume_tick;

	brick->base._volume_total = driver->data->base._volume_total;
	brick->base._value = driver->data->base._value;
	brick->base.OpenInterest = driver->data->base.OpenInterest;
	brick->base._time = driver->data->base._time;
	brick->base._trade_date = driver->data->base._trade_date;

	brick->kdata.close_item.date = driver->data->base._date;
	brick->kdata.close_item.seq = driver->data->base._seq;
	brick->kdata.close_item.time = driver->data->base._time;
	brick->kdata.close_item.price = driver->depth_info->tickdata->base->nPrice;

	if( driver->depth_info->tickdata->base->nPrice > brick->kdata.open_item.price ) //price_ref )
	{
		if( driver->depth_info->tickdata->base->nPrice > brick->kdata.max_item.price )
		{
			brick->kdata.max_item.date = driver->data->base._date;
			brick->kdata.max_item.seq = driver->data->base._seq;
			brick->kdata.max_item.time = driver->data->base._time;
			brick->kdata.max_item.price = driver->depth_info->tickdata->base->nPrice;
		}
	}
	else
	{
		if( driver->depth_info->tickdata->base->nPrice < brick->kdata.min_item.price )
		{
			brick->kdata.min_item.date = driver->data->base._date;
			brick->kdata.min_item.seq = driver->data->base._seq;
			brick->kdata.min_item.time = driver->data->base._time;
			brick->kdata.min_item.price = driver->depth_info->tickdata->base->nPrice;
		}
	}
	CalcMACD(brick);
	return brick;
}

void DiaBrickHandler::CalcMACD(DiaKlineData * data)
{
	if( !macd.is_ok )
    {
		data->kdata.ema12 = data->kdata.close_item.price;
		data->kdata.ema26 = data->kdata.ema12;
		data->kdata.diff = 0;
		data->kdata.dea = 0;

		return ;
	}

	double  x = macd.ema12 * (macd_p_s -1) + data->kdata.close_item.price *2;
	x /= (macd_p_s +1);

	data->kdata.ema12 = x;

	x = macd.ema26 * (macd_p_l -1) + data->kdata.close_item.price *2;
	x /= (macd_p_l + 1 );
	data->kdata.ema26 = x;

	data->kdata.diff = data->kdata.ema12 - data->kdata.ema26;

	x = macd.dea* (macd_p_m -1) + data->kdata.diff*2;
	x /= (macd_p_m + 1);
	data->kdata.dea = x;

	data->kdata.bar = data->kdata.diff - data->kdata.dea;
}



E15_dia_plugin_API DiaHandler * CreateDiaHandler()
{
    return new DiaBrickHandler;
}

static DiaTypeInfo l_info = {DiaDrawType_Data,0,0,-1,1};

E15_dia_plugin_API const DiaTypeInfo * GetDiaTypeInfo()
{
	return &l_info;
}
