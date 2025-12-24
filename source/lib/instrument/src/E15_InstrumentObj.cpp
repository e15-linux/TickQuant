#include <string.h>

#include "stock_data.h"

#include "E15_InstrumentObj.h"
#include "E15_DepthObj.h"



E15_QIF_InstrumentObj::E15_QIF_InstrumentObj()
{
	memset(&info_data,0,sizeof(info_data) );
	memset(&baseinfo,0,sizeof(baseinfo));

	memset(&pre_tick_buffer,0,sizeof(pre_tick_buffer) );
	memset(&tick_delta,0,sizeof(tick_delta));

	memset(&margin,0,sizeof(margin));
	memset(&charge,0,sizeof(charge));
	rate.margin = &margin;
	rate.charge = &charge;
	
	id = 0;
	nick = 0;
	nick_id = 0;
	UnderlyingInstrID = 0;
	pid = 0;
	time_status_id.uuid = 0;

	flags = 0;
	first_create = 1;

	index_in_prodoct = 0;

	user_obj = 0;
	info = &info_data;
	product = 0; //对应的产品信息

	info->base = &baseinfo;
	info->product = 0;

	baseinfo.day_min = -1;
	baseinfo.rate = &rate;

	depth_data = new E15_DepthDataObj;
	depth = depth_data->depth;
	uuid.id = 0;
	f_del_obj = 0;
	first_create = 1;

	//仅仅为了方便写代码给的别名
	trade_obj = 0;
	quote_obj = 0;
	strategy_obj = 0;
	admin_obj = 0;

	cancel_index = 0; 	//撤单次数
	disable_open = 0;	//禁止开仓

	ar_info = 0;//套利合约，对应的套利合约信息
	ar_ref = 0;
	price_ar = 0;
	pre_tick = &pre_tick_buffer;
	delta = &tick_delta;
	hash = 0;
}

E15_QIF_InstrumentObj::~E15_QIF_InstrumentObj()
{
	delete depth_data;
	if( f_del_obj && user_obj )
		f_del_obj(user_obj);

	user_obj = 0;
	f_del_obj = 0;
	delete nick;
	delete ar_info;
	delete ar_ref;
	delete UnderlyingInstrID;
}

InstrumentBaseInfo * E15_QIF_InstrumentObj::InstrumentInfo()
{
	return &baseinfo;
}

ProductBaseInfo * 	 E15_QIF_InstrumentObj::ProductInfo()
{
	if( !product )
		return 0;

	return &product->base;
}

unsigned int  E15_QIF_InstrumentObj::SetDepthBase(const MarketDepthBase2 * base)
{
	if( base->uuid > product->depth_time.uuid )
	{
		product->depth_time.uuid = base->uuid;
	}
	if( product->depth_trade_day != base->nTradeDay )
	{
		product->depth_trade_day = base->nTradeDay;
		product->depth_cnt = 1;
	}
	else
	{
		product->depth_cnt++;
	}
		
	if( !depth_data->depth->base.uuid )
	{
		price_ar = base->nPrice;
	}
	unsigned int vol = 0 ;
	do
	{
		if( !depth->base.nTradeDay )
			break;
		if( depth->base.nTradeDay != base->nTradeDay )
			break;
		if( base->iVolume < depth->base.iVolume)
			break;
		vol = base->iVolume - depth->base.iVolume;
	}while(0);

	pre_tick_buffer = *depth;

	product->pre.iTurnover = product->latest.iTurnover;
	product->pre.iVolume = product->latest.iVolume;
	product->pre.OpenInterest = product->latest.OpenInterest;

	product->latest.iTurnover -= pre_tick->base.iTurnover;
	product->latest.iVolume -= pre_tick->base.iVolume;
	product->latest.OpenInterest -= pre_tick->base.OpenInterest;

	return vol;
}

E15_QIF_DepthData * E15_QIF_InstrumentObj::Replace(E15_QIF_DepthData * data)
{
	unsigned int vol = SetDepthBase(&data->depth->base);

	E15_QIF_DepthData * ret = depth_data;
	depth_data = data;
	depth = depth_data->depth;

	product->latest.iTurnover += depth->base.iTurnover;
	product->latest.iVolume += depth->base.iVolume;
	product->latest.OpenInterest += depth->base.OpenInterest;

	depth_data->depth->base.tick_volume = vol;

	update_delta();
	calc_ar();
	return ret;
}

