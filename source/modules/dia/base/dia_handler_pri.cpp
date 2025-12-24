#include <stdio.h>
#include <stdlib.h>

#include "E15_debug.h"

#include "dia_pri.h"
#include "dia_factory.h"

/*DiaHandlerDriver::DiaHandlerDriver()
{
	driver = 0;
	children = new E15_Queue(0,0);
}

DiaHandlerDriver::~DiaHandlerDriver()
{
	delete children;
}*/

void DiaHandlerPrivate::CallStatusHandler(DiaHandler * handler,InstrumentDiaInfo * info,const TradeStatus * status,DiaType * dt)
{
	if( handler->m_pri->dt_self->disable )
		return ;
	DiaData * data = 0;

//	info->dd.data = dia;
	info->dd.dt = dt;

	data = handler->OnStatus(&info->dd,status);
	if( !data )
		return ;

	int mode = 1;
	if( data->base.uuid !=  cur.uuid )
		cur.uuid = data->base.uuid;
	else	//原有数据的修改
		mode = 2 ;

	if( data->base._state != 2 )
		return ; //对于历史数据驱动，忽略中间过程，减少计算量

	if( handler->m_pri->dt_self->parent_index == DiaType_Invalid )
		info->dd.bundle->triger->OnData(info->dd.bundle,info->dd.depth_info,handler->m_pri->dt_self,data,mode,info->dd.history_flag);//数据
	else
		info->dd.bundle->triger->OnTag(info->dd.bundle,info->dd.depth_info,dt,handler->m_pri->dt_self,(DiaTag *)data,mode,info->dd.history_flag);//tag

	if( !handler->m_pri->dt_self->children )
		return ;

	if(  data->base._state != 2) //只有完整数据才开始向后处理,避免不必要的计算
		return ;


	if( handler->m_pri->dt_self->parent_index == DiaType_Invalid ) //data
		CallSubHandler(handler,info,0,data,handler->m_pri->dt_self);
	else //tag
		CallSubHandler(handler,info,0,(DiaTag *)data,handler->m_pri->dt_self);
}

void DiaHandlerPrivate::CallDataHandler(DiaHandler * handler,InstrumentDiaInfo * info,const DiaData * dia,DiaType * dt)
{
	if( handler->m_pri->dt_self->disable )
		return ;
	DiaData * data = 0;

	info->dd.data = dia;
	info->dd.dt = dt;

	data = handler->OnData(&info->dd);
	if( !data )
		return ;

	int mode = 1;
	if( data->base.uuid !=  cur.uuid )
		cur.uuid = data->base.uuid;
	else	//原有数据的修改
		mode = 2 ;

	if( info->dd.history_flag && data->base._state != 2 )
		return ; //对于历史数据驱动，忽略中间过程，减少计算量

	if( handler->m_pri->dt_self->parent_index == DiaType_Invalid )
		info->dd.bundle->triger->OnData(info->dd.bundle,info->dd.depth_info,handler->m_pri->dt_self,data,mode,info->dd.history_flag);//数据
	else
		info->dd.bundle->triger->OnTag(info->dd.bundle,info->dd.depth_info,dt,handler->m_pri->dt_self,(DiaTag *)data,mode,info->dd.history_flag);//tag

	if( !handler->m_pri->dt_self->children )
		return ;

	if(  data->base._state != 2) //只有完整数据才开始向后处理,避免不必要的计算
		return ;


	if( handler->m_pri->dt_self->parent_index == DiaType_Invalid ) //data
		CallSubHandler(handler,info,dia,data,handler->m_pri->dt_self);
	else //tag
		CallSubHandler(handler,info,dia,(DiaTag *)data,handler->m_pri->dt_self);
}

void DiaHandlerPrivate::CallBarHandler(DiaHandler * handler,InstrumentDiaInfo * info,DiaKlineData *dia,DiaType * dt)
{
	if( handler->m_pri->dt_self->disable )
		return ;
	DiaData * data = 0;

	info->dd.data = dia;
	info->dd.dt = dt;

	data = handler->OnHistoryBar(&info->dd,dia,dt);
	if( !data )
		return ;

	int mode = 1;
	if( data->base.uuid != cur.uuid )
		cur.uuid = data->base.uuid;
	else	//原有数据的修改
		mode = 2 ;

	if( handler->m_pri->dt_self->parent_index == DiaType_Invalid )
		info->dd.bundle->triger->OnData(info->dd.bundle, info->dd.depth_info,handler->m_pri->dt_self,data,mode,info->dd.history_flag);//数据
	else
		info->dd.bundle->triger->OnTag(info->dd.bundle,info->dd.depth_info,dt,handler->m_pri->dt_self,(DiaTag *)data,mode,info->dd.history_flag);//tag

	if( !handler->m_pri->dt_self->children )
		return ;

	if(  data->base._state != 2) //只有完整数据才开始向后处理,避免不必要的计算
		return ;

	if( handler->m_pri->dt_self->parent_index == DiaType_Invalid ) //data
		CallSubHandler(handler,info,dia,data,handler->m_pri->dt_self);
	else //tag
		CallSubHandler(handler,info,dia,(DiaTag *)data,handler->m_pri->dt_self);
}



