#include "E15_debug.h"
#include "stock_msg.h"

#include "trade_inf.h"
#include "callback_obj.h"
#include "trade_limit.h"
#include "strategy_inf.h"

#include "trade_server_msg.h"

E15_TradeTrigerHelper::E15_TradeTrigerHelper(E15_StockModuleBundle * m)
{
	modules = m;
	cmd_ins.cmd = TradeServerMsg_InsInit;
	cmd_depth.cmd = TradeServerMsg_DepthData;

	cmd_task.cmd = TradeServerMsg_TaskInfo;
	cmd_order.cmd = TradeServerMsg_OrderInfo;
}

E15_TradeTrigerHelper::~E15_TradeTrigerHelper()
{

}

E15_QIF_Instrument * E15_TradeTrigerHelper::OnInstrumentInfo(const E15_QIF_Instrument * ins,const E15_QIF_DepthData * depth )
{
	if( ins->info->base->is_virtual )
		return 0;

	E15_QIF_Instrument * ret = 0;
	InstrumentInitEvt * e = new InstrumentInitEvt;
	e->trade_ins = ins;
	e->depth = depth;
	modules->server->SelfCall(0,&cmd_ins,e);
	e->e->Wait();
	ret = e->ins;
	delete e;
	return ret;
} //返回应用层对该合约的管理对象

void E15_TradeTrigerHelper::OnInstrumentRemove(E15_ContractInfo * info )
{
	E15_String * s = new E15_String ;
	s->Strcpy(info->base->nick_id);

	E15_ServiceCmd cmd;
	cmd.cmd = TradeServerMsg_InsRemove;
	modules->server->SelfCall(0,&cmd,s,1);
}

struct TradeStatusCallbackInfo
{
	union 
	{
		E15_QIF_Instrument * ins;
		ProductBaseInfo * info;
	};
	int status;
	unsigned int day;
	unsigned int hhmiss;
};

int InstrumentStatusCallback(E15_TradeUserCallback * cb,TradeStatusCallbackInfo * p)
{
	if( !cb->plugin)
		return 0;
	cb->plugin->OnInstrumentStatus(p->ins->user_obj->strategy[cb->user->data->info->index]->bundle,p->status,p->day,p->hhmiss);
	return 0;
}

int ProductStatusCallback(E15_TradeUserCallback * cb,TradeStatusCallbackInfo * p)
{
	if( !cb->plugin)
		return 0;
	cb->plugin->OnProductStatus(p->info,p->status,p->day,p->hhmiss);
	return 0;
}

void E15_TradeTrigerHelper::OnProductStatus(ProductBaseInfo * info,int status,unsigned int day,unsigned int hhmiss )
{
	TradeStatusCallbackInfo cb;
	cb.info = info;
	cb.status = status;
	cb.day = day;
	cb.hhmiss = hhmiss;
	modules->users->each( (int (*)(E15_Object *,void *))ProductStatusCallback,&cb);
}

void E15_TradeTrigerHelper::OnInstrumentStatus(E15_ContractInfo * info,int status,unsigned int day,unsigned int hhmiss )
{
	E15_QIF_Instrument * ins = modules->cache->PeekInstrument(info->base->nick_id);
	if( !ins )
		return;

	TradeStatusCallbackInfo cb;
	cb.ins = ins;
	cb.status = status;
	cb.day = day;
	cb.hhmiss = hhmiss;
	modules->users->each( (int (*)(E15_Object *,void *))InstrumentStatusCallback,&cb);
}

void E15_TradeTrigerHelper::OnInstrumentFinish()
{
	E15_ServiceCmd cmd;
	cmd.cmd = TradeServerMsg_InsFinish;
	modules->server->SelfCall(0,&cmd,(E15_Object*)0,0);
}

void NotifyJson(const char * json,int len);

