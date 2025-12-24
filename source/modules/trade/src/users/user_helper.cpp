#include <string.h>

#include "E15_log.h"
#include "E15_debug.h"
#include "E15_console.h"

#include "user_helper.h"
#include "stock_msg.h"

#include "engine_item.h"

#include "module_msg.h"
#include "user_api_msg.h"
#include "trade_instrument.h"

void OpenTask_imp(E15_Dispatch * dp,E15_Id * sender,E15_Id * receiver,E15_QIF_Instrument * ins,const TradeUUID2 * uuid,long long order_price,int Direct,int volume,int mode,const E15_Id * user_id);
void RemoveTask_imp(E15_Dispatch * dp,E15_Id * sender,E15_Id * receiver,E15_QIF_Instrument * ins,const TradeUUID2 * uuid,const E15_Id * user_id);
void ChangeOpenPrice_imp(E15_Dispatch * dp,E15_Id * sender,E15_Id * receiver,E15_QIF_Instrument * ins,const TradeUUID2 * uuid,long long order_price,const E15_Id * user_id);
void ChangeClosePrice_imp(E15_Dispatch * dp,E15_Id * sender,E15_Id * receiver,E15_QIF_Instrument * ins,const TradeUUID2 * uuid,long long order_price,const E15_Id * user_id);
void CancelOpen_imp(E15_Dispatch * dp,E15_Id * sender,E15_Id * receiver,E15_QIF_Instrument * ins,const TradeUUID2 * uuid,const E15_Id * user_id);
void CancelClose_imp(E15_Dispatch * dp,E15_Id * sender,E15_Id * receiver,E15_QIF_Instrument * ins,const TradeUUID2 * uuid,const E15_Id * user_id);


E15_Object * create_query_info(void * p)
{
	MarginCommisionQueryTask * c = new MarginCommisionQueryTask;
	return c;
}

E15_TradeUserHelper::E15_TradeUserHelper(ModuleShare * m,const char * name)
{
	memset(&base,0,sizeof(base) );
	data = &m_data;
	data->cb = 0;
	data->limit = 0;
	data->log = new E15_Log(1);
	data->log->MainDir("%s/users/%s/",E15_ConsoleApp::GetDefaultLogDir(),name);
	data->log->Init(name,100);

	close_index = 1;

	quote_engine = 0;
	ins_engine = 0;

	broke.m_username.Strcpy(name);

	module = m;
	base.uuid = &id;
	data->info = &base;
	data->history = 0;
	base.username = broke.m_username.c_str();
	trade = 0;
	base.index = -1;

	base.broker_id = broke.m_broker.c_str();
	base.account = broke.m_Account.c_str();
	base.broker_name = broke.m_broker_name.c_str();
	base.apiname = broke.m_apiname.c_str();
	PosProfit.total = 0;
	PosProfit.settlement = 0;
	Margin = 0;
	profit = 0;
	base.trade_addr = trade_addr.c_str();
	base.quote_addr = quote_addr.c_str();

	arbitrage_seq = 0;
	followed = 0;
	quote_login_ok = 0;

	is_start = 0;

	query_mgr.type = 0;
	query_mgr.list = new E15_Queue(0,0);
	query_mgr.task = new E15_Pool((E15_Object* (*)(void*))create_query_info);

	trade_info_list = new E15_Queue(0,0);
	product_info = new E15_Tree;
}

E15_TradeUserHelper::~E15_TradeUserHelper()
{
	delete broke.trade_callback;
	delete broke.instrument_callback;
	delete broke.quote_callback;

	delete data->log;
	data->log = 0;
	delete query_mgr.list;
	delete query_mgr.task;

	//把tradeInfo 从队列中移除，真正的删除在合约管理中删除合约时处理
	InstrumentTradeInfo * ti = (InstrumentTradeInfo *)trade_info_list->RemoveHead(0);
	while( ti )
	{
		ti = (InstrumentTradeInfo *)trade_info_list->RemoveHead(0);
	}
	delete trade_info_list;	

	delete product_info;
}

void E15_TradeUserHelper::ReqSyncTimer(int ExchangeId,long ms )
{
	if( ExchangeId > 5 )
		return ;
	if( ExchangeId < 0 )
		return ;
	module->dp->SetTimer(0, &module->api, &id, E15_UserApi_Msg_SyncTimer, ExchangeId, ms, 1, 0, 0, 0);
}