E15_QIF_DepthData * E15_QIF_InstrumentObj::Copy(const E15_QIF_DepthData * data)
{
	unsigned int vol = SetDepthBase(&data->depth->base);

	E15_QIF_DepthData * ret = depth_data;
	depth_data->Copy(data);
	depth = depth_data->depth;
	
	product->latest.iTurnover += depth->base.iTurnover;
	product->latest.iVolume += depth->base.iVolume;
	product->latest.OpenInterest += depth->base.OpenInterest;

	depth_data->depth->base.tick_volume = vol;

	update_delta();
	calc_ar();
	return ret;
}

E15_QIF_DepthData * E15_QIF_InstrumentObj::SetDepth(const MarketDepthData2 * tick )
{
	return SetDepth(&tick->base,&tick->fix);
}

E15_QIF_DepthData * E15_QIF_InstrumentObj::SetDepth(const MarketDepthBase2 * base,const MarketDepthFix * ext)
{
	unsigned int vol = SetDepthBase(base);

	depth_data->depth->base = *base;
	depth_data->depth->fix = *ext;
	depth_data->depth->base.tick_volume = vol;

	product->latest.iTurnover += depth->base.iTurnover;
	product->latest.iVolume += depth->base.iVolume;
	product->latest.OpenInterest += depth->base.OpenInterest;
	update_delta();
	calc_ar();
	return depth_data;
}

E15_QIF_DepthData * E15_QIF_InstrumentObj::SetDepth(const E15_String * _s)
{
	const char * ptr = _s->c_str();
    const char * ins_id = 0;
    const MarketDepthData2 * tick = 0;
    int data_len = Decode_InstrumentPreData(ptr,_s->Length(),&ins_id,(const char **)&tick);
	if( data_len < sizeof(MarketDepthBase2) )
		return depth_data;

	unsigned int vol = SetDepthBase(&tick->base);

	depth_data->Import(_s);

	depth_data->depth->base.tick_volume = vol;

	product->latest.iTurnover += depth->base.iTurnover;
	product->latest.iVolume += depth->base.iVolume;
	product->latest.OpenInterest += depth->base.OpenInterest;
	depth = depth_data->depth;
	update_delta();
	calc_ar();
	return depth_data;
}

E15_QIF_DepthData * E15_QIF_InstrumentObj::SetDepth(const MarketDepthFull * df)
{
	unsigned int vol = SetDepthBase(df->base);
	depth_data->SetDepth(nick_id,df);
	depth_data->depth->base.tick_volume = vol;

	depth = depth_data->depth;

	product->latest.iTurnover += depth->base.iTurnover;
	product->latest.iVolume += depth->base.iVolume;
	product->latest.OpenInterest += depth->base.OpenInterest;
	update_delta();
	calc_ar();

	return depth_data ;
}

E15_QIF_DepthData * E15_QIF_InstrumentObj::SetSettlement(long long settlement_price)
{
	depth_data->depth->fix.SettlementPrice = settlement_price;
	return depth_data;
}

void E15_QIF_InstrumentObj::SetData(void * obj,void (*del_obj)(void *))
{
	f_del_obj = del_obj;
	data = obj;
}

E15_Value * E15_QIF_InstrumentObj::Dump(E15_Value * product)
{
	E15_Value * ins = product->InsertS("ins");
	E15_Value * vt = ins->InsertS(nick_id);
	vt->SetSS("i", nick_id);
	vt->SetSS("p", info->product->id);
	vt->SetSI("ms",info->base->master_flag);
	vt->SetSI("O",info->base->OpenDate );
	vt->SetSI("E",info->base->ExpireDate );
	vt->SetSI("v",info->base->is_virtual);	//虚拟出来的主力连续
	vt->SetSS("ui",info->base->UnderlyingInstrID);
	return vt;
}

int do_calc_ar(E15_QIF_ArbitrageRef * ref,E15_QIF_Instrument * ins)
{
	ref->ar->OnDepth(ins);
	return 0;
}