void E15_TradeTrigerHelper::OnUserInit(E15_TradeUser * user,const char * ini)
{
	if( user->data->cb )
		return ;

	E15_TradeUserCallback * cb = new E15_TradeUserCallback;
	user->data->cb = cb;
	cb->user = user;

	if( modules->strategy )
	{
		cb->strategy_triger = new E15_StrategyOrderHelper(cb->user,modules);

		StrategyPluginCreateInfo info = {0};
		info.NotifyJson = NotifyJson;
		info.script_glue_by_suffix = 0;

		info.strategy_info = &cb->strategy_info;
		info.triger = cb->strategy_triger;

		cb->plugin = modules->strategy->CreatePlugin( &info);

		cb->user->data->limit->SetStrategy(modules->strategy_id, &cb->strategy_info);
	}

	E15_ServiceCmd cmd;
	cmd.cmd = TradeServerMsg_UserInit;
	modules->server->SelfCall(0, &cmd, cb, 0);
}

void E15_TradeTrigerHelper::OnUserUnInit(E15_TradeUser * user)
{
	if( !user->data->cb )
		return ;
	E15_ServiceCmd cmd;
	cmd.cmd = TradeServerMsg_UserUnInit;
	modules->server->SelfCall(0, &cmd, user->data->cb, 0);
}

void E15_TradeTrigerHelper::OnTradeLoginOk(E15_TradeUser * user,unsigned int trading_day)
{
	if(  trading_day > modules->trading_day )
		modules->trading_day = trading_day;

	E15_ServiceCmd cmd;
	cmd.cmd = TradeServerMsg_UserLoginOk;
	modules->server->SelfCall(0, &cmd, user->data->cb, 0);
	//m_modules->users->each( build_user_list,m_modules ,0,0);

	E15_Debug::PrintfNT(0,"[%u] %s OnTradeLoginOk\n",trading_day,user->data->info->username);

}

void E15_TradeTrigerHelper::OnQuoteLoginOk(E15_TradeUser * user,unsigned int trading_day)
{
	E15_Debug::PrintfNT(0,"[%u] %s OnQuoteLoginOk\n",trading_day,user->data->info->username);
}

void E15_TradeTrigerHelper::OnTradeDisConnect(E15_TradeUser * user,unsigned int trading_day)
{
	E15_ServiceCmd cmd;
	cmd.cmd = TradeServerMsg_UserOffline;
	modules->server->SelfCall(0, &cmd, user->data->cb, 0);
	E15_Debug::PrintfNT(0,"[%u] %s OnTradeDisConnect\n",trading_day,user->data->info->username);
}

void E15_TradeTrigerHelper::OnQuoteDisConnect(E15_TradeUser * user,unsigned int trading_day)
{
	E15_Debug::PrintfNT(0,"[%u] %s OnQuoteDisConnect\n",trading_day,user->data->info->username);
}


int  E15_TradeTrigerHelper::OnSettlementConfirm(E15_TradeUser * user,const char * info) //结算信息确认(为将来软件的合规使用)
{
	E15_Debug::Printf(0,"%s 账单信息\n[%s]\n",user->data->info->username,info);
	user->ConfirmSettlement(1);
	return 1;
}

void E15_TradeTrigerHelper::OnDepth(E15_QIF_Instrument * ins,E15_QIF_DepthData * depth,E15_QIF_DepthData * old)
{
	DepthEvt * e = new DepthEvt;
	e->ins = ins;
	e->depth = Create_E15_QIF_DepthData(ins->nick_id);
	e->depth->Copy(depth);

	modules->server->SelfCall(0, &cmd_depth, e, 1);
}

//获取用户列表时返回
void E15_TradeTrigerHelper::OnUserInfo(E15_TradeUser * user)
{

}
//获取用户持仓时返回
void E15_TradeTrigerHelper::OnPosition(E15_TradeUser * user,E15_QIF_Instrument * ins,TradePosition * pos)
{

}

void E15_TradeTrigerHelper::OnDominant(E15_TradeUser * user,E15_QIF_Instrument * ins)
{

}

