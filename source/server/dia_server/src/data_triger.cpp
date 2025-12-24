#include <stdio.h>
#include <unistd.h>
#include <string.h>

#include "data_triger.h"
#include "data_server.h"

#include "instrument_mgr.h"
#include "stock_msg.h"
#include "ins.h"

#include "ins_handler.h"

void DiagramDataTriger::OnInitFinish(E15_DiaBundle * bundle)
{
	if( bundle->ins->info->base->is_virtual )
		return ; //虚拟的
	E15_ServiceCmd cmd;
	cmd.cmd = DataServer_Msg_InsFinish2;
	cmd.status = bundle->ins->info->product->market;

	g_server->SelfCall( (E15_Id *)0,&cmd,bundle->ins->nick_id,strlen(bundle->ins->nick_id) ); //拆分后交给主线程进行分配，并过滤重复数据
}

void DiagramDataTriger::Begin(E15_DiaBundle * bundle,const DiaDataTrigerDepthInfo * depth,int history_flag)
{
	DiaInstrumentObjs * iObj = (DiaInstrumentObjs *) bundle->ins->data;
	if( !iObj->m_dia )
	{
		iObj->m_dia = iObj->m_vt.InsertS("dia");
		iObj->m_depth = iObj->m_vt.SetSS("depth","");
		iObj->depth_s = iObj->m_depth->GetString();
	}
	do
	{
		if( iObj->m_subscribe_hash->Count() > 0 )
			break;
		if( g_server->m_subscribe_all->Count() > 0 )
			break;
		return ;
	}while(0);

	iObj->m_dia_cnt = 0;
	iObj->m_dia->Reset();

	E15_String * s = iObj->depth_s;
	if( depth->min_block )
	{
		*s = *depth->min_block->buffer;
	}
	else
	{
		s->Memcpy( (const char *)depth->tickdata->base,sizeof(MarketDepthBase2));
		s->Memcat( (const char *)depth->tickdata->fix,sizeof(MarketDepthFix));
		if( depth->tickdata->bid_ask_cnt > 0 )
		{
			s->Memcat( (const char *)depth->tickdata->bid_ask, depth->tickdata->bid_ask_cnt * sizeof(MarketBidAsk));
		}
	}
}


void DiagramDataTriger::End(E15_DiaBundle * bundle,const DiaDataTrigerDepthInfo * tickdata,int history_flag)
{
	g_server->DoNotify(m_index, (DiaInstrumentObjs *) bundle->ins->data,history_flag);
}

void DiagramDataTriger::OnData(E15_DiaBundle * bundle,const DiaDataTrigerDepthInfo * tick,DiaType * dt,const DiaData * data,int mode,int history_flag)
{
	if( !dt->alias )
		return ;
	DiaInstrumentObjs * iObj = (DiaInstrumentObjs *) bundle->ins->data;
	WriteData(bundle->ins, dt->alias, data,mode,history_flag);

	do
	{
		if( iObj->m_subscribe_hash->Count() > 0 )
			break;
		if( g_server->m_subscribe_all->Count() > 0 )
			break;
		return ;
	}while(0);

	E15_Value * vt = 0;
	vt = iObj->m_dia->InsertAt(-1);  //未完成

    vt->SetSI("di",dt->type_index);
    vt->SetSI("pi",DiaType_Invalid);
    vt->SetSI("mode",mode);
    E15_Value * v = vt->SetSS("data","");
    data->Dump(v->GetString());
}

void DiagramDataTriger::OnTag(E15_DiaBundle * bundle,const DiaDataTrigerDepthInfo * tick,DiaType * dt,DiaType * tt,const DiaTag * tag,int mode,int history_flag)
{
	if( !dt->alias )
		return ;
	if( !tt->alias )
		return ;
	DiaInstrumentObjs * iObj = (DiaInstrumentObjs *) bundle->ins->data;
	do
	{
		if( iObj->m_subscribe_hash->Count() > 0 )
			break;
		if( g_server->m_subscribe_all->Count() > 0 )
			break;
		return ;
	}while(0);

    E15_Value * vt = iObj->m_dia->InsertI(iObj->m_dia_cnt++);
    vt->SetSI("di",tt->type_index);
    vt->SetSI("pi",tt->parent_index);
    vt->SetSI("mode",mode);
    E15_Value * v = vt->SetSS("data","");
    tag->Dump(v->GetString());
}

DiagramDataTriger::DiagramDataTriger(int idx)
{
	m_index = idx;
}

DiagramDataTriger::~DiagramDataTriger()
{
}


void DiagramDataTriger::WriteData(E15_QIF_Instrument *ins,DiaType * dt,const DiaData * data,int mode,int history_flag)
{
	if( !g_server->m_store_dia )
		return;
	if( dt->param != 1 )
		return ;

	if( data->base._state != 2 )
		return ;

	Data_StoreParams * s = new Data_StoreParams;
	s->ins = ins;
	s->data = dt;
	s->mode = mode;
	data->Dump(s->buffer);

	g_server->m_store_dia->Push(0,0,2,mode,s,1);

}