void E15_TradeUserHelper::ReqHighSpeedDriver(int ExchangeId,int working )
{
	if( ExchangeId > 5 )
		return ;
	if( ExchangeId < 0 )
		return ;
	if( working )
		module->dp->Push(&module->api, &id, E15_UserApi_Msg_HighSpeedOn, ExchangeId, 0, 0);
	else
		module->dp->Push(&module->api, &id, E15_UserApi_Msg_HighSpeedOff, ExchangeId, 0, 0);
}

void E15_TradeUserHelper::ClearTask() //所有任务
{
	module->dp->Push(&module->api, &id, E15_UserApi_Msg_ClearTask, 0, 0, 0);
}

void E15_TradeUserHelper::ClearPos() 	//所有持仓
{
	module->dp->Push(&module->api, &id, E15_UserApi_Msg_ClearPos, 0, 0, 0);
}

void E15_TradeUserHelper::Bank2Future(long money)
{

}

void E15_TradeUserHelper::Future2Bank(long money)
{

}

void E15_TradeUserHelper::ConfirmSettlement(int yes_no)
{
	module->dp->Push(&module->api,&id,E15_UserApi_Msg_ConfirSettlement,yes_no, 0,0);
}

void E15_TradeUserHelper::Open(const char  * ins,long long order_price,int direct,int volume,int mode)
{
	if( volume <= 0 )
		return ;
	if( direct == 0 )
	{
		E15_Debug::Printf(0, "开仓方向不能为0\n");
		return ;
	}
	UserApiEvent *ue = new UserApiEvent;
	ue->s = new E15_String ;
	ue->s->Strcpy(ins);
	ue->direct = direct;
	ue->order_price = order_price;
	ue->volume = volume;
	ue->mode = mode;
	module->dp->Push(&module->api,&id,E15_UserApi_Msg_Open,direct, ue);
}
void E15_TradeUserHelper::Close(const char * ins,long long order_price,int direct,int volume,int mode)
{
	if( volume <= 0 )
		return ;
	UserApiEvent *ue = new UserApiEvent;
	ue->s = new E15_String ;
	ue->s->Strcpy(ins);
	ue->direct = direct;
	ue->order_price = order_price;
	ue->volume = volume;
	ue->mode = mode;
	module->dp->Push(&module->api,&id,E15_UserApi_Msg_Close,direct, ue);
}

void E15_TradeUserHelper::E15_TradeUserHelper::OpenTask(E15_QIF_Instrument * ins,const TradeUUID2 * uuid,long long order_price,int direct,int volume,int mode,const E15_Id * _id )
{
	OpenTask_imp(module->dp,&module->task,&id,ins,uuid,order_price,direct,volume,mode,_id);
}

void E15_TradeUserHelper::CloseTask(E15_QIF_Instrument * ins,const TradeUUID2 * uuid,const E15_Id * _id,long long order_price ,int vol ,char trade_mode ) //整个任务平仓
{
	E15_String * data = new E15_String ;
	TradeTaskRequest2 * req = (TradeTaskRequest2 *)SerializeWithInstrumentID(data,ins->nick_id,sizeof(TradeTaskRequest2));

	req->version = 2;
	req->uuid = *uuid;
	req->order_price = order_price;
	req->strategy_price = 0;
	req->stop_price = 0;
	req->magnification = ins->info->product->magnification;
	req->close_index = 0;
	req->day = ins->depth->base.nTradeDay;
	req->time = ins->depth->base.nTime;
	req->price_tick = ins->info->product->price_tick;
	req->Multiple = ins->info->product->Multiple;
	if( _id )
	{
		req->userid.id = _id->id;
		req->req_task_id.id = _id->id;
	}
	req->volume = vol;
	req->trade_mode = trade_mode;
	req->reason = 0;
	req->Direct = 0;
	req->multi = 0;
	req->dia_seq.uuid = 0;
	req->tick_seq.uuid = 0;


	module->dp->Push(&module->task,&id,Trade_Msg_StrategeClose2,req->Direct,data );
}

void E15_TradeUserHelper::RemoveTask(E15_QIF_Instrument * ins,const TradeUUID2 * uuid,const E15_Id * _id)
{
	RemoveTask_imp(module->dp,&module->task,&id,ins,uuid,_id);
}

