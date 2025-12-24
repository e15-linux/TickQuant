#include <stdio.h>
#include <unistd.h>
#include <stdlib.h>
#include <time.h>
#include <string.h>

#include "E15_debug.h"
#include "E15_file.h"

#include "trade_server.h"

#include "stock_msg.h"
#include "E15_system.h"

#include "stock_modules.h"
#include "callback_obj.h"
#include "trade_server_msg.h"

#include "strategy_inf.h"
#include "trade_limit.h"

#include "admin_inf.h"

void E15_TradeServer::InitSelfCall()
{
	memset(self_call,0,sizeof(self_call) );

	self_call[TradeServerMsg_UserInit] = &E15_TradeServer::SC_UserInit;
	self_call[TradeServerMsg_UserUnInit] = &E15_TradeServer::SC_UserUnInit;
	self_call[TradeServerMsg_UserLoginOk] = &E15_TradeServer::SC_OnUserLoginOk;
	self_call[TradeServerMsg_UserOffline] = &E15_TradeServer::SC_OnUserOffline;
	self_call[TradeServerMsg_InsInit] = &E15_TradeServer::SC_InsInit;

	self_call[TradeServerMsg_InsRemove] = &E15_TradeServer::SC_InsRemove;

	self_call[TradeServerMsg_InsFinish] = &E15_TradeServer::SC_InsFinish;

	self_call[TradeServerMsg_DepthData] = &E15_TradeServer::SC_Depth;
	self_call[TradeServerMsg_PrintProduct] = &E15_TradeServer::SC_PrintProduct;
	self_call[TradeServerMsg_PrintInstrument] = &E15_TradeServer::SC_PrintInstrument;
	self_call[TradeServerMsg_PrintDepth] = &E15_TradeServer::SC_PrintDepth;

	self_call[TradeServerMsg_TaskInfo] = &E15_TradeServer::SC_TaskInfo;
	self_call[TradeServerMsg_PrintTask] = &E15_TradeServer::SC_PrintTask;
	self_call[TradeServerMsg_CloseTask] = &E15_TradeServer::SC_CloseTask;
	self_call[TradeServerMsg_RemoveTask] = &E15_TradeServer::SC_RemoveTask;

	self_call[TradeServerMsg_OrderInfo] = &E15_TradeServer::SC_OrderInfo;
	self_call[TradeServerMsg_PrintOrder] = &E15_TradeServer::SC_PrintOrder;
	self_call[TradeServerMsg_CancelOrder] = &E15_TradeServer::SC_CancelOrder;

	self_call[TradeServerMsg_PluginCmd] = &E15_TradeServer::SC_PluginCmd;
	self_call[TradeServerMsg_PluginEnableOpen] = &E15_TradeServer::SC_PluginEnable;
	self_call[TradeServerMsg_PluginDisableOpen] = &E15_TradeServer::SC_PluginEnable;

	self_call[TradeServerMsg_PositionChange] = &E15_TradeServer::SC_UpdateUserPosition;
	self_call[TradeServerMsg_UserReady] = &E15_TradeServer::SC_UserReady;
	self_call[TradeServerMsg_PrintPosition] = &E15_TradeServer::SC_PrintPosition;
	self_call[TradeServerMsg_CloseAllPosition] = &E15_TradeServer::SC_ClearPosition;
	self_call[TradeServerMsg_UpdateDominant] = &E15_TradeServer::SC_UpdateDominant;
	
}

void E15_TradeServer::OnWebBase(E15_ServiceInfo * info,E15_ServiceCmd * cmd,E15_Object *  obj)
{
	switch( cmd->cmd)
	{
	case Self_Call_Msg_Web_OnLine:
		OnOpenWeb(&cmd->sender);
		break;
	case Self_Call_Msg_Web_Offline:
		OnCloseWeb(&cmd->sender);
		break;
	case Self_Call_Msg_Web_StrategyChange:
	case Self_Call_Msg_Web_AccountChange:
	case Self_Call_Msg_Web_SubscribAccount:
	case Self_Call_Msg_Web_UnSubscribAccount:
	case Self_Call_Msg_Web_SubscribeDepthByTradePos:
	case Self_Call_Msg_Web_SubscribeDepthByStrategyPos:
	case Self_Call_Msg_Web_UnSubscribeDepthByTradePos:
	case Self_Call_Msg_Web_UnSubscribeDepthByStrategyPos:
		break;
	}
}

void E15_TradeServer::OnWebStrategy(E15_ServiceInfo * info,E15_ServiceCmd * cmd,E15_Object *  obj)
{
	switch( cmd->cmd )
	{
    case Self_Call_Msg_Web_StrategeGetLimt :
    case Self_Call_Msg_Web_StrategeSetUser:
    case Self_Call_Msg_Web_StrategeSetProduct:
    case Self_Call_Msg_Web_StrategeSetInstrument:
    case Self_Call_Msg_Web_StrategeForceClose:
    case Self_Call_Msg_Web_StrategeForceClose2:
    case Self_Call_Msg_Web_GetHistoryTrade:
    case Self_Call_Msg_Web_UserOpen:
    case Self_Call_Msg_Web_UserClose:
		break;
	}
}

