#include <string.h>

#include "E15_system.h"

#include "stock_data.h"

#include "E15_ArbitrageObj.h"
#include "E15_InstrumentObj.h"
#include "E15_DepthObj.h"

E15_QIF_ArbitrageObj::E15_QIF_ArbitrageObj()
{
	ins = 0;
	a = 0;
	b = 0;

	uuid.uuid = 0;
	price = 0;
	init_ok = 0;

	vol_a = 1;
	vol_b = 1;

	on_depth = 0;
	cb_obj  = 0;

}

E15_QIF_ArbitrageObj::~E15_QIF_ArbitrageObj()
{

}

void E15_QIF_ArbitrageObj::SetCallback(void (*ondepth)(E15_QIF_Instrument * ins,void * obj),void * obj )
{
	on_depth = ondepth;
	cb_obj = obj;
}

void E15_QIF_ArbitrageObj::Init(E15_QIF_Instrument * ar,E15_QIF_Instrument * _a,E15_QIF_Instrument * _b)
{
	SetArbitrage(ar);
	SetFirst(_a);
	SetSecond(_b);

	do
	{
		if( !ins )
			break;
		if( !a )
			break ;
		if( !b )
			break;
		init_ok = 1;
	}while(0);
}
void E15_QIF_ArbitrageObj::SetArbitrage(E15_QIF_Instrument * ar)
{
	ins = ar;
	do
	{
		if( !ins )
			break;
		if( !a )
			break ;
		if( !b )
			break;
		init_ok = 1;
	}while(0);
	if( !ins )
		return ;
	if( ins->ar_info == this )
		return ;

	if( ins->ar_info )
		delete ins->ar_info;
	ins->ar_info = this;
}

void E15_QIF_ArbitrageObj::SetFirst(E15_QIF_Instrument * _a)
{
	a = _a;
	do
	{
		if( !ins )
			break;
		if( !a )
			break ;
		if( !b )
			break;
		init_ok = 1;
	}while(0);
	if( !a )
		return;
	if ( !a->ar_ref )
		a->ar_ref = new E15_Queue(0,0);
	E15_QIF_ArbitrageRef * ref = new E15_QIF_ArbitrageRef ;
	ref->ar = this;
	a->ar_ref->PutTail(ref);

}
void E15_QIF_ArbitrageObj::SetSecond(E15_QIF_Instrument * _b)
{
	b = _b;
	do
	{
		if( !ins )
			break;
		if( !a )
			break ;
		if( !b )
			break;
		init_ok = 1;
	}while(0);
	if( !b )
		return;
	if ( !b->ar_ref )
		b->ar_ref = new E15_Queue(0,0);
	E15_QIF_ArbitrageRef * ref = new E15_QIF_ArbitrageRef ;
	ref->ar = this;
	b->ar_ref->PutTail(ref);
}