void E15_TradeTrigerHelper::OnMoneyRate(E15_TradeUser * user,E15_QIF_Instrument * ins)
{
	//保证金，手续费率查询结果
}

//由于交易行为产生的异步事件
//开盘信号
void E15_TradeTrigerHelper::OnOpenQuotation(E15_TradeUser * user,ExchangeTimeStamp * sync_time)
{
	E15_Debug::PrintfNT(0,"[%u:%u] %s@%s 开盘,本地时间差=%ld\n",sync_time->TradingDay,sync_time->timeStamp,user->data->info->username,sync_time->exchange,sync_time->diff);
}
//收盘信号
void E15_TradeTrigerHelper::OnCloseQuotation(E15_TradeUser * user,ExchangeTimeStamp * sync_time)
{
	E15_Debug::PrintfNT(0,"[%u:%u] %s@%s  收盘,本地时间差=%ld\n",sync_time->TradingDay,sync_time->timeStamp,user->data->info->username,sync_time->exchange,sync_time->diff);
}
//交易所时间信息
void E15_TradeTrigerHelper::OnExchangeTime(E15_TradeUser * user,ExchangeTimeStamp * sync_time )
{
	//交易所时间同步,diff是本地时间与交易所时间差,ms
	E15_Debug::PrintfNT(0,"[%u:%u] %s@%s  时间差%ldms\n",sync_time->TradingDay,sync_time->timeStamp,user->data->info->username,sync_time->exchange,sync_time->diff);
}

//同步定时器
void E15_TradeTrigerHelper::OnSyncTimer(E15_TradeUser * user,ExchangeTimeStamp * sync_time)
{
	E15_Debug::PrintfNT(0,"[%u:%u] %s@%s  时间差%ldms\n",sync_time->TradingDay,sync_time->timeStamp,user->data->info->username,sync_time->exchange,sync_time->diff);
}

//由交易系统回调(成交回报)
void E15_TradeTrigerHelper::OnOpenTrade(E15_TradeUser * user,E15_QIF_Instrument * ins,TradePosition * position,int direct,long long price,int Trade_Volume,TradeTaskCallback * cb)
{
	if( direct > 0 )
		E15_Debug::Printf(0,"%s 开多仓成交 %s %lld/%d 剩余仓位--昨[%d:%d]今[%d:%d]\n",
			user->data->info->username,ins->nick_id,price,Trade_Volume,
			position->pre.volume_buy,position->pre.volume_sell,
			position->today.volume_buy,position->today.volume_sell);
	else
		E15_Debug::Printf(0,"%s 开空仓成交 %s %lld/%d 剩余仓位--昨[%d:%d]今[%d:%d]\n",
			user->data->info->username,ins->nick_id,price,Trade_Volume,
			position->pre.volume_buy,position->pre.volume_sell,
			position->today.volume_buy,position->today.volume_sell);
}
//当开平仓结束后，系统自动释放任务
void E15_TradeTrigerHelper::OnCloseTrade(E15_TradeUser * user,E15_QIF_Instrument * ins,TradePosition * position,int direct,long long price,int Trade_Volume,TradeTaskCallback * cb)
{
	if( direct < 0 )
		E15_Debug::Printf(0,"%s 平多仓成交 %s %lld/%d,该合约当日平盈=%lld,剩余仓位 昨[%d:%d]今[%d:%d]\n",
			user->data->info->username,ins->nick_id,price,Trade_Volume,
			position->profit.buy + position->profit.sell,
			position->pre.volume_buy,position->pre.volume_sell,
			position->today.volume_buy,position->today.volume_sell);
	else
		E15_Debug::Printf(0,"%s 平空仓成交 %s %lld/%d,该合约当日平盈=%lld,剩余仓位 昨[%d:%d]今[%d:%d]\n",
			user->data->info->username,ins->nick_id,price,Trade_Volume,
			position->profit.buy + position->profit.sell,
			position->pre.volume_buy,position->pre.volume_sell,
			position->today.volume_buy,position->today.volume_sell);
}