void E15_TradeServer::OnWebStrategyExt(E15_ServiceInfo * info,E15_ServiceCmd * cmd,E15_Object *  obj)
{
	switch( cmd->cmd )
	{
    case Self_Call_Msg_Web_StrategyPosRemove:
    case Self_Call_Msg_Web_StrategeGetTradeInfo:
    case Self_Call_Msg_Web_StrategeListStrategy:
		break;
	}
}

void E15_TradeServer::OnWebUser(E15_ServiceInfo * info,E15_ServiceCmd * cmd,E15_Object *  obj)
{
	switch (cmd->cmd)
	{
    case Self_Call_Msg_Web_StrategyPosClose:
    case Self_Call_Msg_Web_StrategyPosReopen:
    case Self_Call_Msg_Web_StrategyFilter:
    case Self_Call_Msg_Web_StrategyPlugin:
    case Self_Call_Msg_Web_StrategyHistory:
    case Self_Call_Msg_Web_BatchReOrder:
    case Self_Call_Msg_Web_ClearPosition:
		break;
	default:
		break;
	}
}

void E15_TradeServer::OnSelfCall(E15_ServiceInfo * info,E15_ServiceCmd * cmd,E15_Object *  obj)
{
	if( cmd->cmd < TradeServerMsg_Base_Max)
	{
		(this->*self_call[cmd->cmd])(cmd,obj);
		return;
	}

	if( cmd->cmd < Self_Call_Msg_Web_Base_Max)
	{
		OnWebBase(info,cmd,obj);
		return;
	}

	if( cmd->cmd < Self_Call_Msg_Web_Strategy_Max )
	{
		OnWebStrategy(info,cmd,obj);
		return;
	}
	
	if( cmd->cmd < Self_Call_Msg_Web_StrategyExt_Max )
	{
		OnWebStrategyExt(info,cmd,obj);
		return;
	}

	if( cmd->cmd < Self_Call_Msg_Web_User_Max )
	{
		OnWebUser(info,cmd,obj);
		return;
	}

	OnWebAdmin(info,cmd,obj);
}

/*
	空换
	多换
	双开
	双平
*/
int doPrintDepth(E15_QIF_Instrument * ins,const MarketDepthData2 * depth,E15_String * price_str)
{
	if( !ins )
		return 0;
	if( !ins->print_flag )
		return 0;
	if( depth->base.nTradeDay == 0 )
		return 0;

	const char * oc = "双开";
	const char * to = "换手";
	int bs = ins->delta->bid - ins->delta->ask;
	if( bs == 0 )
	{
		to = "换手";
		if( ins->delta->pos < 0 )
			oc = "双平";
		else
			oc = "双开";
	}
	else if( ins->delta->ask == 0 )
	{
		to = "多换";
		if( ins->delta->pos < 0 )
			oc = "多平";
		else
			oc = "多开";
	}
	else if( ins->delta->bid == 0 )
	{
		if( ins->delta->pos < 0 )
			oc = "空平";
		else
			oc = "空开";
		to = "空换";
	}
	else
	{
		if( ins->delta->pos < 0 )
			oc = "双平";
		else
			oc = "双开";
		to = "双换";
	}

	price_str[0].FormatPrice(depth->base.nPrice, ins->info->product->magnification, ins->info->product->rounded);
	price_str[1].FormatPrice(depth->base.bid_ask.Bid, ins->info->product->magnification, ins->info->product->rounded);
	price_str[2].FormatPrice(depth->base.bid_ask.Ask, ins->info->product->magnification, ins->info->product->rounded);
	E15_Debug::PrintfNT(0, "[%u:%09u] %s %s|%4d:%s/%s:%4d [pos:%ld,vol:%d,买:%d,卖:%d:%s:%d,%s:%d,买撤:%d,卖撤=%d]\n",
		depth->base.nActionDay,depth->base.nTime,
		ins->nick_id,price_str[0].c_str(),
		depth->base.bid_ask.AskVolume,price_str[2].c_str(),
		price_str[1].c_str(),depth->base.bid_ask.BidVolume,
		ins->delta->pos,ins->delta->vol,ins->delta->bid,ins->delta->ask,to,ins->delta->turnover,oc,ins->delta->open_close,ins->delta->cancel.bid,ins->delta->cancel.ask);

	return 1;
}