void E15_QIF_ArbitrageObj::OnDepth(E15_QIF_Instrument * _ins)
{
	if( !on_depth )
		return ; //不需要的
	if( !init_ok )
		return;
	if( !a->depth->base.iVolume )
		return ;
	if( !b->depth->base.iVolume )
		return ;//成交量不正确，忽略
	if( a->depth->base.nTradeDay != b->depth->base.nTradeDay )
		return ;//避免错误的数据

	E15_QIF_Instrument * xx = b;
	if( _ins == b )
		xx = a;

	long diff = E15_SystemApi::DiffTime(_ins->depth->base.nTime,xx->depth->base.nTime);
	do
	{
		if( diff < 300 )
			break;
		if( diff > 1200 && diff < 60000*10)
			break;//10分钟以内认为有效
		return ;
	}while(0);

	((E15_QIF_InstrumentObj*)ins)->pre_tick_buffer = *((E15_QIF_InstrumentObj*)ins)->depth;

	((E15_QIF_InstrumentObj*)ins)->product->pre.iTurnover = ((E15_QIF_InstrumentObj*)ins)->product->latest.iTurnover;
	((E15_QIF_InstrumentObj*)ins)->product->pre.iVolume = ((E15_QIF_InstrumentObj*)ins)->product->latest.iVolume;
	((E15_QIF_InstrumentObj*)ins)->product->pre.OpenInterest = ((E15_QIF_InstrumentObj*)ins)->product->latest.OpenInterest;

	((E15_QIF_InstrumentObj*)ins)->product->latest.iTurnover -= ((E15_QIF_InstrumentObj*)ins)->pre_tick->base.iTurnover;
	((E15_QIF_InstrumentObj*)ins)->product->latest.iVolume -= ((E15_QIF_InstrumentObj*)ins)->pre_tick->base.iVolume;
	((E15_QIF_InstrumentObj*)ins)->product->latest.OpenInterest -= ((E15_QIF_InstrumentObj*)ins)->pre_tick->base.OpenInterest;



	((E15_QIF_InstrumentObj*)ins)->product->depth_time.uuid = _ins->depth->base.uuid;

	((E15_QIF_InstrumentObj*)ins)->depth_data->depth->base.bid_ask.Bid = a->depth->base.bid_ask.Bid - b->depth->base.bid_ask.Ask;
	((E15_QIF_InstrumentObj*)ins)->depth_data->depth->base.bid_ask.Ask = a->depth->base.bid_ask.Ask - b->depth->base.bid_ask.Bid;
	((E15_QIF_InstrumentObj*)ins)->depth_data->depth->base.uuid = _ins->depth->base.uuid;

	if ( ((E15_QIF_InstrumentObj*)ins)->depth_data->depth->base.bid_ask.Bid > ((E15_QIF_InstrumentObj*)ins)->depth_data->depth->base.nPrice )
		((E15_QIF_InstrumentObj*)ins)->depth_data->depth->base.nPrice = ((E15_QIF_InstrumentObj*)ins)->depth_data->depth->base.bid_ask.Bid;
	else if( ((E15_QIF_InstrumentObj*)ins)->depth_data->depth->base.bid_ask.Ask < ((E15_QIF_InstrumentObj*)ins)->depth_data->depth->base.nPrice )
	{
		((E15_QIF_InstrumentObj*)ins)->depth_data->depth->base.nPrice = ((E15_QIF_InstrumentObj*)ins)->depth_data->depth->base.bid_ask.Ask;
	}
	else
		((E15_QIF_InstrumentObj*)ins)->depth_data->depth->base.nPrice = a->price_ar - b->price_ar;

	((E15_QIF_InstrumentObj*)ins)->depth_data->depth->base.bid_ask.BidVolume = a->depth->base.bid_ask.BidVolume < b->depth->base.bid_ask.AskVolume ? a->depth->base.bid_ask.BidVolume :b->depth->base.bid_ask.AskVolume;
	((E15_QIF_InstrumentObj*)ins)->depth_data->depth->base.bid_ask.AskVolume = a->depth->base.bid_ask.AskVolume < b->depth->base.bid_ask.BidVolume ? a->depth->base.bid_ask.AskVolume :b->depth->base.bid_ask.BidVolume;
	long long vol = a->depth->base.iVolume + b->depth->base.iVolume;

	if( ((E15_QIF_InstrumentObj*)ins)->depth_data->depth->base.nTradeDay == ins->depth->base.nTradeDay )
		((E15_QIF_InstrumentObj*)ins)->depth_data->depth->base.tick_volume = vol - ((E15_QIF_InstrumentObj*)ins)->depth_data->depth->base.iVolume;

	((E15_QIF_InstrumentObj*)ins)->depth_data->depth->base.price_amplification = a->depth->base.price_amplification;
	((E15_QIF_InstrumentObj*)ins)->depth_data->depth->base.OpenInterest = a->depth->base.OpenInterest < b->depth->base.OpenInterest ? a->depth->base.OpenInterest :b->depth->base.OpenInterest;
	((E15_QIF_InstrumentObj*)ins)->depth_data->depth->base.iVolume = vol;
	((E15_QIF_InstrumentObj*)ins)->depth_data->depth->fix.PreClose = a->depth->fix.PreClose - b->depth->fix.PreClose;
	((E15_QIF_InstrumentObj*)ins)->depth_data->depth->fix.OpenPrice = a->depth->fix.OpenPrice - b->depth->fix.OpenPrice;
	((E15_QIF_InstrumentObj*)ins)->depth_data->depth->fix.SettlementPrice = a->depth->fix.SettlementPrice - b->depth->fix.SettlementPrice;
	((E15_QIF_InstrumentObj*)ins)->depth_data->depth->fix.PreSettlementPrice = (a->depth->fix.PreSettlementPrice - b->depth->fix.PreSettlementPrice);
	((E15_QIF_InstrumentObj*)ins)->depth_data->depth->base.nTradeDay = _ins->depth->base.nTradeDay;

	((E15_QIF_InstrumentObj*)ins)->product->latest.iTurnover -= ((E15_QIF_InstrumentObj*)ins)->depth->base.iTurnover;
	((E15_QIF_InstrumentObj*)ins)->product->latest.iVolume -= ((E15_QIF_InstrumentObj*)ins)->depth->base.iVolume;
	((E15_QIF_InstrumentObj*)ins)->product->latest.OpenInterest -= ((E15_QIF_InstrumentObj*)ins)->depth->base.OpenInterest;

	if( !on_depth )
		return ;
	if( uuid.uuid > ins->depth->base.uuid )
		return ;
	do
	{
		if( uuid.uuid != ins->depth->base.uuid )
			break;
		if( price != ins->depth->base.nPrice)
			break;
		return ;
	}while(0);
	uuid.uuid = ins->depth->base.uuid;
	price = ins->depth->base.nPrice;

	((E15_QIF_InstrumentObj*)ins)->update_delta();
	on_depth(ins,cb_obj);
}

extern "C"
{
	E15_InstrumentMgr_API E15_QIF_Arbitrage * Create_E15_QIF_Arbitrage()
	{
		return new E15_QIF_ArbitrageObj;
	}
};