//更改挂单价格(撤单，重挂)
void E15_TradeUserHelper::ChangeOpenPrice(E15_QIF_Instrument * ins,const TradeUUID2 * uuid,long long order_price,const E15_Id * _id)
{
	ChangeOpenPrice_imp(module->dp,&module->task,&id,ins,uuid,order_price,_id);
}
//所有未平仓的部分都需要重新挂单(先撤，再挂)
void E15_TradeUserHelper::ChangeClosePrice(E15_QIF_Instrument * ins,const TradeUUID2 * uuid,long long order_price,const E15_Id * _id)
{
	ChangeClosePrice_imp(module->dp,&module->task,&id,ins,uuid,order_price,_id);
}

//撤销开仓单
void E15_TradeUserHelper::CancelOpen(E15_QIF_Instrument * ins,const TradeUUID2 * uuid,const E15_Id * _id)
{
	CancelOpen_imp(module->dp,&module->task,&id,ins,uuid,_id);
}
//撤销所有平仓挂单
void E15_TradeUserHelper::CancelClose(E15_QIF_Instrument * ins,const TradeUUID2 * uuid,const E15_Id * _id)
{
	CancelClose_imp(module->dp,&module->task,&id,ins,uuid,_id);
}

//开仓任务中，已成交部分的仓位进行平仓(返回一个平仓编号)
unsigned int E15_TradeUserHelper::Close(E15_QIF_Instrument * ins,const TradeUUID2 * uuid,long long order_price,int volume,int mode,const E15_Id * _id)
{
	unsigned int ret = close_index++;
	if( close_index == 0 )
		close_index++;
	E15_String * data = new E15_String ;

	TradeTaskRequest2 * req = (TradeTaskRequest2 *)SerializeWithInstrumentID(data,ins->nick_id,sizeof(TradeTaskRequest2));

	req->version = 2;
	req->uuid = *uuid;
	req->order_price = order_price;
	req->magnification = ins->info->product->magnification;
	req->close_index = ret;
	req->trade_mode = mode;
	req->volume = volume;

	req->day = ins->depth->base.nTradeDay;
	req->time = ins->depth->base.nTime;
	req->price_tick = ins->info->product->price_tick;
	req->Multiple = ins->info->product->Multiple;
	req->userid.id = id.id;

	module->dp->Push(&module->task,&id,Trade_Msg_StrategeClose2,ret,data );

	return ret;
}


void E15_TradeUserHelper::QryPositionInfo()
{
	//持仓信息，
	module->dp->Push(&module->api,&id,E15_UserApi_Msg_PositionInfo,0,0 );
}

void E15_TradeUserHelper::SetInitMoney(double m)
{
	base.capital = m;
}

void print_rate(E15_String * s,long dyn, long fix,int magnification)
{
	s->Sprintf("%u",dyn/10000);
	if( (dyn % 10000 ) > 0 )
		s->Append(".%04u",(dyn % 10000 ));
	s->Append("%%%%+");

	if( fix )
		s->AppendPrice(fix, magnification, 2);
	else
		s->Append("0");
}

void do_PrintRate(E15_TradeUserHelper * user,InstrumentUserDataBundle * item )
{
	E15_String margin;
	margin.Sprintf("%u",item->info.rate->margin->LongMarginRatio/10000);
	if( (item->info.rate->margin->LongMarginRatio % 10000 ) > 0 )
		margin.Append(".%04u",(item->info.rate->margin->LongMarginRatio % 10000 ));

	print_rate(&user->module->price_str[0],item->info.rate->charge->open_dyn,item->info.rate->charge->open_fix,item->ins->info->product->magnification);
	print_rate(&user->module->price_str[1],item->info.rate->charge->close_today_dyn,item->info.rate->charge->close_today_fix,item->ins->info->product->magnification);
	print_rate(&user->module->price_str[2],item->info.rate->charge->close_dyn,item->info.rate->charge->close_fix,item->ins->info->product->magnification);

	const char * status = "可交易时间";
	if( item->ins->info->product->is_trading != TradingTime_Continous )
		status = "不可交易时间";
	E15_Debug::PrintfNT(0, "%s::%s(%s) 保证金率=%s%%,手续费:开=%s,平(今=%s,昨=%s),当前撤单次数 %d,平盈=%lld,手续费=%lld,%s\n",
			user->base.username,item->ins->nick_id,item->ins->product->base.name,
			margin.c_str(),user->module->price_str[0].c_str(),user->module->price_str[1].c_str(),user->module->price_str[2].c_str(),
			item->info.cancel_index ,
			item->trade_obj->position.profit.buy + item->trade_obj->position.profit.sell,
			item->trade_obj->position.profit.charge,status);
}