E15_QIF_DepthData * E15_TradeServer::OnDepth(E15_QIF_Instrument * ins,E15_QIF_DepthData * depth,int history_flag)
{
	do
	{
		if( history_flag )
		{
			check_dominant_flag = 0;
			break;
		}

		if( depth->depth->base.nTradeDay > m_modules->trading_day )
			m_modules->trading_day = depth->depth->base.nTradeDay;
		if( force_check_dominant )
			break;

		if( ins->product->dominant.tradeDay == depth->depth->base.nTradeDay )
			break;
		//主力合约无标识，初始启动时可能出现。所以强制计算主力合约
		force_check_dominant = 1;
		if( check_dominant_flag > 59 )
			check_dominant_flag = 57; //check_dominant_flag = 60即开始计算主力，这里设置为57,
	}while(0);

	ins->user_obj->price = depth->depth->base.nPrice;
	E15_QIF_DepthData * old = ins->Replace(depth);
	if( m_modules->print_flag && ins->print_flag )
		doPrintDepth(ins,depth->depth,price_str);
	return old;
}

void E15_TradeServer::SC_Depth(E15_ServiceCmd * cmd,E15_Object *  obj)
{
	DepthEvt * e = (DepthEvt*)obj;

	E15_QIF_DepthData * old = OnDepth(e->ins,e->depth,0);
	e->depth = old;
}

void on_arbitrage_depth(E15_QIF_Instrument * ins,void * obj)
{
	((E15_TradeServer *)obj)->OnArbitrageDepth(ins);
}

void E15_TradeServer::OnArbitrageDepth(E15_QIF_Instrument * ins)
{
	do
	{
		if( ins->depth->base.nTradeDay > m_modules->trading_day )
			m_modules->trading_day = ins->depth->base.nTradeDay;
		if( force_check_dominant )
			break;

		if( ins->product->dominant.tradeDay == ins->depth->base.nTradeDay )
			break;
		//主力合约无标识，初始启动时可能出现。所以强制计算主力合约
		force_check_dominant = 1;
		if( check_dominant_flag > 59 )
			check_dominant_flag = 57; //check_dominant_flag = 60即开始计算主力，这里设置为57,
	}while(0);

	ins->user_obj->price = ins->depth->base.nPrice;

	E15_String * dia = 0;

	if( ins->user_obj->is_need )
	{
		if( m_modules->dia )
		{
			dia = new E15_String;
			ins->depth_data->Dump(dia);
		}

		do
		{
			if( dia ) //当需要组合数据处理时
			{
				m_modules->dia->OnTick(ins->user_obj->dia.bundle,dia,0);
				break;
			}
			if( !m_modules->strategy )
				break;
			if( ins->user_obj->bundle_cnt < 1 )
				break;
			E15_String *tick = new E15_String;
			ins->depth_data->Dump(tick);

			m_modules->strategy->doTick(ins->user_obj->bundle,ins->user_obj->bundle_cnt,tick,0);
		}while(0);
	}

	if( !m_modules->print_flag )
		return ;
	if( !ins->print_flag )
		return ;
	doPrintDepth(ins,ins->depth,price_str);
}


struct InsRemoveParams
{
	E15_StockModuleBundle * module;
	E15_QIF_Instrument * ins;
};

int CallInsRemove(E15_TradeUserCallback * cb,InsRemoveParams * p)
{
	if( cb->user->data->info->index > 1023)
		return 0;
	if( !p->ins->user_obj )
		return 0;
	InstrumentUserInfo * iu = p->ins->user_obj;
	if( !iu->strategy[cb->user->data->info->index] )
		return 0;

	p->module->strategy->OnInsRemove(iu->strategy[cb->user->data->info->index]->bundle);
	return 0;
}

void E15_TradeServer::SC_InsRemove(E15_ServiceCmd * cmd,E15_Object *  obj)
{
	E15_String * s = (E15_String *)obj;
	E15_QIF_Instrument * ins = m_modules->cache->PeekInstrument(s->c_str() );
	if( !ins )
		return ;
	InsRemoveParams dp;
	dp.module = m_modules;
	dp.ins = ins;
	m_modules->users->each((int (*)(E15_Object * ,void *))CallInsRemove,&dp);
	m_modules->cache->RemoveInstrument(s->c_str());
}