void E15_TradeTrigerHelper::OnCancel(E15_TradeUser * user,E15_QIF_Instrument * ins,TradeTaskCallback * cb)
{

}


void E15_TradeTrigerHelper::RspQryPisition(E15_TradeUser * user,E15_QIF_Instrument * ins,TradePosition * pos)
{
	if( !ins )
	{
		E15_Debug::PrintfNT(0,"\n用户 %s 当前权益=%.2f ,平仓盈亏=%.2f 持仓盈亏= (逐笔=%.2f,逐日=%.2f) ,可用资金=%.2f,保证金=%.2f\n",
				user->data->info->username,
				user->data->info->money ,
				user->data->info->profit,
				user->data->info->PosProfit.total,
				user->data->info->PosProfit.settlement ,
				user->data->info->money - user->data->info->Margin - user->data->info->FrozenMoney, user->data->info->Margin);
		return ;
	}
	E15_String price_str;
	price_str.FormatPrice(ins->depth->base.nPrice, ins->info->product->magnification, ins->info->product->rounded);

	E15_String buy_price_str = "0";
	E15_String sell_price_str = "0";

	E15_String profit_buy = "0";
	E15_String profit_sell = "0";

	if( pos->pre.volume_buy != 0 ||  pos->pre.volume_sell != 0 )
	{
		if( pos->pre.volume_buy > 0 )
		{
			buy_price_str.FormatPrice(pos->pre.buy_price, ins->info->product->magnification, ins->info->product->rounded);
			profit_buy.FormatPrice((ins->depth->base.nPrice - pos->pre.buy_price)*pos->pre.volume_buy*ins->info->product->Multiple, ins->info->product->magnification, ins->info->product->rounded);
		}
		if( pos->pre.volume_sell > 0 )
		{
			sell_price_str.FormatPrice(pos->pre.sell_price, ins->info->product->magnification, ins->info->product->rounded);
			profit_sell.FormatPrice((pos->pre.sell_price - ins->depth->base.nPrice )*pos->pre.volume_sell*ins->info->product->Multiple, ins->info->product->magnification, ins->info->product->rounded);
		}

		E15_Debug::PrintfNT(0,"%s 当前价：%s [昨仓] 多仓([%s/%u],浮动盈亏=%s),空仓([%s/%u],浮动盈亏=%s) \n",
			ins->nick_id, price_str.c_str() ,
			buy_price_str.c_str(),pos->pre.volume_buy,profit_buy.c_str(),
			sell_price_str.c_str(),pos->pre.volume_sell,profit_sell.c_str());
	}
	if( pos->today.volume_buy != 0 ||  pos->today.volume_sell != 0 )
	{
		if( pos->today.volume_buy > 0 )
		{
			buy_price_str.FormatPrice(pos->today.buy_price, ins->info->product->magnification, ins->info->product->rounded);
			profit_buy.FormatPrice((ins->depth->base.nPrice - pos->today.buy_price)*pos->today.volume_buy*ins->info->product->Multiple, ins->info->product->magnification, ins->info->product->rounded);
		}
		if( pos->today.volume_sell > 0 )
		{
			sell_price_str.FormatPrice(pos->today.sell_price, ins->info->product->magnification, ins->info->product->rounded);
			profit_sell.FormatPrice((pos->today.sell_price - ins->depth->base.nPrice )*pos->today.volume_sell*ins->info->product->Multiple, ins->info->product->magnification, ins->info->product->rounded);
		}

		E15_Debug::PrintfNT(0,"%s 当前价：%s [今仓] 多仓([%s/%u],浮动盈亏=%s),空仓([%s/%u],浮动盈亏=%s) \n",
			ins->nick_id,price_str.c_str() ,
			buy_price_str.c_str(),pos->today.volume_buy,profit_buy.c_str(),
			sell_price_str.c_str(),pos->today.volume_sell,profit_sell.c_str());
	}
}

