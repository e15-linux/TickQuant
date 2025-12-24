#include <stdio.h>
#include <unistd.h>
#include <string.h>

#include "data_triger.h"

#include "instrument_mgr.h"
#include "stock_msg.h"
#include "modules.h"
#include "callback_obj.h"

void DiagramDataTriger::OnInitFinish(E15_DiaBundle * bundle)
{
}

void DiagramDataTriger::Begin(E15_DiaBundle * bundle,const DiaDataTrigerDepthInfo * tickdata,int history_flag)
{
	bundle->cbdata->Clear();
	bundle->cbdata->history_flag = history_flag;
}

void do_dia_end_strategy(E15_DiaBundle * bundle,const DiaDataTrigerDepthInfo * tickdata,int history_flag)
{
	if( !g_modules.strategy )
		return ;
	//先执行延迟指标
	DiaItem * item = (DiaItem *)bundle->cbdata->strategy->old->RemoveHead(0);
	while( item )
	{
		g_modules.strategy->doDia(&bundle->ins->user_obj->strategy.bundle,1,tickdata->first,item,history_flag);
		delete item;
		item = (DiaItem *)bundle->cbdata->strategy->old->RemoveHead(0);
	}

	//再执行最新指标
	item = (DiaItem *)bundle->cbdata->strategy->data->RemoveHead(0);
	while( item )
	{
		g_modules.strategy->doDia(&bundle->ins->user_obj->strategy.bundle,1,tickdata->first,item,history_flag);
		delete item;
		item = (DiaItem *)bundle->cbdata->strategy->data->RemoveHead(0);
	}

	g_modules.strategy->doTick(&bundle->ins->user_obj->strategy.bundle,1,tickdata,history_flag);
}


void do_dia_end_draw(E15_DiaBundle * bundle,const DiaDataTrigerDepthInfo * tickdata,int history_flag)
{
	//先执行延迟指标
	DiaItem * item = (DiaItem *)bundle->cbdata->draw->old->RemoveHead(0);
	while( item )
	{
		g_modules.draw->OnDia(bundle->ins->user_obj->dia_ins, item,history_flag);
		delete item;
		item = (DiaItem *)bundle->cbdata->draw->old->RemoveHead(0);
	}

	//再执行最新指标
	item = (DiaItem *)bundle->cbdata->draw->data->RemoveHead(0);
	while( item )
	{
		g_modules.draw->OnDia( bundle->ins->user_obj->dia_ins, item,history_flag );
		delete item;
		item = (DiaItem *)bundle->cbdata->draw->data->RemoveHead(0);
	}

	//最后执行tick
	if( tickdata )
		g_modules.draw->OnTick(bundle->ins->user_obj->dia_ins, tickdata->tickdata);
}


void DiagramDataTriger::End(E15_DiaBundle * bundle,const DiaDataTrigerDepthInfo * tickdata,int history_flag)
{
	do_dia_end_draw(bundle,tickdata,history_flag);
	do_dia_end_strategy(bundle,tickdata,history_flag);

	bundle->cbdata->Clear();
}

void DiagramDataTriger::OnData(E15_DiaBundle * bundle,const DiaDataTrigerDepthInfo * tick,DiaType * dt,const DiaData * data,int mode,int history_flag)
{
	if( !dt->alias )
		return ;
	bundle->cbdata->draw->OnData(dt->alias,data,mode,history_flag);
	if( !dt->alias->alias )
		return;
	bundle->cbdata->strategy->OnData(dt->alias->alias,data,mode,history_flag);
}

void DiagramDataTriger::OnTag(E15_DiaBundle * bundle,const DiaDataTrigerDepthInfo * tick,DiaType * dt,DiaType * tt,const DiaTag * tag,int mode,int history_flag)
{
	
	if( !dt->alias )
		return ;
	if( !tt->alias )
		return ;
	bundle->cbdata->draw->OnTag(dt->alias,tt->alias,tag,mode,history_flag);

	if( !dt->alias->alias )
		return;
	if( !tt->alias->alias )
		return;
	bundle->cbdata->strategy->OnTag(dt->alias->alias,tt->alias->alias,tag,mode,history_flag);
}

DiagramDataTriger::DiagramDataTriger(int idx)
{
	m_index = idx;
}

DiagramDataTriger::~DiagramDataTriger()
{
}