void E15_TradeServer::SC_InsInit(E15_ServiceCmd * cmd,E15_Object *  obj)
{
	InstrumentInitEvt * e = (InstrumentInitEvt *)obj;
	e->ins = m_modules->cache->CheckInstrument(e->trade_ins->info->base,e->trade_ins->info->product);
	do
	{
		if( !e->ins )
			break;
		if( e->ins->user_obj )
			break;

		do
		{
			if( !e->trade_ins->ar_info )
				break;
			if( e->ins->ar_info )
				break;
			//这是一个自定义套利合约
			if( !e->trade_ins->ar_info->a )
				break;
			if( !e->trade_ins->ar_info->b )
				break;

			E15_QIF_Instrument * a = m_modules->cache->PeekInstrument(e->trade_ins->ar_info->a->nick_id);
			if( !a )
				break;
			E15_QIF_Instrument * b = m_modules->cache->PeekInstrument(e->trade_ins->ar_info->b->nick_id);
			if( !b )
				break;
			E15_QIF_Arbitrage * ar = Create_E15_QIF_Arbitrage();
			ar->Init(e->ins, a, b);
			ar->SetCallback(on_arbitrage_depth, this);
		}while(0);

		e->ins->Copy(e->depth);
		InstrumentUserInfo * user_obj = new InstrumentUserInfo;
		e->ins->SetData(user_obj,Delete_InstrumentUserInfo);

		//所有用户进行数据准备
		if( m_modules->dia )
		{
			user_obj->dia.cb.si = user_obj;
			//图表
			user_obj->dia.bundle = CreateDiaBundle();
			user_obj->dia.bundle->ins = e->ins;
			user_obj->dia.bundle->triger = m_modules->dia_triger;
			user_obj->dia.bundle->cbdata = &user_obj->dia.cb;
			//交易
			m_modules->dia->InitInstrument(user_obj->dia.bundle);
		}

		if( m_modules->strategy )
		{
			InitTradeCallbackParams ip;
			ip.strategy = m_modules->strategy;
			ip.ins = e->ins;
			m_modules->users->each((int (*)(E15_Object * ,void *))InitTradeCallback,&ip);
		}
	}while(0);
	e->e->Set();
}

void E15_TradeServer::SC_InsFinish(E15_ServiceCmd * cmd,E15_Object *  obj)
{
	//m_modules->cache->UpdateDominant( 0, 0);
	m_ins_json.Reset();
	m_modules->cache->Dump(&m_ins_json,(E15_InstrumentImportCallback *)0);
}

void E15_TradeServer::SC_PrintProduct(E15_ServiceCmd * cmd,E15_Object *  obj)
{
	m_modules->cache->PrintDominant();
}

void E15_TradeServer::SC_PrintInstrument(E15_ServiceCmd * cmd,E15_Object *  obj)
{
	m_modules->cache->PrintInstrument();
}

void E15_TradeServer::SC_PrintDepth(E15_ServiceCmd * cmd,E15_Object *  obj)
{
	const char * s = ((E15_String*)obj)->c_str();
	E15_QIF_Instrument * ins = m_modules->cache->PeekInstrument(s);
	if( !ins )
	{
		E15_Debug::Printf(0, "合约 %s 不存在\n",s);
		return ;
	}
	ins->print_flag = !ins->print_flag;
	if( ins->print_flag )
	{
		doPrintDepth(ins,ins->depth,price_str);
	}
	else
		E15_Debug::Printf(0, "%s 行情打印 关闭\n",s);
}

void E15_TradeServer::SC_OrderInfo(E15_ServiceCmd * cmd,E15_Object *  obj)
{
	TS_OrderItem * oi = (TS_OrderItem *)obj;
	if( cmd->status )
	{
		oi->user->data->cb->orders->PutTail(oi);
		E15_Debug::PrintfNT(0, "%s\n",oi->display.c_str() );
		return ;
	}

	if( oi->is_cancel )
		E15_Debug::PrintfNT(0, "订单 %s 已撤单，成交=%d\n",oi->display.c_str() ,oi->VolumeTraded);
	else
		E15_Debug::PrintfNT(0, "订单 %s 已完成，成交%d\n",oi->display.c_str() ,oi->VolumeTraded);
}

struct SC_PrintParams
{
	E15_Queue * q;
	unsigned int index;
	const char * filter;
	long long 	 profit;
	struct
	{
		int	 vol;	//
		int	 cnt;
	}buy,sell;
};

int sc_print_order(TS_OrderItem * obj,SC_PrintParams * p)
{
	if( p->filter )
	{
		if( strstr(obj->ins->nick_id,p->filter) != obj->ins->nick_id )
			return 0;
	}

	TS_PrintItemRef * ref = new TS_PrintItemRef( obj);
	p->q->PutTail(ref);

	E15_Debug::PrintfNT(0, "[%3u] %s 已成交=%d\n",p->index,obj->display.c_str(),obj->VolumeTraded );
	p->index++;
	return 0;

}

void E15_TradeServer::SC_PrintOrder(E15_ServiceCmd * cmd,E15_Object *  obj)
{
	SC_PrintParams pp;
	pp.profit = 0;
	pp.q = m_modules->current->data->cb->print_order;

	pp.q->RemoveAll();
	pp.index = 0;
	pp.filter = 0;
	if( obj )
		pp.filter = ((E15_String *)obj)->c_str();
	m_modules->current->data->cb->orders->each( (int (*)(E15_Object *,void *))sc_print_order, &pp);
}