void * E15_TradeTrigerHelper::OnTaskBegin(E15_TradeUser * user,E15_QIF_Instrument * ins ,TradeTaskCallback * cb)
{
	if( cb->obj )
		return cb->obj;

	TS_TaskItem * ti = new TS_TaskItem;
	cb->obj = ti;

	ti->user = user;
	ti->ins = ins;
	ti->uuid = *cb->uuid;
	ti->Task_Volume = cb->pos->Task_Volume;

	ti->Volume_Closed = cb->pos->Volume_Closed;
	ti->Volume_Closing = cb->pos->Volume_Closing;
	ti->Volume_Opened = cb->pos->Volume_Opened;
	ti->order_price = cb->open_price;

	ti->open_complete = cb->pos->open_complete;
	ti->Direct = cb->pos->Direct;
	ti->task_open_price = cb->pos->task_open_price;
	ti->task_close_price = cb->pos->task_close_price;
	ti->uuid_fmt = cb->uuid_fmt;
	E15_String str_open;
	E15_String str_close;
	str_open.FormatPrice(cb->pos->task_open_price, ins->info->product->magnification, ins->info->product->rounded);
	str_close.FormatPrice(cb->pos->task_close_price, ins->info->product->magnification, ins->info->product->rounded);

	const char * pn = "多仓";
	if( cb->pos->Direct < 0 )
		pn = "空仓";

	ti->display.Sprintf("Task::%6s [%s] %s [%u:%s]/[%u:%s]",
		ins->nick_id,cb->uuid_fmt,pn,
		cb->pos->Volume_Opened,str_open.c_str(),
		cb->pos->Volume_Closed,str_close.c_str() );

	cmd_task.status = 1;
	//还需要放入队列
	modules->server->SelfCall(0, &cmd_task, ti, 0);
	return ti;
}

void E15_TradeTrigerHelper::OnOpenFinish(E15_TradeUser * user,E15_QIF_Instrument * ins ,TradeTaskCallback * cb)
{
	if (!cb )
		return ;
	E15_Debug::Printf(0, "%s %s OnOpenFinish vol=%d \n",user->data->info->username,ins->nick_id,cb->pos->Volume_Opened);

	if( !cb->obj )
		return ;

	TS_TaskItem * ti = (TS_TaskItem * )cb->obj;
	if( !ti )
		return ;
	ti->Volume_Opened = cb->pos->Volume_Opened;
	ti->open_complete = cb->pos->open_complete;
	ti->task_open_price = cb->pos->task_open_price;

	E15_String str_open;
	E15_String str_close;
	str_open.FormatPrice(cb->pos->task_open_price, ins->info->product->magnification, ins->info->product->rounded);
	str_close.FormatPrice(cb->pos->task_close_price, ins->info->product->magnification, ins->info->product->rounded);

	const char * pn = "多仓";
	if( cb->pos->Direct < 0 )
		pn = "空仓";

	ti->display.Sprintf("Task::%6s [%s] %s [%u:%s]/[%u:%s]",
		ins->nick_id,cb->uuid_fmt,pn,
		cb->pos->Volume_Opened,str_open.c_str(),
		cb->pos->Volume_Closed,str_close.c_str() );

	E15_Debug::Printf(0,"%s\n",ti->display.c_str() );
	cmd_task.status = 0;
	//还需要放入队列
	modules->server->SelfCall(0, &cmd_task, ti, 0);
}

void E15_TradeTrigerHelper::OnOpenFailed(E15_TradeUser * user,E15_QIF_Instrument * ins ,TradeTaskCallback * cb,const char * errmsg)
{
	const char * dir = "多";

	if( cb->pos->Direct < 0 )
		dir = "空";
	E15_Debug::Printf(0,"%s %s 开%s仓(vol=%d)失败 %s\n",user->data->info->username,ins->nick_id,dir,cb->pos->Task_Volume,errmsg);

	if( !cb )
		return ;
	if( !cb->obj )
		return ;
	TS_TaskItem * ti = (TS_TaskItem * )cb->obj;

	cmd_task.status = -1;
	//还需要放入队列
	modules->server->SelfCall(0, &cmd_task, ti, 1);
}

