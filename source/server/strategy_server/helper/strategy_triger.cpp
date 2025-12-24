#include <string.h>
#include "E15_debug.h"

#include "stock_msg.h"

#include "strategy_triger.h"

E15_StrategyOrderHelper::E15_StrategyOrderHelper(E15_Service * _server)
{
	close_index = 0;
	server = _server;
}

E15_StrategyOrderHelper::~E15_StrategyOrderHelper()
{
}

extern E15_Id g_proxy;

E15_Id E15_StrategyOrderHelper::OpenTask(E15_StrategyBundle * bundle,const TradeUUID2	*uuid,const E15_StrategySignal * info,DiaType * dt ,E15_StrategyTradeItem * pos)
{
	E15_Id ret = info->signal_id;
	E15_ServiceCmd trade_cmd;
	trade_cmd.cmd = Trade_Msg_StrategeOpen2;
	trade_cmd.sender.id = pos->id.id;
	if( dt )
		trade_cmd.receiver.h = dt->alias->type_index;
	else
		trade_cmd.receiver.h = 0;
	trade_cmd.receiver.l = 0;

	trade_cmd.status = pos->req2->Direct;

	server->SelfCall( 0, &trade_cmd,pos->req_str->c_str(),pos->req_str->Length() );

	return ret;
}


TradeTaskRequest2 * BuildCloseReq(E15_String *req_buffer,const char * id,const TradeUUID2*req_id,long long 	strategy_price,int reason,long long order_price,unsigned int magnification = 10000)
{
	//req_id 主要用来对比是否有问题
	TradeTaskRequest2 * req = (TradeTaskRequest2 *)SerializeWithInstrumentID(req_buffer,id,sizeof(TradeTaskRequest2) );

	req->version = 2;
	req->uuid = *req_id;
	req->order_price = order_price;
	req->strategy_price = strategy_price;
	req->stop_price = strategy_price;
	req->magnification = magnification;
	req->volume = 0;

	req->userid.h = -1;
	req->userid.l = 0;

	return req;
}

int  E15_StrategyOrderHelper::CloseTask(E15_StrategyBundle * bundle,E15_Id * handler_id,const TradeUUID2	*uuid,const E15_StrategySignal * info,DiaType * dt ,E15_StrategyTradeItem * pos )
{
	//req_id 主要用来对比是否有问题
	E15_ServiceCmd trade_cmd;
	E15_String *req_buffer = new E15_String;

	trade_cmd.cmd = Trade_Msg_StrategeClose2;
	trade_cmd.sender.id = pos->id.id;
	if( dt )
		trade_cmd.receiver.h = dt->alias->type_index; //广播给所有用户
	else
		trade_cmd.receiver.h = 0;
	trade_cmd.receiver.l = 0;

	TradeTaskRequest2 *req = BuildCloseReq(req_buffer,bundle->ins->nick_id,&pos->req2->uuid,bundle->ins->depth->base.nPrice,-1,0, bundle->ins->info->product->magnification);

	req->day = bundle->ins->depth->base.nTradeDay;
	req->time = bundle->ins->depth->base.nTime;
	req->dia_seq.uuid = info->dia_seq.uuid;
	req->volume = info->volume;

	req->price_tick = bundle->ins->info->product->price_tick;
	req->Multiple = bundle->ins->info->product->Multiple;
	req->trade_mode = info->trade_mode;

	req->order_price = info->order_price;
	req->strategy_price = info->strategy_price;
	req->stop_price = 0;
	req->tick_seq.uuid = info->tick_seq.uuid;
	server->SelfCall( 0, &trade_cmd, req_buffer,1);

	// if( 0 == g_proxy.id )
	// 	return 1;

	// E15_String sig;
	// TradeDisplayInfo * trade_info = (TradeDisplayInfo*)SerializeWithInstrumentID(&sig,bundle->ins->nick_id,sizeof(TradeDisplayInfo));
	// //转发信号

	// trade_info->direct = info->Direct;
	// trade_info->volume = info->volume;
	// trade_info->price = info->strategy_price;
	// trade_info->open_close = 0;
	// trade_info->datetime.uuid = info->tick_seq.uuid;
	// trade_info->dia_type = dt->alias->type_index;
	// trade_info->dia_seq.uuid = info->dia_seq.uuid;
	// trade_info->taskId = *uuid;

	// trade_cmd.cmd = Trade_Msg_StrategeDisplayInfo;
	// server->Notify(&g_proxy,&trade_cmd,sig.c_str(),sig.Length(),1);

	return 1;
}