void E15_QIF_InstrumentObj::calc_ar()
{
	if( !ar_ref )
		return ;
	if( depth->base.bid_ask.Bid > price_ar )
		price_ar = depth->base.bid_ask.Bid;
	else if( depth->base.bid_ask.Ask < price_ar)
		price_ar = depth->base.bid_ask.Ask;

	ar_ref->each( (int (*)(E15_Object *,void *))do_calc_ar, this);
}

void E15_QIF_InstrumentObj::update_delta()
{
	tick_delta.money = depth->base.iTurnover - pre_tick->base.iTurnover;
	tick_delta.vol = depth->base.iVolume - pre_tick->base.iVolume;
	tick_delta.pos = (long )depth->base.OpenInterest - (long )pre_tick->base.OpenInterest;
	tick_delta.turnover = 0;
	tick_delta.bid = 0;//主动买单成交量
	tick_delta.ask = 0;//主动卖单成交量
	tick_delta.open_close = 0; //双开
	tick_delta.cancel.bid = 0;
	tick_delta.cancel.ask = 0;
	const MarketDepthData2 * ptick = pre_tick;
	if( pre_tick->base.nTradeDay != depth->base.nTradeDay )
	{
		 tick_delta.vol = 0;
		 tick_delta.money = 0;
		 tick_delta.pos = 0;
		 return ;//非同一个交易日，不做判断
	}

	//bid增大，无法判断
	if( pre_tick->base.bid_ask.Bid == depth->base.bid_ask.Bid )
		tick_delta.cancel.bid = (long)pre_tick->base.bid_ask.BidVolume - (long)depth->base.bid_ask.BidVolume;
	else if( pre_tick->base.bid_ask.Bid > depth->base.bid_ask.Bid )
		tick_delta.cancel.bid = pre_tick->base.bid_ask.BidVolume; //买价消失
	//ask减小，无法判断
	if( pre_tick->base.bid_ask.Ask == depth->base.bid_ask.Ask )
		tick_delta.cancel.ask = (long)pre_tick->base.bid_ask.AskVolume - (long)depth->base.bid_ask.AskVolume;
	else if( pre_tick->base.bid_ask.Ask < depth->base.bid_ask.Ask ) //卖价消失
		tick_delta.cancel.ask = pre_tick->base.bid_ask.AskVolume;

	do
	{
		if( tick_delta.vol == 0 )
			break; //成交量为0，仅仅挂单更改

		if( ptick->base.bid_ask.Ask == ptick->base.dyn.LowerLimitPrice )
		{
			tick_delta.bid = tick_delta.vol;
			break;
		}
		if( ptick->base.bid_ask.Bid == ptick->base.dyn.UpperLimitPrice )
		{
			tick_delta.bid = 0;
			break;
		}
		if( pre_tick->base.bid_ask.Ask <= pre_tick->base.bid_ask.Bid )
		{
			tick_delta.bid = 0;
			break;
		}
		tick_delta.bid = (tick_delta.money - tick_delta.vol*pre_tick->base.bid_ask.Bid*info->product->Multiple) ;
		tick_delta.bid /= (pre_tick->base.bid_ask.Ask - pre_tick->base.bid_ask.Bid );
		tick_delta.bid /= info->product->Multiple;
		if( tick_delta.bid > tick_delta.vol )
			tick_delta.bid = tick_delta.vol;
		if( tick_delta.bid < 0 )
			tick_delta.bid = 0;
	}while(0);

	tick_delta.ask = tick_delta.vol - tick_delta.bid;

	if( tick_delta.pos < 0 )
	{
		tick_delta.turnover = tick_delta.vol + tick_delta.pos;
		tick_delta.open_close = -tick_delta.pos;
	}
	else
	{
		tick_delta.open_close = tick_delta.pos;
		tick_delta.turnover = tick_delta.vol - tick_delta.pos;
	}
	if( tick_delta.cancel.bid <= tick_delta.ask )
		tick_delta.cancel.bid = 0;
	else
		tick_delta.cancel.bid -= tick_delta.ask;

	if( tick_delta.cancel.ask < tick_delta.bid )
		tick_delta.cancel.ask = 0;
	else
		tick_delta.cancel.ask -= tick_delta.bid;
}