void E15_TradeTrigerHelper::OnCloseFailed(E15_TradeUser * user,E15_QIF_Instrument * ins ,TradeTaskCallback * cb,const char * errmsg)
{
	const char * dir = "多";

	if( cb->pos->Direct < 0 )
		dir = "空";
	E15_Debug::Printf(0,"%s %s 平%s仓(vol=%d)失败 %s\n",user->data->info->username,ins->nick_id,dir,cb->pos->Task_Volume,errmsg);

	if( !cb )
		return ;
	if( !cb->obj )
		return ;
	TS_TaskItem * ti = (TS_TaskItem * )cb->obj;
	cmd_task.status = -1;
	//还需要放入队列
	modules->server->SelfCall(0, &cmd_task, ti, 1);
}
//当开平仓结束后，系统自动释放任务
void E15_TradeTrigerHelper::OnTaskFinish(E15_TradeUser * user,E15_QIF_Instrument * ins ,TradeTaskCallback * cb)
{
	//删除对象
	long long profit = 0;
	if( cb->direct > 0 )
	{
		profit = cb->pos->task_close_price - cb->pos->task_open_price ;
	}
	else
	{
		profit = cb->pos->task_open_price - cb->pos->task_close_price ;
	}

	profit = profit*ins->info->product->Multiple*cb->pos->Volume_Closed / ins->info->product->magnification;

	E15_Debug::Printf(0,"%s 任务完结 %s[%u:%u/%d/%03d/%d]@[%u:%09u] profit = %lld\n",
			user->data->info->username,
			ins->nick_id,cb->uuid->strategy,cb->uuid->subpolicy,cb->uuid->level,cb->uuid->seq,cb->uuid->overweight,
			cb->uuid->date,cb->uuid->time,profit );

	if( !cb->obj )
		return ;
	TS_TaskItem * ti = (TS_TaskItem * )cb->obj;
	cmd_task.status = -1;
	//还需要放入队列
	modules->server->SelfCall(0, &cmd_task, ti, 1);
}

void * E15_TradeTrigerHelper::OnOrderBegin(E15_TradeUser * user,E15_QIF_Instrument * ins,const E15_TIF_OrderData * order,TradeUUID2 * uuid)
{
	if( order->callback )
		return order->callback;

	TS_OrderItem * oi = new TS_OrderItem;
	oi->ins = ins;
	oi->user = user;
	if( uuid )
		oi->uuid = *uuid;

	oi->open_close = order->open_close;
	oi->dir = order->Direction;
	E15_String ss;
	if( order->Direction > 0  )
		ss.Strcpy("买");
	else
		ss.Strcpy("卖");
	if( order->open_close > 0 )
		ss.Strcat("开");
	else
		ss.Strcat("平");

	oi->sid[0] = order->sid[0];
	oi->sid[1] = order->sid[1];
	oi->sid[2] = order->sid[2];

	oi->price = order->price;
	oi->price_str.FormatPrice(oi->price, ins->info->product->magnification, ins->info->product->rounded);

	E15_String * sysid = ((E15_TIF_OrderData *)order)->OrderSysID();

	oi->OrderSysID.Memcpy(sysid->c_str(),sysid->Length() );
	oi->VolumeTotalOriginal = order->VolumeTotalOriginal;
	oi->VolumeTraded = order->VolumeTraded;

	oi->order_day = order->order_day;
	oi->order_time = order->order_time;

	oi->display.Sprintf("[%u:%u] Order:: %s %s %s/%d Id=[%u:%u:%u][%s]",
			oi->order_day,oi->order_time,
			oi->ins->nick_id,
			ss.c_str(),
			oi->price_str.c_str(),
			oi->VolumeTotalOriginal,
			oi->FrontID,oi->SessionID,oi->OrderRef,
			sysid->c_str() );

	cmd_order.status = 1;
	//还需要放入队列
	modules->server->SelfCall(0, &cmd_order, oi, 0);
	return oi;
}