void E15_TradeUserHelper::PrintRate(const char * id )
{
	InstrumentUserDataBundle * bundle = FindBundle(id);
	if( !bundle )
		return ;
	do_PrintRate(this,bundle);
}


void E15_TradeUserHelper::CancelOrder(const char * ins,E15_String * sys_order_id) //撤单
{
	InstrumentUserDataBundle * bundle = FindBundle(ins);
	if( !bundle )
		return ;

	UserApiEvent * e = new UserApiEvent;
	e->ins = bundle->ins;
	e->s = new E15_String;
	e->s->Strcpy(ins);
	e->s->Addch('@', 1);
	e->s->Memcat(sys_order_id->c_str(),sys_order_id->Length() );

	module->dp->Push(&module->api,&id,E15_UserApi_Msg_HighCancelOrder,0,e,1 );
}

const InstrumentTradeInfoByUser *E15_TradeUserHelper::GetInstrumentInfo(const char * ins)
{
	InstrumentUserDataBundle * bundle = FindBundle(ins);
	if( !bundle )
		return 0;
	return &bundle->info;
}

void E15_TradeUserHelper::SetFollowed(int followed_cnt)
{
	followed = followed_cnt;
}


int E15_TradeUserHelper::delay_req(int msg,int delay,E15_Id * qry_id)
{
	if( delay <= 0 )
		return 0;

	E15_TradeQryId *  qry = 0;
	if( qry_id )
	{
		qry = new E15_TradeQryId(qry_id);
	}
	module->dp->SetTimer(0,&module->driver, &id,msg,0,delay, 1, 0,qry,1);
	return 1;
}

InstrumentUserDataBundle * E15_TradeUserHelper::FindBundle(const char * ins_id)
{
	E15_TreeItem * ti = module->instruments.PeekItem(0,ins_id);
	if( !ti )
		return 0;

	if(!ti->user_obj )
		return 0;
	InstrumentUserDataBundle * bundle = (InstrumentUserDataBundle *)((E15_QIF_Instrument *)ti->user_obj)->user_obj->users->Peek(base.index);
	return bundle;

}

void OpenTask_imp(E15_Dispatch * dp,E15_Id * sender,E15_Id * receiver,E15_QIF_Instrument * ins,const TradeUUID2 * uuid,long long order_price,int Direct,int volume,int mode,const E15_Id * user_id)
{
	E15_String  * req_buffer = new E15_String;
	TradeTaskRequest2 * req2 = (TradeTaskRequest2 *)SerializeWithInstrumentID(req_buffer,ins->nick_id,sizeof(TradeTaskRequest2));

	req2->version = 2;

	req2->uuid = *uuid;

	req2->order_price = order_price;
	req2->strategy_price = 0;
	req2->stop_price = 0;
	req2->magnification = 10000;
	req2->volume = volume;
	req2->Direct = Direct;
	req2->multi = 0;
	req2->trade_mode = mode;
	req2->magnification = ins->info->product->magnification;

	req2->day = ins->depth->base.nTradeDay;
	req2->time = ins->depth->base.nTime;
	req2->price_tick = ins->info->product->price_tick;
	req2->Multiple = ins->info->product->Multiple;

	req2->userid.id = 0;
	if( user_id )
		req2->req_task_id.id = user_id->id;

	dp->Push(sender,receiver,Trade_Msg_StrategeOpen2,Direct,req_buffer);
}

void RemoveTask_imp(E15_Dispatch * dp,E15_Id * sender,E15_Id * receiver,E15_QIF_Instrument * ins,const TradeUUID2 * uuid,const E15_Id * user_id)
{
	E15_String * data = new E15_String ;
	TradeTaskRequest2 * req = (TradeTaskRequest2 *)SerializeWithInstrumentID(data,ins->nick_id,sizeof(TradeTaskRequest2));

	req->version = 2;
	req->uuid = *uuid;
	req->order_price = 0;
	req->strategy_price = 0;
	req->stop_price = 0;
	req->magnification = ins->info->product->magnification;
	req->close_index = 0;

	req->day = ins->depth->base.nTradeDay;
	req->time = ins->depth->base.nTime;
	req->price_tick = ins->info->product->price_tick;
	req->Multiple = ins->info->product->Multiple;
	req->userid.id = receiver->id;
	if( user_id )
		req->req_task_id.id = user_id->id;
	dp->Push(sender,receiver,Trade_Msg_StrategyPosRemove,req->Direct,data );
}