void  E15_StrategyOrderHelper::CancelOpen(E15_StrategyBundle * bundle,E15_Id * handler_id,const TradeUUID2*req_id,E15_StrategyTradeItem * pos)
{
	//req_id 主要用来对比是否有问题
	E15_ServiceCmd trade_cmd;
	E15_String req_buffer;
	trade_cmd.cmd = Trade_Msg_StrategeCancelOpen;

	trade_cmd.status = 0;
	trade_cmd.receiver.h = -1;
	trade_cmd.receiver.l = 0;

	E15_Id bak;
	bak.id = pos->req2->tick_seq.uuid;

	if( bundle->ins->depth )
	{
		pos->req2->day = bundle->ins->depth->base.nTradeDay;
		pos->req2->time = bundle->ins->depth->base.nTime;
	}

	server->SelfCall( 0, &trade_cmd, pos->req_str->c_str(),pos->req_str->Length());

	pos->req2->tick_seq.uuid = bak.id;
}

unsigned int E15_StrategyOrderHelper::Close(E15_StrategyBundle * bundle,E15_Id * open_id,const TradeUUID2 * uuid,long long order_price,int volume,int mode,E15_StrategyTradeItem * pos )
{
	unsigned int ret = close_index++;
	if( close_index == 0 )
		close_index++;

	E15_ServiceCmd trade_cmd;
	trade_cmd.cmd = Trade_Msg_StrategeClose2;
	trade_cmd.status = 0;
	trade_cmd.receiver.h = -1;
	trade_cmd.receiver.l = 0;

	E15_String * data = new E15_String ;

	TradeTaskRequest2 * req = (TradeTaskRequest2 *)SerializeWithInstrumentID(data,bundle->ins->nick_id,sizeof(TradeTaskRequest2) );

	req->version = 2;
	req->uuid = *uuid;
	req->order_price = order_price;
	req->magnification = bundle->ins->info->product->magnification;
	req->close_index = ret;
	req->trade_mode = mode;
	req->volume = volume;

	req->day = bundle->ins->depth->base.nTradeDay;
	req->time = bundle->ins->depth->base.nTime;
	req->price_tick = bundle->ins->info->product->price_tick;
	req->Multiple = bundle->ins->info->product->Multiple;
	req->userid.id = open_id->id;

	server->SelfCall( 0, &trade_cmd, data,1);
	return ret;
}

//撤销所有平仓挂单
void E15_StrategyOrderHelper::CancelClose(E15_StrategyBundle * ins,E15_Id * open_id,const TradeUUID2 * uuid,E15_StrategyTradeItem * pos )
{

}

//更改挂单价格(撤单，重挂)
void E15_StrategyOrderHelper::ChangeOpenPrice(E15_StrategyBundle * ins,E15_Id * open_id,const TradeUUID2 * uuid,long long order_price,E15_StrategyTradeItem * pos )
{

}
//所有未平仓的部分都需要重新挂单(先撤，再挂)
void E15_StrategyOrderHelper::ChangeClosePrice(E15_StrategyBundle * ins,E15_Id * open_id,const TradeUUID2 * uuid,long long order_price,E15_StrategyTradeItem * pos )
{

}

const char * E15_StrategyOrderHelper::GetIdentify()
{
	return "server";
}

void E15_StrategyOrderHelper::Open(E15_StrategyBundle * bundle,long long order_price,int direct,int volume)	//对价开仓，不关心任务，无关联平仓，
{
	E15_ServiceCmd trade_cmd;
	trade_cmd.cmd = Trade_Msg_UserOpen;
	trade_cmd.receiver.h = -1;
	trade_cmd.receiver.l = 0;
	trade_cmd.status = direct;

	E15_String *req_buffer = new E15_String;
	TradeTaskRequest2 * req = (TradeTaskRequest2 *)SerializeWithInstrumentID(req_buffer,bundle->ins->nick_id,sizeof(TradeTaskRequest2) );

	req->version = 2;
	req->order_price = order_price;
	req->magnification = bundle->ins->info->product->magnification;
	req->Direct = direct;
	req->volume = volume;
	req->trade_mode = 2;

	server->SelfCall( 0, &trade_cmd,req_buffer,1);
}