void E15_TradeServer::SC_CancelOrder(E15_ServiceCmd * cmd,E15_Object *  obj)
{
	TS_PrintItemRef * ref;
	unsigned int i = cmd->receiver.l;
	ref = (TS_PrintItemRef *)m_modules->current->data->cb->print_order->At(i,0);
	for( i=cmd->receiver.l;i <= cmd->receiver.h; i++)
	{
		if( !ref )
			break;
		if( ref->item )
			m_modules->current->CancelOrder(ref->order->ins->nick_id, &ref->order->OrderSysID );
		ref = (TS_PrintItemRef *)ref->Next();
	}
}


void E15_TradeServer::SC_TaskInfo(E15_ServiceCmd * cmd,E15_Object *  obj)
{
	TS_TaskItem * ti = (TS_TaskItem *)obj;
	if( cmd->status > 0 )
		ti->user->data->cb->tasks->PutTail(ti);
	Admin_OnTask(ti->user,ti,cmd->status);
}

int sc_print_task(TS_TaskItem * obj,SC_PrintParams * p)
{
	if( p->filter )
	{
		if( strstr(obj->ins->nick_id,p->filter) != obj->ins->nick_id )
			return 0;
	}

	TS_PrintItemRef * ref = new TS_PrintItemRef( obj);
	p->q->PutTail(ref);

	long long profit = ((ref->task->ins->depth->base.nPrice - ref->task->task_open_price)*ref->task->ins->info->product->Multiple*(ref->task->Volume_Opened - ref->task->Volume_Closed))/ref->task->ins->info->product->magnification;
	if( ref->task->Direct < 0 )
		profit = -profit;

	p->profit += profit;

	if( ref->task->Direct > 0 )
	{
		p->buy.cnt++;
		p->buy.vol+= obj->Volume_Opened;
	}
	else
	{
		p->sell.cnt++;
		p->sell.vol+= obj->Volume_Opened;
	}
	E15_Debug::PrintfNT(0, "[%3u] %s,持盈=%lld\n",p->index,obj->display.c_str(),profit);
	p->index++;
	return 0;

}

void E15_TradeServer::SC_PrintTask(E15_ServiceCmd * cmd,E15_Object *  obj)
{
	SC_PrintParams pp;
	pp.q = m_modules->current->data->cb->print_task;

	pp.q->RemoveAll();
	pp.index = 0;
	pp.filter = 0;
	pp.profit = 0;
	pp.buy.vol = 0;
	pp.buy.cnt = 0;
	pp.sell.vol = 0;
	pp.sell.cnt = 0;

	if( obj )
		pp.filter = ((E15_String *)obj)->c_str();
	m_modules->current->data->cb->tasks->each( (int (*)(E15_Object *,void *))sc_print_task, &pp);

	E15_Debug::PrintfNT(0, "[SUM] 多仓(vol=%d task=%d) 空仓(vol=%d task=%d) 总浮盈=%lld\n",
			pp.buy.vol,pp.buy.cnt,pp.sell.vol,pp.sell.cnt,pp.profit);
}

void E15_TradeServer::SC_CloseTask(E15_ServiceCmd * cmd,E15_Object *  obj)
{
	TS_PrintItemRef * ref;
	unsigned int i = cmd->receiver.l;
	ref = (TS_PrintItemRef *)m_modules->current->data->cb->print_task->At(i,0);
	for( i=cmd->receiver.l;i <= cmd->receiver.h; i++)
	{
		if( !ref )
			break;
		if( ref->item )
			m_modules->current->CloseTask(ref->task->ins, &ref->task->uuid );
		ref = (TS_PrintItemRef *)ref->Next();
	}
}

void E15_TradeServer::SC_RemoveTask(E15_ServiceCmd * cmd,E15_Object *  obj)
{
	TS_PrintItemRef * ref;
	unsigned int i = cmd->receiver.l;
	ref = (TS_PrintItemRef *)m_modules->current->data->cb->print_task->At(i,0);
	for( i=cmd->receiver.l;i <= cmd->receiver.h; i++)
	{
		if( !ref )
			break;
		if( ref->item )
			m_modules->current->RemoveTask(ref->task->ins, &ref->task->uuid );
		ref = (TS_PrintItemRef *)ref->Next();
	}
}

int do_plugin_cmd(E15_TradeUserCallback * cb,E15_String * s)
{
	cb->plugin->plugin->OnCmd(0,s );
	return 0;
}

void E15_TradeServer::SC_PluginCmd(E15_ServiceCmd * cmd,E15_Object *  obj)
{
	if( !m_modules->strategy )
		return;
	m_modules->strategy->doCmd( (E15_String *)obj);
	//m_modules->users->each((int (*)(E15_Object * ,void *))do_plugin_cmd,obj);
}


