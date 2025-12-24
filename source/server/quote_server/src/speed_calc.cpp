#include "E15_value.h"
#include "instrument_mgr.h"

#include "quote_server.h"
#include "quote_server_data.h"
#include "quote_server_msg.h"
#include "stock_msg.h"


int do_calc_speed(E15_QIF_Instrument * ins,void * obj)
{
	if( ! ins->quote_obj )
		return 0;
	do
	{
		if( !ins->quote_obj->a )
			break;
		if( !ins->quote_obj->b )
			break;
		if( ins->quote_obj->a->open == 0 )
			break;
		ins->quote_obj->diff = ins->quote_obj->b->close - ins->quote_obj->a->open;
		ins->quote_obj->speed = ins->quote_obj->diff*10000.0 / ins->quote_obj->a->open;
	}while(0);

	E15_Value * vt = ((E15_Value *)obj)->InsertS(ins->nick_id);
	vt->SetSI("v",ins->quote_obj->volume);
	vt->InsertS("s")->SetDouble(ins->quote_obj->speed);
	return 0;
}

int do_speed_cmp(E15_Object * a,E15_Object * b,void * param)
{
	return ((SpeedRef*)b)->ins->quote_obj->speed - ((SpeedRef*)a)->ins->quote_obj->speed;
}

void Quote_Server::doSpeedOnTimer(unsigned long repeat)
{
	if( m_speed_time.uuid == m_depth_time.uuid )
		return  ;
	if( (repeat % 5) != 0 )
		return ;//定时器每秒触发，二计算5秒1次

	E15_Value vt;
	E15_String speed;
	cache->Each(do_calc_speed,&vt);

	vt.Dump(&speed);

	E15_ServiceCmd  cmd;
	cmd.cmd = Stock_Msg_SpeedTop20; //合约代码信息
	cmd.status = E15_InstrumentType_Futures;

	E15_Id rid;
	rid.l = 0;
	rid.h = 3;
	Notify(&rid,&cmd,speed.c_str(),speed.Length(),1 );

	m_speed_time.uuid = m_depth_time.uuid ;
}

void Quote_Server::doSpeedOnDepth(E15_QIF_Instrument * ins)
{
	return;
	do
	{
		if( !ins->quote_obj->b )
			break;
		if( ins->quote_obj->b->dt.day != ins->depth->base.nActionDay )
			break;
		if(ins->quote_obj->b->dt.time != ins->depth->base.nTime / 1000)
			break;

		//同一秒
		ins->quote_obj->b->close = ins->depth->base.nPrice;
		return ;
	}while(0);

	ins->quote_obj->b = new SpeedItem;
	ins->quote_obj->b->open = ins->depth->base.nPrice;
	ins->quote_obj->b->close = ins->depth->base.nPrice;
	ins->quote_obj->b->dt.day = ins->depth->base.nActionDay;
	ins->quote_obj->b->dt.time = ins->depth->base.nTime / 1000;
	ins->quote_obj->volume = ins->depth->base.iVolume;

	ins->quote_obj->m_speed_cache->PutTail(ins->quote_obj->b);

	if( !ins->quote_obj->a )
		ins->quote_obj->a = (SpeedItem*)ins->quote_obj->m_speed_cache->Head(0);

	if( ins->quote_obj->m_speed_cache->Count() > 300 )
	{
		delete ins->quote_obj->a;
		ins->quote_obj->a = (SpeedItem*)ins->quote_obj->m_speed_cache->Head(0);
	}
}

