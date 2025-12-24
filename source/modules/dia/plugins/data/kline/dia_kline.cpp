#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "dia_kline.h"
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

DiaKlineHandler::DiaKlineHandler()
{
	time_stamp = 0;
	pre_vol_total = 0;
	current_vol_total = 0;

	pre_pv = 0;
	current_pv = 0;

	current = 0;
	time_stamp_type = -1;
	time_stamp_param = 1;
	m_ticks = 0;

	m_week = 0;
	m_date = 0;
	m_multi = 0;

	macd_p_s = 12;
	macd_p_l = 26;
	macd_p_m = 9;

	pre = 0;
	dia_seq = 0;
	night_close_time = 230000;
}


DiaKlineHandler::~DiaKlineHandler()
{
	if( current != pre )
		delete current;

	delete pre;
	pre = 0;
	current = 0;

}

void DiaKlineHandler::ReadIni(E15_Ini * ini)
{
	if( !ini->SetSection("MACD") )
		return;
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


void DiaKlineHandler::Init(E15_ContractInfo *contract,DiaType * driver,DiaType * self,DiaHistoryNeed * history) //初始化，加载历史数据等操作
{
	self_type = self;

	Multiple = contract->product->Multiple;
	init_time_stamp_type(self);

	history->bar_cnt = 500; //分钟需要500
	history->data_cnt = 1;//本级别需要1根，
	night_close_time = contract->product->trade_time.night_close;

	E15_Debug::Printf(0,"%s night_close_time = %06u\n",contract->base->nick_id, night_close_time);
}


int DiaKlineHandler::calc_time_stamp(DiaDriverData * driver,unsigned int date,unsigned int ms)
{
	ms = Normalization_Time( ms,driver->ins->product->minutes_map);

	unsigned long stamp =time_stamp ;
	unsigned long multi = m_multi;
	unsigned int idate = m_date;

	switch(time_stamp_type)
	{
	case 0: //tick,方便显示数据
		m_ticks++;
		if( m_ticks < time_stamp_param)
			return 0;
		m_ticks = 0;
		return 1;
		break;
	case 1: //strcmp(dt->name,"秒")== 0
		stamp = (ms/1000) % 100;
		stamp /= time_stamp_param;
		multi = ms /  (time_stamp_param*1000);
		idate = date;
		break;
	case 2: //if( strcmp(dt->name,"分钟")== 0 )
		stamp = (ms/100000) %100;
		stamp /= time_stamp_param;

		multi = ms/10000000;
		idate = date;
		break;
	case 3: //if( strcmp(dt->name,"小时")== 0 )
		stamp = (ms/10000000);
		stamp /= time_stamp_param;
		idate = date;
		break;
	case 4: //if( strcmp(dt->name,"日")== 0 )
		stamp = date;
		idate = date;
		break;
	case 5: //周
		//思路：求出每个K线本周开始和结束的日期，
	{
		stamp = date;
		if( date <= m_week )
			return 0; //日期在本周范围内，不用更改

		int w = E15_SystemApi::GetDayWeek(date);
		idate = date;
		int i;
		for( i=w;i < 7 ; i++)
		{
			idate = E15_SystemApi::NextDate(idate);
		}
		m_week = idate;

		idate = date;
		for(i=w;i>1; i--)
		{
			idate = E15_SystemApi::PreDate(idate);
		}
		m_date = idate; //固定为周一的日期

		return 1;
	}
		break;
	case 6: //月
		stamp = date / 100;
		idate = stamp *100 +1; //固定为每月1号
		break;
	default:
		return 0;
		break;
	}

	do
	{
		if( stamp != time_stamp )
			break; //新的K线周期
		if( multi != m_multi)
			break;//新的K线周期
		if( m_date != idate)
			break;//新的K线周期
		return 0;
	}while(0);

	switch(time_stamp_type)
	{
	case 1: //strcmp(dt->name,"秒")== 0
	{
		int h = (ms/10000000);
		int m = (ms / 100000) % 100;
		int s = (m / 1000) % 100;
		dia_seq = (h*3600+ m* 60 + s) / time_stamp_param;
	}
		break;
	case 2: //if( strcmp(dt->name,"分钟")== 0 )
	{
		int h = (ms/10000000);
		int m = (ms / 100000) % 100;
		dia_seq = (h*60+ m) / time_stamp_param;
	}
		break;
	case 3: //if( strcmp(dt->name,"小时")== 0 )
		dia_seq = stamp;
		break;
	default:
		dia_seq = 1;
		break;
	}

	time_stamp = stamp;
	m_multi = multi;
	m_date = idate;
	return 1; //产生了新K线周期
}

DiaData * DiaKlineHandler::OnHistoryBar(DiaDriverData * driver,const DiaKlineData * k,DiaType * dt)
{
	DiaKlineData * new_k = realOnData(driver,current,driver->depth_info, k,dt);
	if( !new_k )
		return 0;

	if( new_k == current)
	{
		if( new_k->base._state == 2 )
		{
			return new_k;
		}
		return 0;
	}
	//if( 新增的K线，也提交一次，

	if( current && current->base._state != 2 )//避免历史数据重新计算
	{
		current->base._state = 2;
		CalcMACD(current,pre);
		CalcATR(current,pre);

		TrigerNotify(driver,current,2);
	}
	if( pre != current )
		delete pre;
	pre = current;

	current = new_k;

	if( current->base._state == 2 )
	{
		CalcMACD(current,pre);
		CalcATR(current,pre);
		return current;
	}
	//历史数据，不提交临时K线
	return new_k;
}

void DiaKlineHandler::init_time_stamp_type(DiaType * dt)
{
	if( time_stamp_type >=0  )
		return ;

	if( dt->param <= 0)
	{
		time_stamp_type = -1;
		return;
	}
	time_stamp_param = dt->param;

	if( strcmp(dt->name,"tick")== 0 )
	{
		time_stamp_type = 0;
		return;
	}
	if( strcmp(dt->name,"秒")== 0 )
	{
		time_stamp_type = 1;
		return;
	}
	if( strcmp(dt->name,"分钟")== 0 )
	{
		time_stamp_type = 2;
		return;
	}
	if( strcmp(dt->name,"小时")== 0 )
	{
		time_stamp_type = 3;
		return;
	}
	if( strcmp(dt->name,"日")== 0 )
	{
		time_stamp_type = 4;
		return;
	}
	if( strcmp(dt->name,"周")== 0 )
	{
		time_stamp_type = 5;
		return;
	}
	if( strcmp(dt->name,"月")== 0 )
	{
		time_stamp_type = 6;
		return;
	}
	time_stamp_type = 2; //默认分钟级别
}

void DiaKlineHandler::Reset()
{
	
	if( current != pre )
		delete current;
	delete pre;

	pre = 0;
	current = 0;

	time_stamp = 0;
	m_date = 0;
	m_multi = 0;
	m_week = 0;
	pre_vol_total = 0;
	current_vol_total = 0;
	pre_pv = 0;
	current_pv = 0;
	dia_seq = 0;
}

DiaData * DiaKlineHandler::RawHandleOnData(DiaDriverData * driver)
{
	DiaKlineData * new_k = realOnData(driver,current,driver->depth_info);
	if( !new_k )
		return 0;

	if( new_k == current)
		return new_k;

	if( current && current->base._state != 2 )//避免历史数据重新计算
	{
		current->base._state = 2;
		if( driver->history_flag )
		{
			CalcMACD(current,pre);
			CalcATR(current,pre);
		}
		if( driver->history_flag )
			TrigerNotify(driver,current,1);
		else
			TrigerNotify(driver,current,2);
	}

	if( pre != current )
		delete pre;
	pre = current;

	current = new_k;

	return new_k;
}

DiaData * DiaKlineHandler::OnStatus(DiaDriverData * driver,const TradeStatus * iStatus)
{
	if( !current )
		return 0;
	if( current->base._state == 2 )
		return 0;
	if( iStatus->state != '6' && iStatus->state != '1' )
		return 0;

	int triger = 0;

	//小于等于15分钟周期的都需要完成
	switch(time_stamp_type)
	{
	case 0:
		triger = 1;
		break;
	case 1: //strcmp(dt->name,"秒")== 0
		triger = 1;
		break;
	case 2: //if( strcmp(dt->name,"分钟")== 0 )
	{
		if( time_stamp_param <= 30 )
		{
			triger = 1;
			break;
		}
		if (iStatus->time > 112900 )
		{
			//11点半以后，午盘收盘，或者夜盘收盘
			triger = 1;
			break;
		}
		if (iStatus->time < 30000 ) //030000
		{
			//3点以前，也盘收盘
			triger = 1;
			break;
		}
	}
		break;
	case 3: //小时
		//小休的时间，不处理
		if (iStatus->time > 112900 )
		{
			//11点半以后，午盘收盘，或者夜盘收盘
			triger = 1;
			break;
		}
		if (iStatus->time < 30000 )
		{
			//3点以前，也盘收盘
			triger = 1;
			break;
		}
		break;
	default:
	{
		if( iStatus->state != '6' )
			break;
		unsigned day = E15_SystemApi::NextDate(iStatus->day);
		if( !calc_time_stamp(driver,day,iStatus->time*1000) )
			break;
		triger = 1;
		break;
	}
	}
	if( !triger )
		return 0;

	CalcMACD(current,pre);
	CalcATR(current,pre);
	//收盘，所有K线均结束
	current->base._state = 2;//标记为已完成
	TrigerNotify(driver,current,2);
	return 0;
}

DiaData * DiaKlineHandler::OnData(DiaDriverData * driver) //输入一个数据，可能产生一个新的数据,用来做链式反应
{
	DiaData * ret = RawHandleOnData(driver);
	current_pv = driver->depth_info->tickdata->base->iTurnover;
	return ret;
}

DiaKlineData * DiaKlineHandler::realOnData(DiaDriverData * driver,DiaKlineData * kline,const DiaDataTrigerDepthInfo * depth_info,const DiaKlineData * k,DiaType * dt)
{
	if( dt == self_type )
	{
		if( !kline )
			kline = new DiaKlineData();
		*kline = *k;
		InitSeq(k->base._date, k->base._seq+1);

		m_date = k->base._date;

		pre_vol_total = current_vol_total ;
		pre_pv = current_pv ;

		current_vol_total = depth_info->tickdata->base->iVolume;
		current_pv = depth_info->tickdata->base->iTurnover;

		return kline;
	}


	int new_k_cycle = 0;//calc_time_stamp(depth_info->tickdata->base->_date,depth_info->tickdata->base->_time);
	if( time_stamp_type < 4 )//日线以下，按
		new_k_cycle = calc_time_stamp(driver,depth_info->tickdata->base->nActionDay, depth_info->tickdata->base->nTime);
	else
		new_k_cycle = calc_time_stamp(driver,depth_info->tickdata->base->nTradeDay,depth_info->tickdata->base->nTime);

	if( !kline )
	{
		if( time_stamp_type < 4 )
			m_date = depth_info->tickdata->base->nActionDay;
		else
			m_date = depth_info->tickdata->base->nTradeDay;
		new_k_cycle = 1;
	}

	if( new_k_cycle )
    {
		pre_vol_total = current_vol_total ;
		pre_pv = current_pv ;

		DiaKlineData * new_k = new DiaKlineData();

		kline = new_k;

		kline->base._volume_tick = depth_info->tickdata->base->tick_volume;

		if( depth_info->tickdata->base->iTurnover > pre_pv )
			kline->base._pv_tick = depth_info->tickdata->base->iTurnover - pre_pv;
		else
			kline->base._pv_tick = depth_info->tickdata->base->iTurnover;

		current_vol_total = depth_info->tickdata->base->iVolume;
		current_pv = depth_info->tickdata->base->iTurnover;

		kline->base._date = m_date; //对于周线，则为周的最后一天日期
		kline->base._seq = NextTicks(kline->base._date,dia_seq );

		kline->base._volume_total = depth_info->tickdata->base->iVolume;
		kline->base._value = depth_info->tickdata->base->nPrice;
		kline->base.OpenInterest = depth_info->tickdata->base->OpenInterest;
		kline->base._time = depth_info->tickdata->base->nTime;
		kline->base._trade_date = depth_info->tickdata->base->nTradeDay;

		if( k )
		{
			kline->kdata.open_item = k->kdata.open_item;
			kline->kdata.close_item = k->kdata.close_item;
			kline->kdata.max_item = k->kdata.max_item;
			kline->kdata.min_item = k->kdata.min_item;
			kline->base._volume_tick = k->base._volume_tick;
		}
		else
		{
			if( depth_info->min_block )
			{ //分钟行情块(高速回测模式下)
				kline->kdata.open_item = depth_info->min_block->info->kinfo.data.open_item;
				kline->kdata.close_item = depth_info->min_block->info->kinfo.data.close_item;
				kline->kdata.max_item = depth_info->min_block->info->kinfo.data.max_item;
				kline->kdata.min_item = depth_info->min_block->info->kinfo.data.min_item;
				if( current_vol_total > pre_vol_total )
					kline->base._volume_tick = current_vol_total - pre_vol_total;
			}
			else
			{
				kline->kdata.open_item.price = depth_info->tickdata->base->nPrice;
				kline->kdata.open_item.date = depth_info->tickdata->base->nActionDay;
				kline->kdata.open_item.time = depth_info->tickdata->base->nTime;
				kline->kdata.open_item.seq = depth_info->tickdata->base->nTime;

				kline->kdata.close_item.price = depth_info->tickdata->base->nPrice;
				kline->kdata.close_item.date = depth_info->tickdata->base->nActionDay;
				kline->kdata.close_item.time = depth_info->tickdata->base->nTime;
				kline->kdata.close_item.seq = depth_info->tickdata->base->nTime;

				kline->kdata.max_item.price = depth_info->tickdata->base->nPrice;
				kline->kdata.max_item.date = depth_info->tickdata->base->nActionDay;
				kline->kdata.max_item.time = depth_info->tickdata->base->nTime;
				kline->kdata.max_item.seq = depth_info->tickdata->base->nTime;

				kline->kdata.min_item.price = depth_info->tickdata->base->nPrice;
				kline->kdata.min_item.date = depth_info->tickdata->base->nActionDay;
				kline->kdata.min_item.time = depth_info->tickdata->base->nTime;
				kline->kdata.min_item.seq = depth_info->tickdata->base->nTime;
			}
		}

		kline->base._pv_tick = depth_info->tickdata->base->iTurnover;
		//kline->kdata.kinetic = 0;//depth_info->tickdata->kinetic;
		kline->kdata.kinetic = depth_info->tickdata->base->tick_volume * depth_info->tickdata->base->nPrice;

		if( !k )
		{
			if(current && current->kdata.ema26 == 0 )
			{
				CalcMACD(current,pre);
				CalcATR(current,pre);
			}
			else
			{
				CalcMACD(kline,current);
				CalcATR(kline,pre);
			}
		}
		return kline;
    }
	current_vol_total = depth_info->tickdata->base->iVolume;

	if( depth_info->min_block )
	{
		if( current_vol_total > pre_vol_total )
			kline->base._volume_tick = current_vol_total - pre_vol_total;
		depth_info->tickdata->base->iVolume - depth_info->min_block->items.depth->iVolume; //不太准，缺少第一个tick
	}
	else
	{
		kline->base._volume_tick += depth_info->tickdata->base->tick_volume;

		current_pv = depth_info->tickdata->base->iTurnover;
		kline->base._pv_tick += depth_info->tickdata->base->iTurnover - pre_pv;
	}

	kline->kdata.kinetic += 0;

	int do_calc_macd = kline->kdata.close_item.price != depth_info->tickdata->base->nPrice;

	kline->base._value = depth_info->tickdata->base->nPrice;
	kline->base.OpenInterest = depth_info->tickdata->base->OpenInterest;
	kline->base._time = depth_info->tickdata->base->nTime;
	kline->base._trade_date = depth_info->tickdata->base->nTradeDay;

	if( k )
	{
		kline->base._volume_tick += k->base._volume_tick;
		kline->kdata.close_item = k->kdata.close_item;

		if( k->kdata.max_item.price >= kline->kdata.max_item.price )
			kline->kdata.max_item = k->kdata.max_item;
		if( k->kdata.min_item.price <= kline->kdata.min_item.price )
			kline->kdata.min_item = k->kdata.min_item;
	}
	else
	{
		kline->kdata.close_item.price = depth_info->tickdata->base->nPrice;
		kline->kdata.close_item.date = depth_info->tickdata->base->nActionDay;
		kline->kdata.close_item.time = depth_info->tickdata->base->nTime;
		kline->kdata.close_item.seq = depth_info->tickdata->base->nTime;

		if( depth_info->min_block )
		{
			if( depth_info->min_block->info->kinfo.data.max_item.price >= kline->kdata.max_item.price )
			{
				kline->kdata.max_item = depth_info->min_block->info->kinfo.data.max_item;
			}
			if( depth_info->min_block->info->kinfo.data.min_item.price <= kline->kdata.min_item.price )
			{
				kline->kdata.min_item = depth_info->min_block->info->kinfo.data.min_item;
			}
		}
		else
		{
			if( depth_info->tickdata->base->nPrice >= kline->kdata.max_item.price )
			{
				kline->kdata.max_item.price = depth_info->tickdata->base->nPrice;
				kline->kdata.max_item.date = depth_info->tickdata->base->nActionDay;
				kline->kdata.max_item.time = depth_info->tickdata->base->nTime;
				kline->kdata.max_item.seq = depth_info->tickdata->base->nTime;
			}
			if( depth_info->tickdata->base->nPrice <= kline->kdata.min_item.price )
			{
				kline->kdata.min_item.price = depth_info->tickdata->base->nPrice;
				kline->kdata.min_item.date = depth_info->tickdata->base->nActionDay;
				kline->kdata.min_item.time = depth_info->tickdata->base->nTime;
				kline->kdata.min_item.seq = depth_info->tickdata->base->nTime;
			}
		}

	}
	if(!k && do_calc_macd )
	{
		CalcMACD(kline,pre);
		CalcATR(kline,pre);
	}

	return kline;
}

void DiaKlineHandler::CalcMACD(DiaKlineData * data,DiaKlineData * ref_pre)
{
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

void DiaKlineHandler::CalcATR(DiaKlineData * data,DiaKlineData * ref_pre)
{
	long long k_close_pre = ref_pre ? ref_pre->kdata.close_item.price : data->kdata.min_item.price;
	do
	{
		if ( k_close_pre < data->kdata.min_item.price )
		{
			ll_temp = data->kdata.max_item.price - k_close_pre;
			break;
		}
		if (k_close_pre > data->kdata.max_item.price )
		{
			ll_temp = k_close_pre - data->kdata.min_item.price;
			break;
		}
		ll_temp = data->kdata.max_item.price - data->kdata.min_item.price;
	} while (0);
	
	if( !ref_pre )
	{
		data->kdata.ATR = ll_temp;
		return;
	}

	if( ref_pre->kdata.ATR == 0)
	{
		data->kdata.ATR = ll_temp;
		return;
	}
	if (ll_temp == 0 )
	{
		data->kdata.ATR = ref_pre->kdata.ATR;
		return;
	}

	data->kdata.ATR = (ref_pre->kdata.ATR*22 + ll_temp*2) / 24;
}

E15_dia_plugin_API DiaHandler * CreateDiaHandler()
{
    return new DiaKlineHandler;
}

static DiaTypeInfo l_info = {DiaDrawType_Data,0,0,-1,1};

E15_dia_plugin_API const DiaTypeInfo * GetDiaTypeInfo()
{
	return &l_info;
}