void E15_TradeServer::SC_PluginEnable(E15_ServiceCmd * cmd,E15_Object *  obj)
{
	if( !m_modules->strategy )
		return;
	E15_String * s = (E15_String * )obj;
	E15_QIF_Instrument * ins = m_modules->cache->PeekInstrument(s->c_str() );
	if( ins )
	{
		m_modules->strategy->Enable(ins->user_obj->bundle,ins->user_obj->bundle_cnt, cmd->status);
		return ;
	}

	E15_QIF_Product * p = m_modules->cache->PeekProduct(s->c_str() );
	if( !p )
		return ;

	ins = (E15_QIF_Instrument *)p->instruments->Head(0);

	while( ins )
	{
		m_modules->strategy->Enable(ins->user_obj->bundle,ins->user_obj->bundle_cnt, cmd->status);
		ins = (E15_QIF_Instrument *)ins->Next();
	}
}

int web_json_users(E15_TradeUser * cb,E15_Value * json);

extern const char * g_follow_user;
extern int g_follow_multi ;
extern E15_Service * g_server;
void NotifyJson(const char * json,int len)
{
	E15_Id id;
	id.h = 3;
	id.l = 0; //广播
	E15_ServiceCmd cmd;
	cmd.cmd = Stock_Msg_PluginNotifyJson;
	g_server->Notify(&id, &cmd, json, len,1);
}

void E15_TradeServer::SC_UserInit(E15_ServiceCmd * cmd,E15_Object *  obj)
{
	E15_TradeUserCallback * cb = (E15_TradeUserCallback *)obj;
	if( !m_modules->current )
	{
		cb->selected = 1;
		m_modules->current = cb->user;
		m_modules->app->SetPrompt(cb->user->data->info->username);
	}

	do
	{
		if( !g_follow_user )
			break;
		if( g_follow_multi <= 0 )
			break;

		if( strcmp(cb->user->data->info->username, g_follow_user) !=0 )
			break;
		cb->followed = g_follow_multi;
		g_follow_user = 0;//已经匹配到用户后，不需要继续匹配
		cb->user->SetFollowed(cb->followed);

		E15_Debug::Log(0, "%s 被跟单 ，跟单倍数 %d\n",cb->user->data->info->username,cb->followed);
	}while(0);

	m_modules->users->PutTail(cb);
	do_json_user(cb->user,&json_user_list);
	web_json_users(cb->user,&m_account_json);

	if( admin_gw.l  )
	{
		E15_ServiceCmd cmd;

		cmd.cmd = Trade_Msg_TraderUserlist;
		cmd.status = 1;

		Notify(&admin_gw,&cmd,&json_user_list,1 );
	}

	do_notify_web(Trade_Msg_ListUser,0,&m_account_json);

	if( !m_modules->strategy )
		return ;
	// if( cb->strategy_triger )
	// 	return ;

	// cb->strategy_triger = new E15_StrategyOrderHelper(cb->user,m_modules);

	// StrategyPluginCreateInfo info = {0};
	// info.NotifyJson = NotifyJson;
	// info.script_glue_by_suffix = 0;

	// info.strategy_info = &cb->strategy_info;
	// info.triger = cb->strategy_triger;

	// cb->plugin = m_modules->strategy->CreatePlugin( &info);

	// cb->user->limit->SetStrategy(m_modules->strategy_id, &cb->strategy_info);

	InitTradeCallbackParams ip;
	ip.cb = cb;
	ip.strategy = m_modules->strategy;
	m_modules->cache->Each((int (*)(E15_QIF_Instrument *,void * ))InitInsTradeCB,&ip);

}

void E15_TradeServer::SC_UserUnInit(E15_ServiceCmd * cmd,E15_Object *  obj)
{
	E15_TradeUserCallback * cb = (E15_TradeUserCallback *)obj;
	if( m_modules->current == cb->user )
		m_modules->current = 0;
	delete cb;
}

int web_json_users_cb(E15_TradeUserCallback* cb,E15_Value * json);

void E15_TradeServer::SC_OnUserLoginOk(E15_ServiceCmd * cmd,E15_Object *  obj)
{
	//此时更新下主力，
//	m_modules->cache->UpdateDominant(m_modules->trading_day, 0, 0);
	json_user_list.Reset();
	m_modules->users->each((int (*)(E15_Object *,void *))do_json_user_cb, &json_user_list);

	m_account_json.Reset();
	m_modules->users->each((int (*)(E15_Object *,void *))web_json_users_cb, &m_account_json);

	do_notify_web(Trade_Msg_ListUser,0,&m_account_json);	

	if( admin_gw.l  )
	{
		E15_ServiceCmd cmd;

		cmd.cmd = Trade_Msg_TraderUserlist;
		cmd.status = 1;
		E15_Value ul;
		do_json_user( ((E15_TradeUserCallback*)obj)->user, &ul);
		Notify(&admin_gw,&cmd,&ul,1 );
	}
	json_user_list.Print();
}

