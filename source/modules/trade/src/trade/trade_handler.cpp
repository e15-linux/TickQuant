#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>

#include "E15_system.h"

#include "E15_debug.h"
#include "E15_thread.h"

#include "trade_handler.h"
#include "stock_msg.h"

#include "trade_instrument.h"
#include "trade_task.h"

#include "user_data.h"
#include "user_helper.h"

Trade_Handler::Trade_Handler(E15_TradeUserHelper * _user)
{
	user = _user;

	m_tradingday = 0;
	m_ins_day = 0;
	init_flags = 0;
	is_pwd_error = 0;

	req_login_delay_timer = 0;

	cancel_display = 0;
//	quote_relogin_flag = 0;
	trade_relogin_flag = 0;

	ins_insert_index = 0;

	m_mgr.SetShareData(_user);

	memset(&m_trade.statistic,0,sizeof(m_trade.statistic) );

	req_login_delay = 0;
	query_Commission_all = 0;
	query_Margin_all = 0;
	m_confirm_day = 0;
}

Trade_Handler::~Trade_Handler()
{
	m_trade.Clear();
}

void Trade_Handler::Stop()
{
	m_trade.Clear();
}

void  Trade_Handler::Reset()
{
	doExit();
}

void Trade_Handler::doExit()
{
	m_trade.m_tasks->RemoveAll();
	user->query_mgr.list->RemoveAll();
	user->query_mgr.task->RecycleAll();
	m_trade.position->RemoveAll();
}


void trader_handler_on_task_load(HistoryCallbackData * cb)
{
	((Trade_Handler*)cb->obj)->OnTaskLoad(cb);
}

void Trade_Handler::LoadTask()
{
	m_trade.trade_record->LoadTask(this,trader_handler_on_task_load);
}


void Trade_Handler::OnTaskLoad(HistoryCallbackData * cbd)
{
	InstrumentUserDataBundle * bundle = user->FindBundle(cbd->instrument);
	if( !bundle )
		return ;


	if(bundle->trade_obj->hash_user->Lookup3(cbd->req->uuid.strategy_user,cbd->req->uuid.day_time,cbd->req->uuid.trade) )
	{
//		E15_Debug::Printf(0,"Task [%u:%u:%u:%u] already in task list\n",cbd->req->uuid.date,cbd->req->uuid.time,cbd->req->uuid.strategy,cbd->req->uuid.seq);
		return ;
	}

	Trader_UserTask * task = new Trader_UserTask;
	task->user = user->broke.m_username.c_str();
	task->bundle = bundle;
	task->TradingDay = cbd->trading_day;

	task->req = *cbd->req;

	task->pos.order_price = cbd->req->strategy_price;
	task->pos.Volume_Opened = cbd->open_volume;
	task->pos.Volume_Closed = cbd->close_volume;
	task->pos.open_complete = 1;

	task->pos.task_open_price = cbd->open_price;
	task->pos.task_close_price = cbd->close_price;
	task->pos.Direct = cbd->req->Direct;

	FormatTradeUUID2(&task->req.uuid,&task->uuid_fmt);
	task->callback.uuid = &task->req.uuid;
	task->callback.uuid_fmt = task->uuid_fmt.c_str();
	task->callback.direct = cbd->req->Direct;
	task->callback.open_price = cbd->req->order_price;

	m_trade.m_tasks->PutTail(task);
	if( bundle->ins->user_obj->app_ins )
		user->module->triger->OnTaskBegin(user, bundle->ins->user_obj->app_ins, &task->callback);

	bundle->trade_obj->hash_user->SetAt3(task,task->req.uuid.strategy_user,task->req.uuid.day_time,task->req.uuid.trade);

	user->module->price_str[0].FormatPrice(task->pos.task_open_price, bundle->ins->info->product->magnification, bundle->ins->info->product->rounded);

/*
	E15_Debug::Printf(0,"恢复任务 ID = %s:%s,open_price/volume=%s/%d ,任务交易日=%u，当前交易日=%u\n",
			bundle->ins->nick_id, task->uuid_fmt.c_str() ,
			user->module->price_str[0].c_str(),task->pos.Volume_Opened - task->pos.Volume_Closed,task->TradingDay,m_mgr.m_day);
*/
	user->data->log->Printf(0,"恢复任务 ID = %s:%s,open_price/volume=%s/%d ,任务交易日=%u，当前交易日=%u\n",
			bundle->ins->nick_id, task->uuid_fmt.c_str(),
			user->module->price_str[0].c_str(),task->pos.Volume_Opened - task->pos.Volume_Closed,task->TradingDay,m_mgr.m_day);

}


void Trade_Handler::OnTaskMsg(E15_Msg * msg)		//其他进程发送的消息
{
	switch(msg->msg )
	{
	case Trade_Msg_StrategeSetUser:
		if( m_trade.m_limit->FindStrategy(msg->submsg) )
			return;
		m_trade.m_limit->SetStrategy(msg->submsg,msg->s);
		return;
	default:
		break;
	}

	const char * Instrument = 0;
	TradeTaskRequest2 * req = 0;
	Instrument = GetInstrumentAndData( msg->s->c_str(), msg->s->Length(),(const char **) &req);
	InstrumentUserDataBundle * bundle = user->FindBundle(Instrument);
	if( !bundle )
	{
		E15_Debug::Printf(0, "消息%lu 未找到合约%s\n",msg->msg,Instrument);
		return;
	}

	switch( msg->msg )
	{
	case Trade_Msg_StrategeOpen2:
		m_mgr.doReqOpen(bundle, req);
		break;
	case Trade_Msg_StrategeClose2:
	case Trade_Msg_StrategeForceClose2:
		m_mgr.doReqClose(bundle, req);
		break;
	case Trade_Msg_ChangeOpenPrice:
		m_mgr.doChangeOpenPrice(bundle, req);
		break;
	case Trade_Msg_ChangeClosePrice:
		m_mgr.doChangeClosePrice(bundle, req);
		break;
	case Trade_Msg_StrategeCancelOpen:
		m_mgr.doReqCancelOpen(bundle, req);
		break;
	case Trade_Msg_StrategeCancelClose:
		m_mgr.doReqCancelClose(bundle, req);
		break;
	case Trade_Msg_StrategyPosRemove:
		m_mgr.doRemove(bundle, req);
		break;
	case Trade_Msg_UserOpen:
		m_mgr.doUserOpen(bundle, req->order_price, req->Direct, req->volume, req->trade_mode);
		break;
	case Trade_Msg_UserClose:
		m_mgr.doUserClose(bundle, req->order_price, req->Direct, req->volume, req->trade_mode);
		break;
	case Trade_Msg_StrategyPosClose:
		break;
	default:
		break;
	}
}

void Trade_Handler::OnAppMsg(E15_Msg * msg)		//其他进程发送的消息
{
	switch( msg->msg )
	{
	case E15_UserApi_Msg_ReqLogin:
	{
		unsigned int day = 0;
		unsigned int ms = 0;

		E15_SystemApi::GetDayTime(&day,&ms);
		OnCheckTimer(day,ms);

	}
		break;
	default:
		break;
	}

}
