#include "admin_server.h"
#include "admin_utils.h"
#include "admin_data.h"

#include "price_info.h"
#include "position.h"

int json_pos(StrategyPositionItem * task,E15_Value * pos)
{
	//uuid=[日期，时间，策略id,级别，流水号];
	E15_Value * v = pos->InsertAt(-1);
	v->InsertS("ins")->SetData(task->ins->ref->ins_id);
	v->InsertS("dir")->SetData(task->dir);
	v->InsertS("v")->SetData(task->volume);
	v->InsertS("o")->SetData(task->price);
	v->InsertS("uuid")->SetRef(&task->uuid_fmt);
	E15_Value * resid = v->InsertS("resid");
	resid->AppendUInt(task->resid.h);
	resid->AppendUInt(task->resid.l);
	return 0;
}


int do_build_depth_info(E15_TreeItem * obj,E15_Value * arr)
{
	InstrumentPriceRef * ref = (InstrumentPriceRef*)obj->user_obj;
	if( !ref->ins )
		return 0;
	if( ref->ins->quote_obj->price_notify == ref->ins->depth->base.nPrice )
		return 0;

	arr->InsertS(obj->Path())->SetData(ref->ins->depth->base.nPrice);
	return 0;
}

int force_build_depth_info(E15_TreeItem * obj,E15_Value * arr)
{
	InstrumentPriceRef * ref = (InstrumentPriceRef*)obj->user_obj;
	if( !ref->ins )
		return 0;
	arr->InsertS(obj->Path())->SetData(ref->ins->depth->base.nPrice);
	return 0;
}

int do_real_notify(AppItem * ue,TradeAdminServer * ser)
{
	ser->AdminNotifyDepth(ue,0);

	if( ue->user )
		ue->user->force_notify = 0;

	if( ue->strategy )
		ue->strategy->force_notify = 0;

	return 0;
}

int do_reset_notify_price(InstrumentPriceRef * ref,void *)
{
	if( !ref->ins )
		return 0;
	ref->ins->quote_obj->price_notify = ref->ins->depth->base.nPrice;
	ref->ins->quote_obj->price_calc = ref->ins->depth->base.nPrice;
	return 0;
}

int fBuildStrategyServerInfoCache( StrategyAdminItem * item,E15_Value * arr)
{
	if( !item->strategy_info )
		return 0;

	E15_Value * v = arr->InsertAt(-1);
	int pc = item->m_pos_list->Count();
	v->InsertS("station")->SetData(item->station_name.c_str());
	v->InsertS("id")->SetData(item->m_strategy_id);
	v->InsertS("pc")->SetData(pc);
	v->InsertS("detail")->Import(item->strategy_info->c_str(),item->strategy_info->Length());

	return 0;
}


int do_calc_money(PositionItem * data,PostionProfit * pp)
{
	if( !data->price->ref->ins )
		return 0;
	if( data->price->ref->ins->depth->base.nPrice == 0 )
		return 0;

	if( pp->force || data->price->ref->ins->depth->base.nPrice != data->price->price_calc )
	{
		pp->is_change = 1;

		data->cache.total = (data->pre.sell_price - data->price->ref->ins->depth->base.nPrice )*data->pre.volume_sell*data->price->ref->ins->info->product->Multiple;
		data->cache.total += (data->price->ref->ins->depth->base.nPrice - data->pre.buy_price)*data->pre.volume_buy*data->price->ref->ins->info->product->Multiple;

		data->cache.total += (data->today.sell_price - data->price->ref->ins->depth->base.nPrice )*data->today.volume_sell*data->price->ref->ins->info->product->Multiple;
		data->cache.total += (data->price->ref->ins->depth->base.nPrice - data->today.buy_price)*data->today.volume_buy*data->price->ref->ins->info->product->Multiple;

		//昨仓
		data->cache.settlement = (data->price->ref->ins->depth->fix.PreSettlementPrice - data->price->ref->ins->depth->base.nPrice )*data->pre.volume_sell *data->price->ref->ins->info->product->Multiple;
		data->cache.settlement += ( data->price->ref->ins->depth->base.nPrice - data->price->ref->ins->depth->fix.PreSettlementPrice)*data->pre.volume_buy *data->price->ref->ins->info->product->Multiple;

		data->cache.margin = data->price->ref->ins->depth->fix.PreSettlementPrice * data->pre.volume_sell*data->price->ref->ins->info->product->Multiple * data->price->ShortMargin ;
		data->cache.margin += data->price->ref->ins->depth->fix.PreSettlementPrice * data->pre.volume_buy*data->price->ref->ins->info->product->Multiple* data->price->LongMargin;

		//今仓
		data->cache.settlement += (data->today.sell_price - data->price->ref->ins->depth->base.nPrice )*data->today.volume_sell*data->price->ref->ins->info->product->Multiple;
		data->cache.settlement += (data->price->ref->ins->depth->base.nPrice - data->today.buy_price)*data->today.volume_buy*data->price->ref->ins->info->product->Multiple;

		data->cache.margin += data->price->ref->ins->depth->base.nPrice * data->today.volume_sell*data->price->ref->ins->info->product->Multiple * data->price->ShortMargin ;
		data->cache.margin += data->price->ref->ins->depth->base.nPrice * data->today.volume_buy*data->price->ref->ins->info->product->Multiple* data->price->LongMargin;
	}

	pp->total += data->cache.total ;
	pp->settlement += data->cache.settlement;
	pp->margin += data->cache.margin;

	return 0;
}

int do_account_pos_json(PositionItem *data, E15_Value *pos)
{
    int volume_sell = data->pre.volume_sell+data->today.volume_sell;
    int volume_buy = data->pre.volume_buy + data->today.volume_buy;

    long long buy_price = 0;
    if(volume_buy)
	{
    	buy_price = (data->pre.buy_price*data->pre.volume_buy + data->today.buy_price*data->today.volume_buy)/volume_buy;//多单均价
	}
    long long sell_price = 0;
    if(volume_sell)
	{
        sell_price = (data->pre.sell_price*data->pre.volume_sell + data->today.sell_price*data->today.volume_sell)/volume_sell;//空单均价
	}
	E15_Value * v = pos->InsertAt(-1);
	v->InsertS("id")->SetData(data->price->ref->ins_id);
	E15_Value * b = v->InsertS("b");
	b->InsertS("o")->SetData(buy_price);
	b->InsertS("v")->SetData(volume_buy);
	E15_Value * s = v->InsertS("s");
	s->InsertS("o")->SetData(sell_price);
	s->InsertS("v")->SetData(volume_sell);

    return 0;
}