void E15_StrategyOrderHelper::Close(E15_StrategyBundle * bundle,long long order_price,int direct,int volume)	//对价平仓，不关心任务
{
	E15_ServiceCmd trade_cmd;
	trade_cmd.cmd = Trade_Msg_UserClose;
	trade_cmd.receiver.h = -1;
	trade_cmd.receiver.l = 0;
	trade_cmd.status = direct;

	E15_String *req_buffer = new E15_String;
	TradeTaskRequest2 * req = (TradeTaskRequest2 *)SerializeWithInstrumentID(req_buffer,bundle->ins->nick_id,sizeof(TradeTaskRequest2) );

	req->version = 2;
	req->order_price = order_price;
	req->magnification = bundle->ins->info->product->magnification;
	req->Direct = direct;
	req->volume = volume;
	req->trade_mode = 2;

	server->SelfCall( 0, &trade_cmd,req_buffer,1);

}

void E15_StrategyOrderHelper::Notify(E15_StrategyBundle * bundle,const char  * json,long json_len)	//插件向admin发送一些配置信息
{
	E15_Id id;
	id.h = 3;
	id.l = 0; //广播
	E15_ServiceCmd cmd;
	cmd.cmd = Stock_Msg_PluginNotifyJson;
	server->Notify(&id,  &cmd, json, json_len,1);
}

int back_test_mode = 0;

int E15_StrategyOrderHelper::IsBackTest()
{
	return back_test_mode;
}

void E15_StrategyOrderHelper::MarkInfo(E15_StrategyBundle * bundle,DiaMarkInfo * info,const char  * json,long json_len)	//显示标记，可以是文字或者线、园、组合图形等
{
	E15_Id id;
	id.h = 3;
	id.l = 0; //广播
	E15_ServiceCmd cmd;
	cmd.cmd = Stock_Msg_MarkData;
	cmd.status = 0;

	E15_String *req_buffer = new E15_String;
	DiaMarkInfo * req = (DiaMarkInfo *)SerializeWithInstrumentID(req_buffer,bundle->ins->nick_id,sizeof(DiaMarkInfo) );
	*req = *info;
	req_buffer->Memcat(json,json_len);

	server->Notify(&id,  &cmd, req_buffer,1);
	delete req_buffer;
}

void E15_StrategyOrderHelper::MarkInfo(E15_StrategyBundle * bundle,DiaMarkInfo * info,E15_String * json)
{
	E15_Id id;
	id.h = 3;
	id.l = 0; //广播
	E15_ServiceCmd cmd;
	cmd.cmd = Stock_Msg_MarkData;
	cmd.status = 0;

	E15_String *req_buffer = new E15_String;
	DiaMarkInfo * req = (DiaMarkInfo *)SerializeWithInstrumentID(req_buffer,bundle->ins->nick_id,sizeof(DiaMarkInfo) );
	*req = *info;
	req_buffer->Memcat(json->c_str(),json->Length());

	server->Notify(&id,  &cmd, req_buffer,1);
	delete req_buffer;
}

void E15_StrategyOrderHelper::MarkInfo(E15_StrategyBundle * bundle,DiaMarkInfo * info,E15_Value * json) //mode:0删除，1新增，2：修改,record，是否需要记录
{
	E15_Id id;
	id.h = 3;
	id.l = 0; //广播
	E15_ServiceCmd cmd;
	cmd.cmd = Stock_Msg_MarkData;
	cmd.status = 0;

	E15_String *req_buffer = new E15_String;
	DiaMarkInfo * req = (DiaMarkInfo *)SerializeWithInstrumentID(req_buffer,bundle->ins->nick_id,sizeof(DiaMarkInfo) );
	*req = *info;
	json->Dump(req_buffer);

	server->Notify(&id,  &cmd, req_buffer,1);
	delete req_buffer;
}