void E15_TradeTrigerHelper::OnOrderStatus(E15_TradeUser * user,E15_QIF_Instrument * ins,const E15_TIF_OrderData * order)
{
	TS_OrderItem * oi = (TS_OrderItem *)order->callback;
	if( !oi )
		return ;
	if( oi->OrderSysID.Length() == 0 )
	{
		E15_String * sysid = ((E15_TIF_OrderData *)order)->OrderSysID();
		oi->OrderSysID.Memcpy(sysid->c_str(),sysid->Length() );
	}
	if( oi->price != order->price )
	{
		E15_String ss;
		if( order->Direction > 0  )
			ss.Strcpy("买");
		else
			ss.Strcpy("卖");
		if( order->open_close > 0 )
			ss.Strcat("开");
		else
			ss.Strcat("平");
		E15_String * sysid = ((E15_TIF_OrderData *)order)->OrderSysID();

		oi->display.Sprintf("[%u:%u] Order::%s %s %s/%d Id=[%u:%u:%u][%s]",
				oi->order_day,oi->order_time,
				oi->ins->nick_id,
				ss.c_str(),
				oi->price_str.c_str(),
				oi->VolumeTotalOriginal,
				oi->FrontID,oi->SessionID,oi->OrderRef,
				sysid->c_str() );
	}
	oi->VolumeTotalOriginal = order->VolumeTotalOriginal;
	oi->VolumeTraded = order->VolumeTraded;
}

void E15_TradeTrigerHelper::OnOrderFinish(E15_TradeUser * user,E15_QIF_Instrument * ins,const E15_TIF_OrderData * order)
{
	TS_OrderItem * oi = (TS_OrderItem *)order->callback;
	if( !oi )
		return ;
	oi->is_cancel = order->is_cancel;
	cmd_order.status = 0;
	oi->VolumeTraded = order->VolumeTraded;
	//还需要放入队列
	modules->server->SelfCall(0, &cmd_order, oi, 1);
}

void * E15_TradeTrigerHelper::OnPositionChange(E15_TradeUser * user,E15_QIF_Instrument * ins,const TradePosition * position)
{
	E15_ServiceCmd cmd;
	cmd.status = 0;
	cmd.cmd = TradeServerMsg_PositionChange;
	TS_PositionItem * item = (TS_PositionItem*)position->callback;
	if( !item )
	{
		cmd.status = 1;
		item = new TS_PositionItem;
		item->ins = ins;
		item->user = user;
		item->info = user->GetInstrumentInfo(ins->nick_id);
	}
	int vol = position->volume.buy + position->volume.sell;
	if( item->vol == 0 && vol > 0)
		cmd.status = 1;

	item->vol = vol;

	item->pre.buy_price = position->pre.buy_price;
	item->pre.volume_buy = position->pre.volume_buy;
	item->pre.sell_price = position->pre.sell_price;
	item->pre.volume_sell = position->pre.volume_sell;

	item->today.buy_price = position->today.buy_price;
	item->today.volume_buy = position->today.volume_buy;
	item->today.sell_price = position->today.sell_price;
	item->today.volume_sell = position->today.volume_sell;


	modules->server->SelfCall(0, &cmd, item, 0);
	return item;
}

void E15_TradeTrigerHelper::OnInitOk(E15_TradeUser * user,unsigned int trading_day) //所有查询工作完毕，可以开始正常工作
{
	E15_ServiceCmd cmd;
	cmd.cmd = TradeServerMsg_UserReady;
	cmd.status = trading_day;
	modules->server->SelfCall(0, &cmd, (E15_Object *)user, 0);
}

void E15_TradeTrigerHelper::Printf(int level,const char * fmt,...)
{
	va_list ap;
	va_start(ap,fmt);
	E15_Debug::PrintfV(0, fmt, ap);
	va_end(ap);
}