void ChangeOpenPrice_imp(E15_Dispatch * dp,E15_Id * sender,E15_Id * receiver,E15_QIF_Instrument * ins,const TradeUUID2 * uuid,long long order_price,const E15_Id * user_id)
{
	E15_String  * req_buffer = new E15_String;
	TradeTaskRequest2 * req2 = (TradeTaskRequest2 *)SerializeWithInstrumentID(req_buffer,ins->nick_id,sizeof(TradeTaskRequest2));

	req2->version = 2;

	req2->uuid = *uuid;

	req2->order_price = order_price;
	req2->magnification = ins->info->product->magnification;

	req2->day = ins->depth->base.nTradeDay;
	req2->time = ins->depth->base.nTime;
	req2->price_tick = ins->info->product->price_tick;
	req2->Multiple = ins->info->product->Multiple;
	if( user_id )
		req2->req_task_id.id = user_id->id;
	dp->Push(sender,receiver,Trade_Msg_ChangeOpenPrice,0,req_buffer);
}

void ChangeClosePrice_imp(E15_Dispatch * dp,E15_Id * sender,E15_Id * receiver,E15_QIF_Instrument * ins,const TradeUUID2 * uuid,long long order_price,const E15_Id * user_id)
{
	E15_String  * req_buffer = new E15_String;
	TradeTaskRequest2 * req2 = (TradeTaskRequest2 *)SerializeWithInstrumentID(req_buffer,ins->nick_id,sizeof(TradeTaskRequest2));

	req2->version = 2;

	req2->uuid = *uuid;

	req2->order_price = order_price;
	req2->magnification = ins->info->product->magnification;

	req2->day = ins->depth->base.nTradeDay;
	req2->time = ins->depth->base.nTime;
	req2->price_tick = ins->info->product->price_tick;
	req2->Multiple = ins->info->product->Multiple;
	if( user_id )
		req2->req_task_id.id = user_id->id;
	dp->Push(sender,receiver,Trade_Msg_ChangeClosePrice,0,req_buffer);
}

void CancelOpen_imp(E15_Dispatch * dp,E15_Id * sender,E15_Id * receiver,E15_QIF_Instrument * ins,const TradeUUID2 * uuid,const E15_Id * user_id)
{
	E15_String  * req_buffer = new E15_String;
	TradeTaskRequest2 * req2 = (TradeTaskRequest2 *)SerializeWithInstrumentID(req_buffer,ins->nick_id,sizeof(TradeTaskRequest2));

	req2->version = 2;
	req2->uuid = *uuid;

	req2->day = ins->depth->base.nTradeDay;
	req2->time = ins->depth->base.nTime;
	req2->price_tick = ins->info->product->price_tick;
	req2->Multiple = ins->info->product->Multiple;
	if( user_id )
		req2->req_task_id.id = user_id->id;
	dp->Push(sender,receiver,Trade_Msg_StrategeCancelOpen,0,req_buffer);
}

void CancelClose_imp(E15_Dispatch * dp,E15_Id * sender,E15_Id * receiver,E15_QIF_Instrument * ins,const TradeUUID2 * uuid,const E15_Id * user_id)
{
	E15_String  * req_buffer = new E15_String;
	TradeTaskRequest2 * req2 = (TradeTaskRequest2 *)SerializeWithInstrumentID(req_buffer,ins->nick_id,sizeof(TradeTaskRequest2));

	req2->version = 2;
	req2->uuid = *uuid;

	req2->day = ins->depth->base.nTradeDay;
	req2->time = ins->depth->base.nTime;
	req2->price_tick = ins->info->product->price_tick;
	req2->Multiple = ins->info->product->Multiple;
	if( user_id )
		req2->req_task_id.id = user_id->id;
	dp->Push(sender,receiver,Trade_Msg_StrategeCancelClose,0,req_buffer);
}
