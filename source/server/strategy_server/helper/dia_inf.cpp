#include "dia_inf.h"
#include "callback_obj.h"

#include "E15_strategy.h"

#include "stock_modules.h"

void StrategyDiaTriger::OnInitFinish(E15_DiaBundle * bundle)
{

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

void StrategyDiaTriger::End(E15_DiaBundle * bundle,const DiaDataTrigerDepthInfo * tick,int history_flag) //单次数据处理完全结束
{
	DiaItem * item = (DiaItem *)bundle->cbdata->old->RemoveHead(0);
	while( item )
	{
		modules->strategy->doDia(&bundle->cbdata->si->bundle.strategy, 1,tick->first, item, history_flag);
		item = (DiaItem *)bundle->cbdata->old->RemoveHead(0);
	}

	item = (DiaItem *)bundle->cbdata->data->RemoveHead(0);
	while( item )
	{
		modules->strategy->doDia(&bundle->cbdata->si->bundle.strategy, 1,tick->first, item, history_flag);
		item = (DiaItem *)bundle->cbdata->data->RemoveHead(0);
	}

	// if( tick->min_block)
		modules->strategy->doTick(&bundle->cbdata->si->bundle.strategy,1, tick,history_flag);
	bundle->cbdata->Clear();
}

StrategyDiaTriger::StrategyDiaTriger(E15_StockModuleBundle * _strategy)
{
	modules = _strategy;
}

StrategyDiaTriger::~StrategyDiaTriger()
{

}