void E15_TradeServer::SC_OnUserOffline(E15_ServiceCmd * cmd,E15_Object *  obj)
{
	json_user_list.Reset();
	m_modules->users->each((int (*)(E15_Object *,void *))do_json_user_cb, &json_user_list);

	if( admin_gw.l  )
	{
		E15_ServiceCmd cmd;

		cmd.cmd = Trade_Msg_TraderUserlist;
		cmd.status = 1;
		E15_Value ul;
		do_json_user( ((E15_TradeUserCallback*)obj)->user, &ul);
		Notify(&admin_gw,&cmd,&ul,1 );
	}
}

void E15_TradeServer::SC_UpdateUserPosition(E15_ServiceCmd * cmd,E15_Object *  obj)
{
	TS_PositionItem * item = (TS_PositionItem*)obj;
	do
	{
		if( item->vol == 0 )
		{
			item->ins->user_obj->m_pos_free->PutTail(item);//再查询时即不用显示
			break;
		}
		if( !cmd->status )
			break;
		item->user->data->cb->position->PutTail(item);
	}while(0);

	Admin_OnUserPositionChange(item->user);
}


void E15_TradeServer::SC_UserReady(E15_ServiceCmd * rc,E15_Object *  obj)
{
	Admin_OnUserReady((E15_TradeUser*)obj);
	m_account_json.Reset();
	m_modules->users->each((int (*)(E15_Object *,void *))web_json_users_cb, &m_account_json);
	do_notify_web(Trade_Msg_ListUser,0,&m_account_json);

	do_notify_web(Trade_Msg_StrategeGetTradeInfo,0,&((E15_TradeUser*)obj)->data->cb->json_cache.task);
	do_notify_web(Trade_Msg_PositionInfo,0,&((E15_TradeUser*)obj)->data->cb->json_cache.position);
}

