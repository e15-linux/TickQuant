#include "E15_debug.h"

#include "dia_inf.h"
#include "callback_obj.h"

#include "E15_strategy.h"
#include "E15_trade.h"

#include "stock_modules.h"

void StrategyDiaTriger::OnInitFinish(E15_DiaBundle * b)
{
	//modules = b;
}

void StrategyDiaTriger::Begin(E15_DiaBundle * bundle,const DiaDataTrigerDepthInfo * tickdata,int history_flag ) //新的数据到来，启动单次工作
{
	bundle->cbdata->Clear();
	bundle->cbdata->history_flag = history_flag;
}

void StrategyDiaTriger::OnData(E15_DiaBundle * bundle,const DiaDataTrigerDepthInfo * tick,DiaType * dt,const DiaData * data,int mode,int history_flag)
{
	if( !dt->alias )
		return ;
	DiaItem * di = bundle->cbdata->GetItem(dt->alias,data->base.uuid);
	di->mode = mode;

	if( di->mode == 0 )
		return ;
	di->content->Reset();

	data->Dump(di->content);
	di->data = (DiaDataBase *)di->content->c_str();
	di->ext = di->content->c_str() + sizeof(DiaDataBase);
	di->ext_len = di->content->Length() - sizeof(DiaDataBase);

}

void StrategyDiaTriger::OnTag(E15_DiaBundle * bundle,const DiaDataTrigerDepthInfo * tick,DiaType * dt,DiaType * tt,const DiaTag * tag,int mode,int history_flag)
{
	if( !dt->alias )
		return ;
	if( !tt->alias )
		return ;
	DiaItem * di = bundle->cbdata->PeekItem(dt->alias,tag->base.uuid);
	DiaItem * ti = 0;
	if( !di )
	{
		//操作的是历史的数据
		ti = CreateDiaItem() ;
		bundle->cbdata->old->PutTail(ti);
	}
	else
		ti = di->GetTag(tt->alias,tag->base.uuid);

	ti->type = tt->alias;

	ti->id.uuid = tag->base.uuid;
	ti->mode = mode ;

	if( mode == 0 )
		return ;
	ti->content->Reset();
	tag->Dump(ti->content);


	ti->tag = (DiaTagBase *)ti->content->c_str();
	ti->ext = ti->content->c_str() + sizeof(DiaTagBase);
	ti->ext_len = ti->content->Length() - sizeof(DiaTagBase);

	return ;

}


struct user_dia_params
{
	E15_StrategyModule * strategy;
	E15_QIF_Instrument * ins;
	MarketDepthData2 * tick;
	DiaItem * item;
	int history_flag;
	E15_StrategyBundle	* bundle[1024];
	int bundle_cnt;
};

//E15_StrategyBundle * bundle,MarketDepthData * depth,DiaItem * tag
int do_user_dia(E15_TradeUserCallback * cb,user_dia_params * p)
{
	p->bundle[p->bundle_cnt] = p->ins->user_obj->strategy[cb->user->data->info->index]->bundle;
	p->bundle_cnt++;
//	p->strategy->doDia(p->ins->user_obj->strategy[cb->user->info->index]->bundle,p->tick,p->item,p->history_flag);
	return 0;
}


void StrategyDiaTriger::End(E15_DiaBundle * bundle,const DiaDataTrigerDepthInfo * tick,int history_flag) //单次数据处理完全结束
{
	if( modules->strategy )
	{//首先驱动策略运行
		modules->strategy->doTick(bundle->ins->user_obj->bundle,bundle->ins->user_obj->bundle_cnt,tick,history_flag);

		DiaItem * item = (DiaItem *)bundle->cbdata->old->RemoveHead(0);
		while( item )
		{
			modules->strategy->doDia(bundle->ins->user_obj->bundle,bundle->ins->user_obj->bundle_cnt,tick->first,item,history_flag);
			item = (DiaItem *)bundle->cbdata->old->RemoveHead(0);
		}

		item = (DiaItem *)bundle->cbdata->data->RemoveHead(0);
		while( item )
		{
			modules->strategy->doDia(bundle->ins->user_obj->bundle,bundle->ins->user_obj->bundle_cnt,tick->first,item,history_flag);
			item = (DiaItem *)bundle->cbdata->data->RemoveHead(0);
		}
	}

	bundle->cbdata->Clear();
}

StrategyDiaTriger::StrategyDiaTriger(E15_StockModuleBundle * m)
{
	modules = m;
}

StrategyDiaTriger::~StrategyDiaTriger()
{

}
