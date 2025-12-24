#include "E15_debug.h"

#include "trade_server_msg.h"

#include "E15_strategy_module.h"

#include "stock_msg.h"

#include "trade_inf.h"
#include "callback_obj.h"

#include "strategy_inf.h"
#include "trade_plugin.h"

#include "stock_modules.h"

#include "trade_limit.h"


E15_TradeTrigerPlugin::E15_TradeTrigerPlugin(E15_StockModuleBundle * m)
:E15_TradeTrigerHelper(m)
{

}

E15_TradeTrigerPlugin::~E15_TradeTrigerPlugin()
{

}


void E15_TradeTrigerPlugin::OnDepth(E15_QIF_Instrument * ins,E15_QIF_DepthData * depth,E15_QIF_DepthData * old)
{
	E15_TradeTrigerHelper::OnDepth(ins,depth,old);

	if( !ins->user_obj->is_need )
		return ;
	if( modules->dia  && ins->user_obj->dia.bundle)
	{
		E15_String * s = new E15_String ;
		depth->Dump(s);
		modules->dia->OnTick(ins->user_obj->dia.bundle,s,0);
		return ;
	}
	//所有用户触发

	modules->strategy->doTick(ins->user_obj->bundle,ins->user_obj->bundle_cnt,depth);
}


//由于交易行为产生的异步事件,需要考虑线程同步问题
void E15_TradeTrigerPlugin::OnTradeLoginOk(E15_TradeUser * user,unsigned int trading_day)
{
	E15_TradeTrigerHelper::OnTradeLoginOk(user,trading_day);
	user->data->cb->plugin->OnLoginOk(user, trading_day);
}
//开盘信号
void E15_TradeTrigerPlugin::OnOpenQuotation(E15_TradeUser * user,ExchangeTimeStamp * sync_time)
{
	user->data->cb->plugin->OnOpenQuotation(user,sync_time);
	E15_TradeTrigerHelper::OnOpenQuotation(user,sync_time);
}
//收盘信号
void E15_TradeTrigerPlugin::OnCloseQuotation(E15_TradeUser * user,ExchangeTimeStamp * sync_time)
{
	user->data->cb->plugin->OnCloseQuotation(user,sync_time);
	E15_TradeTrigerHelper::OnCloseQuotation(user,sync_time);
}
//交易所时间信息
void E15_TradeTrigerPlugin::OnExchangeTime(E15_TradeUser * user,ExchangeTimeStamp * sync_time )
{
	user->data->cb->plugin->OnExchangeTime(user,sync_time);
	E15_TradeTrigerHelper::OnExchangeTime(user,sync_time);
}

//同步定时器
void E15_TradeTrigerPlugin::OnSyncTimer(E15_TradeUser * user,ExchangeTimeStamp * sync_time)
{
	user->data->cb->plugin->OnSyncTimer(user,sync_time);
}

//高速交易驱动
void E15_TradeTrigerPlugin::OnHighSpeedDriver(E15_TradeUser * user,ExchangeTimeStamp * sync_time)
{
	user->data->cb->plugin->OnHighSpeedDriver(user,sync_time);
}

void E15_TradeTrigerPlugin::OnOpenFailed(E15_TradeUser * user,E15_QIF_Instrument * ins ,TradeTaskCallback * cb,const char * errmsg)
{
	E15_Debug::Printf(0,"%s 开仓失败 %s[%u:%u/%d/%03d/%d]@[%u:%09u]\n",
			user->data->info->username,
			ins->nick_id,cb->uuid->strategy,cb->uuid->subpolicy,cb->uuid->level,cb->uuid->seq,cb->uuid->overweight,
			cb->uuid->date,cb->uuid->time);

	if( ins->user_obj->strategy[user->data->info->index] )
	{
		user->data->cb->plugin->OnOpenFailed(user, ins->user_obj->strategy[user->data->info->index]->bundle, cb);
		user->data->cb->plugin->OnTaskFinish(user, ins->user_obj->strategy[user->data->info->index]->bundle, cb);		
	}
	E15_TradeTrigerHelper::OnTaskFinish(user,ins,cb);
}

