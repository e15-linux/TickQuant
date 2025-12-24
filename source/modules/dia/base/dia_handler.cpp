#include <stdio.h>
#include <stdlib.h>

#include "E15_debug.h"

#include "dia_pri.h"
#include "dia_factory.h"


DiaHandler::DiaHandler()
{
	m_pri = new DiaHandlerPrivate;

	m_pri->dt_driver = 0;
	m_pri->dt_self = 0;
	m_pri->seq.uuid = 0;
	m_pri->cur.uuid = 0;
	m_pri->pLock = 0;
	m_pri->pIni = 0;

}

DiaHandler::~DiaHandler()
{
	delete m_pri;
}

void DiaHandler::Reset()
{
	m_pri->seq.uuid = 0;
	m_pri->cur.uuid = 0;
}

void DiaHandler::InitSeq(unsigned int day,unsigned int seq)
{
	m_pri->seq.day = day;
	m_pri->seq.seq = seq;
}

unsigned int DiaHandler::NextTicks(unsigned int date,unsigned int sec_ms)
{
	if( sec_ms != 0 )
		return sec_ms;
	if( m_pri->seq.day != date )
	{
		m_pri->seq.day = date;
		m_pri->seq.seq = 0;
	}

	return m_pri->seq.seq++;
}



void DiaHandler::Init(E15_ContractInfo *ins,DiaType * driver,DiaType * self,DiaHistoryNeed * history) //初始化，生成对应的合约数据，加载历史数据等操作
{
	m_pri->dt_driver = driver;
	m_pri->dt_self = self;

	m_pri->notify = * self;
	m_pri->notify.children = 0;
	m_pri->notify.user_obj = 0;

}

DiaData * DiaHandler::OnHistoryBar(DiaDriverData * driver,const DiaKlineData * K,DiaType * dt)
{
	return 0;
}

DiaData * DiaHandler::OnData(DiaDriverData * driver)
{
	return 0;
}

DiaData * DiaHandler::OnTag(DiaDriverData * driver)
{
	return 0;
}

DiaData * DiaHandler::OnStatus(DiaDriverData * driver,const TradeStatus * Status)
{
	return 0;
}

void DiaHandler::ReadIni(E15_Ini * ini)
{
}

void DiaHandler::TrigerNotify(DiaDriverData * driver,const DiaData * data,int mode)
{
/*	if( driver->history_flag && mode == 2 )
		mode = 1;*/
	if(data->base.uuid > m_pri->cur.uuid )
		m_pri->cur.uuid = data->base.uuid;
	((DiaDriverDataHelper*)driver)->bundle->triger->OnData(((DiaDriverDataHelper*)driver)->bundle,
			driver->depth_info,&m_pri->notify,data,mode,((DiaDriverDataHelper*)driver)->history_flag);//数据
	if( !m_pri->dt_self->children )
			return ;
	if( data->base._state != 2 )
		return ;
	int mode_bak = 	driver->mod;
	driver->mod = mode;
	m_pri->CallSubHandler(this,((DiaDriverDataHelper*)driver)->bundle->info,driver->data,data,m_pri->dt_self);
	driver->mod = mode_bak;
}

void DiaHandler::TrigerNotify(DiaDriverData * driver,const DiaTag * _tag,int mode)
{
/*
	if( driver->history_flag && mode == 2 )
		mode = 1;
*/
	if(_tag->base.uuid > m_pri->cur.uuid )
		m_pri->cur.uuid = _tag->base.uuid;

	((DiaDriverDataHelper*)driver)->bundle->triger->OnTag(((DiaDriverDataHelper*)driver)->bundle,
			driver->depth_info,m_pri->dt_driver,&m_pri->notify,_tag,mode,((DiaDriverDataHelper*)driver)->history_flag);//tag

	do
	{
		if( _tag->base._state == 2 )
			break;
		if( mode == 0 )
			break;
		return ;
	}while(0);
	if( !m_pri->dt_self->children )
		return ;
	DiaType * tt = ((DiaDriverDataHelper*)driver)->bundle->info->dd.tt;
	int mod_bak = ((DiaDriverDataHelper*)driver)->bundle->info->dd.mod;
	((DiaDriverDataHelper*)driver)->bundle->info->dd.mod = mode;
	((DiaDriverDataHelper*)driver)->bundle->info->dd.tt = m_base_data->dt_self;
	m_pri->CallSubHandler(this,((DiaDriverDataHelper*)driver)->bundle->info,driver->data,_tag,m_pri->dt_self);
	((DiaDriverDataHelper*)driver)->bundle->info->dd.mod = mod_bak;
	((DiaDriverDataHelper*)driver)->bundle->info->dd.tt = tt;
}