void DiaHandlerPrivate::CallTagHandler(DiaHandler * handler,InstrumentDiaInfo * info,const DiaData * dia,const DiaTag * tag,DiaType * dt,DiaType * tt,int _mode)
{
/*	info->dd.data = dia;
	info->dd.dt = dt;*/

	if( handler->m_pri->dt_self->disable )
		return ;

	info->dd.tag = tag;
//	info->dd.dt = dt;
	info->dd.tt = tt;

	info->dd.mod = _mode;

	DiaData * data = handler->OnTag(&info->dd);
	if( !data )
		return ;

	int mode = 1;
	if( data->base.uuid != cur.uuid )
		cur.uuid = data->base.uuid;
	else	//原有数据的修改
		mode = 2 ;
/*
	if( handler->m_pri->dt_self->parent_index != DiaType_Invalid )
		info->dd.bundle->triger->OnData(info->dd.bundle,info->dd.depth,handler->m_pri->dt_self,data,mode,info->dd.history_flag);//数据
	else
*/
		info->dd.bundle->triger->OnTag(info->dd.bundle,info->dd.depth_info,handler->m_pri->dt_driver,handler->m_pri->dt_self,(DiaTag *)data,mode,info->dd.history_flag);//tag

	if( !handler->m_pri->dt_self->children )
		return ;
	if( data->base._state != 2 )
		return ;

	if( handler->m_pri->dt_self->parent_index == DiaType_Invalid ) //data
		CallSubHandler(handler,info,dia,data,handler->m_pri->dt_self);
	else //tag
		CallSubHandler(handler,info,dia,(DiaTag *)data,handler->m_pri->dt_self);
}

void DiaHandlerPrivate::CallSubHandler(DiaHandler * handler,InstrumentDiaInfo * info,const DiaData * dd,const DiaData * data,DiaType * dt)
{
/*	DiaData * bak_data = info->dd.data;
	DiaType * bak_dt = info->dd.dt;
	DiaTag * bak_tag = info->dd.tag;
	DiaType * bak_tt = info->dd.tt;*/

	handler->m_pri->dt_self->children->Head(0);
	DiaTypeRef * ref = (DiaTypeRef*)handler->m_pri->dt_self->children->Head(0);
	while(ref)
	{
		DiaHandler * h = info->handlers[ref->dia->localIndex];
		if( h )
		{
			h->m_pri->CallDataHandler(h,info,data,handler->m_pri->dt_self);
		}
		ref = (DiaTypeRef *)ref->Next();
	}

/*	info->dd.data = bak_data;
	info->dd.dt = bak_dt;
	info->dd.tag = bak_tag;
	info->dd.dt = bak_tt;*/
}

void DiaHandlerPrivate::CallSubHandler(DiaHandler * handler,InstrumentDiaInfo * info,const DiaData * dd,const DiaTag * tag,DiaType * dt)
{
/*	DiaData * bak_data = info->dd.data;
	DiaType * bak_dt = info->dd.dt;
	DiaTag * bak_tag = info->dd.tag;
	DiaType * bak_tt = info->dd.tt;*/
	if( !handler->m_pri->dt_self->children )
		return ;
	handler->m_pri->dt_self->children->Head(0);
	DiaTypeRef * ref = (DiaTypeRef*)handler->m_pri->dt_self->children->Head(0);
	while(ref)
	{
		DiaHandler * h = info->handlers[ref->dia->localIndex];
		if( h )
		{
			int mod_bak = info->dd.mod;
			h->m_pri->CallTagHandler(h,info,dd,tag,handler->m_pri->dt_driver,handler->m_pri->dt_self,mod_bak);
			info->dd.mod = mod_bak;
		}
		ref = (DiaTypeRef *)ref->Next();
	}

/*	info->dd.data = bak_data;
	info->dd.dt = bak_dt;
	info->dd.tag = bak_tag;
	info->dd.dt = bak_tt;*/
}