void E15_TradeTrigerPlugin::OnCloseFailed(E15_TradeUser * user,E15_QIF_Instrument * ins ,TradeTaskCallback * cb,const char * errmsg)
{

}
//由交易系统回调(成交回报)
void E15_TradeTrigerPlugin::OnOpenTrade(E15_TradeUser * user,E15_QIF_Instrument * ins,TradePosition * position,int direct,long long price,int Trade_Volume, TradeTaskCallback * cb)
{
	do
	{
		if( ins->user_obj->strategy[user->data->info->index] )
			user->data->cb->plugin->OnOpenTrade(user, ins->user_obj->strategy[user->data->info->index]->bundle,position, price,Trade_Volume,cb);

		if( !cb->obj )
			break;
		TS_TaskItem * ti = (TS_TaskItem * )cb->obj;
		E15_String str_open;
		E15_String str_close;
		ti->task_open_price = cb->pos->task_open_price;
		ti->task_close_price = cb->pos->task_close_price;

		str_open.FormatPrice(cb->pos->task_open_price, ins->info->product->magnification, ins->info->product->rounded);
		str_close.FormatPrice(cb->pos->task_close_price, ins->info->product->magnification, ins->info->product->rounded);

		const char * pn = "多仓";
		if( cb->pos->Direct < 0 )
			pn = "空仓";

		ti->display.Sprintf("%6s [%s] %s [%u:%s]/[%u:%s]",
			ins->nick_id,cb->uuid_fmt,pn,
			cb->pos->Volume_Opened,str_open.c_str(),
			cb->pos->Volume_Closed,str_close.c_str() );

		E15_Debug::Printf(0,"%s %s\n",user->data->info->username,ti->display.c_str() );
		return ;
	}while(0);
	E15_TradeTrigerHelper::OnOpenTrade(user,ins,position,direct,price,Trade_Volume,cb);

	if( user->data->cb->followed < 1 )
		return ;
	//该用户被跟单
}


void E15_TradeTrigerPlugin::OnCloseTrade(E15_TradeUser * user,E15_QIF_Instrument * ins,TradePosition * position,int direct,long long price,int Trade_Volume, TradeTaskCallback * cb)
{
	do
	{
		if( ins->user_obj->strategy[user->data->info->index] )
			user->data->cb->plugin->OnCloseTrade(user, ins->user_obj->strategy[user->data->info->index]->bundle,position, price,Trade_Volume,cb);
		if( !cb->obj )
			break ;
		TS_TaskItem * ti = (TS_TaskItem * )cb->obj;
		E15_String str_open;
		E15_String str_close;
		ti->task_open_price = cb->pos->task_open_price;
		ti->task_close_price = cb->pos->task_close_price;
		str_open.FormatPrice(cb->pos->task_open_price, ins->info->product->magnification, ins->info->product->rounded);
		str_close.FormatPrice(cb->pos->task_close_price, ins->info->product->magnification, ins->info->product->rounded);

		const char * pn = "开多仓";
		if( cb->pos->Direct < 0 )
			pn = "开空仓";

		ti->display.Sprintf("%6s [%s] %s [%u:%s]/[%u:%s]",
			ins->nick_id,cb->uuid_fmt,pn,
			cb->pos->Volume_Opened,str_open.c_str(),
			cb->pos->Volume_Closed,str_close.c_str() );

		E15_Debug::Printf(0,"%s %s\n",user->data->info->username,ti->display.c_str() );
		return ;
	}while(0);
	E15_TradeTrigerHelper::OnCloseTrade(user,ins,position,direct,price,Trade_Volume,cb);
}

void E15_TradeTrigerPlugin::OnOpenFinish(E15_TradeUser * user,E15_QIF_Instrument * ins,TradeTaskCallback * cb)
{
	E15_TradeTrigerHelper::OnOpenFinish(user,ins,cb);
	if( !cb )
		return ;

	if( ins->user_obj->strategy[user->data->info->index] )
		user->data->cb->plugin->OnOpenFinish(user, ins->user_obj->strategy[user->data->info->index]->bundle,cb);

	E15_Debug::Printf(0,"%s 开仓完成 %s[%u:%u/%d/%03d/%d]@[%u:%09u]\n",
			user->data->info->username,
			ins->nick_id,cb->uuid->strategy,cb->uuid->subpolicy,cb->uuid->level,cb->uuid->seq,cb->uuid->overweight,
			cb->uuid->date,cb->uuid->time);
}
//当开平仓结束后，系统自动释放任务
void E15_TradeTrigerPlugin::OnTaskFinish(E15_TradeUser * user,E15_QIF_Instrument * ins, TradeTaskCallback * cb)
{
	if(ins->user_obj->strategy[user->data->info->index] )
		user->data->cb->plugin->OnTaskFinish(user, ins->user_obj->strategy[user->data->info->index]->bundle,cb);

	E15_TradeTrigerHelper::OnTaskFinish(user,ins,cb);
}

void E15_TradeTrigerPlugin::OnCancel(E15_TradeUser * user,E15_QIF_Instrument * ins , TradeTaskCallback * cb )
{
	if( ins->user_obj->strategy[user->data->info->index] )
		user->data->cb->plugin->OnCancel(user, ins->user_obj->strategy[user->data->info->index]->bundle,cb);

	E15_Debug::Printf(0,"%s 撤单完成 %s[%u:%u/%d/%03d/%d]@[%u:%09u]\n",
			user->data->info->username,
			ins->nick_id,cb->uuid->strategy,cb->uuid->subpolicy,cb->uuid->level,cb->uuid->seq,cb->uuid->overweight,cb->uuid->date,cb->uuid->time);
}

void E15_TradeTrigerPlugin::OnInitOk(E15_TradeUser * user,unsigned int trading_day)
{
	E15_TradeTrigerHelper::OnInitOk(user,trading_day);
	user->data->cb->plugin->OnUserReady(user,trading_day);
}