int do_print_position(TS_PositionItem * pos,TradeServerPrintString * ps)
{
	E15_String price_str;
	price_str.FormatPrice(pos->ins->depth->base.nPrice, pos->ins->info->product->magnification, pos->ins->info->product->rounded);

	if( pos->pre.volume_buy != 0 ||  pos->pre.volume_sell != 0 )
	{
		if( pos->pre.volume_buy > 0 )
		{
			ps->buy_price_str.FormatPrice(pos->pre.buy_price, pos->ins->info->product->magnification, pos->ins->info->product->rounded);
			ps->profit_buy.Reset();
			if( pos->ins->depth->base.nPrice >= pos->pre.buy_price )
				ps->profit_buy.Addch('+');
			ps->profit_buy.AppendPrice((pos->ins->depth->base.nPrice - pos->pre.buy_price)*pos->pre.volume_buy*pos->ins->info->product->Multiple, pos->ins->info->product->magnification, pos->ins->info->product->rounded);
			ps->buy.Sprintf("多([%8s/%-3u],浮盈=%s)",ps->buy_price_str.c_str(),pos->pre.volume_buy,ps->profit_buy.c_str());
		}
		else
		{
			ps->buy.Reset();
		}
		if( pos->pre.volume_sell > 0 )
		{
			const char * pre = "";
			if( ps->buy.Length() > 0 )
				pre = "\n\t\t\t\t";
			ps->sell_price_str.FormatPrice(pos->pre.sell_price, pos->ins->info->product->magnification, pos->ins->info->product->rounded);
			ps->profit_sell.Reset();
			if( pos->pre.sell_price >= pos->ins->depth->base.nPrice )
			{
				ps->profit_sell.Addch('+');
			}
			ps->profit_sell.AppendPrice((pos->pre.sell_price - pos->ins->depth->base.nPrice )*pos->pre.volume_sell*pos->ins->info->product->Multiple, pos->ins->info->product->magnification, pos->ins->info->product->rounded);
			ps->sell.Sprintf("%s空([%8s/%-3u],浮盈=%s)",pre,ps->sell_price_str.c_str(),pos->pre.volume_sell,ps->profit_sell.c_str());
		}
		else
		{
			ps->sell.Reset();
		}

		E15_Debug::PrintfNT(0,"%-16s %9s [昨] %s%s\n",
				pos->ins->nick_id, price_str.c_str() ,
				ps->buy.c_str(),ps->sell.c_str());
	}
	if( pos->today.volume_buy != 0 ||  pos->today.volume_sell != 0 )
	{
		if( pos->today.volume_buy > 0 )
		{
			ps->profit_buy.Reset();
			ps->buy_price_str.FormatPrice(pos->today.buy_price, pos->ins->info->product->magnification, pos->ins->info->product->rounded);
			if( pos->ins->depth->base.nPrice >= pos->today.buy_price )
				ps->profit_buy.Addch('+');
			ps->profit_buy.AppendPrice((pos->ins->depth->base.nPrice - pos->today.buy_price)*pos->today.volume_buy*pos->ins->info->product->Multiple, pos->ins->info->product->magnification, pos->ins->info->product->rounded);
			ps->buy.Sprintf("多([%8s/%-3u],浮盈=%s)",ps->buy_price_str.c_str(),pos->today.volume_buy,ps->profit_buy.c_str());
		}
		else
		{
			ps->buy.Reset();
		}
		if( pos->today.volume_sell > 0 )
		{
			const char * pre = "";
			if( ps->buy.Length() > 0 )
				pre = "\n\t\t\t\t";
			ps->profit_sell.Reset();
			ps->sell_price_str.FormatPrice(pos->today.sell_price, pos->ins->info->product->magnification, pos->ins->info->product->rounded);
			if( pos->today.sell_price >= pos->ins->depth->base.nPrice )
				ps->profit_sell.Addch('+');
			ps->profit_sell.AppendPrice((pos->today.sell_price - pos->ins->depth->base.nPrice )*pos->today.volume_sell*pos->ins->info->product->Multiple, pos->ins->info->product->magnification, pos->ins->info->product->rounded);
			ps->sell.Sprintf("%s空([%8s/%-3u],浮盈=%s)",pre,ps->sell_price_str.c_str(),pos->today.volume_sell,ps->profit_sell.c_str());
		}
		else
		{
			ps->sell.Reset();
		}
		E15_Debug::PrintfNT(0,"%-16s %9s [今] %s%s\n",
				pos->ins->nick_id,price_str.c_str() ,ps->buy.c_str() ,ps->sell.c_str());
	}
	return 0;
}
void E15_TradeServer::SC_PrintPosition(E15_ServiceCmd * cmd,E15_Object *  obj)
{
	if( !m_modules->current )
		return ;
	E15_SystemApi::GetDayTime(&m_modules->current->data->cb->im_day, &m_modules->current->data->cb->im_ms);
	m_modules->current->data->cb->position->each( (int (*)(E15_Object * ,void *))do_print_position, &m_ps);
	E15_Debug::PrintfNT(0,"\n%s 权益=%.2f ,平盈=%.2f,手续费=%.2f 持仓盈亏=(逐笔=%.2f,逐日=%.2f),可用资金=%.2f,保证金=%.2f\n",
			m_modules->current->data->info->username,
			m_modules->current->data->info->money + 0.0000000001 ,
			m_modules->current->data->info->profit + 0.0000000001,
			m_modules->current->data->info->charge + 0.0000000001,
			m_modules->current->data->info->PosProfit.total+ 0.0000000001,
			m_modules->current->data->info->PosProfit.settlement + 0.0000000001,
			m_modules->current->data->info->money - m_modules->current->data->info->Margin - m_modules->current->data->info->FrozenMoney + 0.0000000001,
			m_modules->current->data->info->Margin + 0.0000000001);
	E15_Debug::PrintfNT(0,"		清仓ID=%u:%u\n",m_modules->current->data->cb->im_day,m_modules->current->data->cb->im_ms);
}

int do_clear_position(TS_PositionItem * pos,E15_TradeUser * user)
{
	E15_String price_str;
	price_str.FormatPrice(pos->ins->depth->base.nPrice, pos->ins->info->product->magnification, pos->ins->info->product->rounded);

	if( pos->pre.volume_buy || pos->today.volume_buy )
	{
		user->Close(pos->ins->nick_id, 0, 1, pos->pre.volume_buy + pos->today.volume_buy, 2);
	}
	if( pos->pre.volume_sell || pos->today.volume_sell )
	{
		user->Close(pos->ins->nick_id, 0, -1, pos->pre.volume_sell + pos->today.volume_sell, 2);
	}
	return 0;
}

void E15_TradeServer::SC_ClearPosition(E15_ServiceCmd * cmd,E15_Object *  obj)
{
	if( m_modules->current->data->cb->im_day == 0 && m_modules->current->data->cb->im_ms == 0 )
		return ;
	if( m_modules->current->data->cb->im_day != cmd->receiver.h )
		return ;
	if( m_modules->current->data->cb->im_ms != cmd->receiver.l )
		return ;

	m_modules->current->data->cb->im_day = 0;
	m_modules->current->data->cb->im_ms = 0;
	//清理所有仓位
	m_modules->current->data->cb->position->each( (int (*)(E15_Object * ,void *))do_clear_position, m_modules->current);

}

void E15_TradeServer::SC_UpdateDominant(E15_ServiceCmd * cmd,E15_Object *  obj)
{
	m_modules->cache->UpdateDominant();
}

