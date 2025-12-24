#include <string.h>
#include "E15_debug.h"

#include "E15_server.h"
#include "stock_msg.h"

#include "strategy_inf.h"
#include "E15_trade.h"
#include "trade_limit.h"
#include "callback_obj.h"
#include "modules_msg.h"

E15_StrategyOrderHelper::E15_StrategyOrderHelper(E15_StockModuleBundle * m)
{
	modules = m;
}

E15_StrategyOrderHelper::~E15_StrategyOrderHelper()
{

}

E15_Id insert_pos_info(E15_QIF_Instrument * ins,const TradeUUID2	*uuid,const E15_StrategySignal * info,DiaType * dt);
void update_pos_info(E15_QIF_Instrument * ins,E15_Id *rid,const TradeUUID2	*uuid,const E15_StrategySignal * info,DiaType * dt);

E15_Id E15_StrategyOrderHelper::OpenTask(E15_StrategyBundle * bundle,const TradeUUID2	*uuid,const E15_StrategySignal * info,DiaType * dt ,E15_StrategyTradeItem * pos)
{
	do
	{
		if( !dt )
			break;
	
		DiaTradeItem * ti = new DiaTradeItem;
		ti->info.direct = info->Direct;
		ti->info.volume = info->volume;
		ti->info.price = info->strategy_price;
		ti->info.open_close = 1;
		ti->info.datetime.uuid = info->tick_seq.uuid;
		if( dt->alias )
			ti->info.dia_type = dt->alias->type_index;
		else
			ti->info.dia_type = dt->type_index;

		ti->info.dia_seq.uuid = info->dia_seq.uuid;
		ti->info.taskId = *uuid;

		modules->draw->OnTrade(bundle->ins->user_obj->dia_ins,ti);
	} while (0);

	return insert_pos_info(bundle->ins->user_obj->dia_ins,uuid,info,dt);
}

int E15_StrategyOrderHelper::CloseTask(E15_StrategyBundle * bundle,E15_Id * handler_id,const TradeUUID2	*uuid,const E15_StrategySignal * info,DiaType * dt ,E15_StrategyTradeItem * pos )
{
	if( dt )
	{
		DiaTradeItem * ti = new DiaTradeItem;
		ti->info.direct = info->Direct;
		ti->info.volume = info->volume;
		ti->info.price = info->strategy_price;
		ti->info.open_close = 0;
		ti->info.datetime.uuid = info->tick_seq.uuid;
		if( dt->alias )
			ti->info.dia_type = dt->type_index;
		else
			ti->info.dia_type = dt->alias->type_index;

		ti->info.dia_seq.uuid = info->dia_seq.uuid;
		ti->info.taskId = *uuid;

		modules->draw->OnTrade(bundle->ins->user_obj->dia_ins,ti);
	}		
	//req_id 主要用来对比是否有问题
	// user->CloseTask(bundle->ins,uuid,&pos->id);
	update_pos_info(bundle->ins->user_obj->dia_ins,handler_id,uuid,info,dt);
	return 0;
}

void  E15_StrategyOrderHelper::CancelOpen(E15_StrategyBundle * bundle,E15_Id * handler_id,const TradeUUID2*req_id,E15_StrategyTradeItem * pos)
{
	//req_id 主要用来对比是否有问题
//	user->CancelOpen(bundle->ins,req_id,&pos->id);
}

unsigned int E15_StrategyOrderHelper::Close(E15_StrategyBundle * bundle,E15_Id * open_id,const TradeUUID2 * uuid,long long order_price,int volume,int mode,E15_StrategyTradeItem * pos )
{
	//E15_QIF_Instrument * ins,const TradeUUID2 * uuid,long long order_price,int volume,int mode
	return 0;//user->Close(bundle->ins,uuid,order_price,volume,mode,&pos->id);
}

//撤销所有平仓挂单
void E15_StrategyOrderHelper::CancelClose(E15_StrategyBundle * bundle,E15_Id * open_id,const TradeUUID2 * uuid,E15_StrategyTradeItem * pos)
{
	//user->CancelClose(bundle->ins,uuid,&pos->id);
}

//更改挂单价格(撤单，重挂)
void E15_StrategyOrderHelper::ChangeOpenPrice(E15_StrategyBundle * bundle,E15_Id * open_id,const TradeUUID2 * uuid,long long order_price,E15_StrategyTradeItem * pos)
{
	//user->ChangeOpenPrice(bundle->ins,uuid,order_price,&pos->id);
}
//所有未平仓的部分都需要重新挂单(先撤，再挂)
void E15_StrategyOrderHelper::ChangeClosePrice(E15_StrategyBundle * bundle,E15_Id * open_id,const TradeUUID2 * uuid,long long order_price,E15_StrategyTradeItem * pos)
{
	//user->ChangeClosePrice(bundle->ins,uuid,order_price,&pos->id);
}

const char * E15_StrategyOrderHelper::GetIdentify()
{
	return "";//user->info->username;
}

void E15_StrategyOrderHelper::NeedChange(E15_StrategyModule * m,E15_StrategyBundle * bundle,int flag )
{

}

void E15_StrategyOrderHelper::Open(E15_StrategyBundle * bundle,long long order_price,int direct,int volume)	//对价开仓，不关心任务，无关联平仓，
{
	//user->Open(bundle->ins->nick_id,order_price,direct,volume,2);
}

void E15_StrategyOrderHelper::Close(E15_StrategyBundle * bundle,long long order_price,int direct,int volume)	//对价平仓，不关心任务
{
	//user->Close(bundle->ins->nick_id,order_price,direct,volume,2);
}

void E15_StrategyOrderHelper::Notify(E15_StrategyBundle * bundle,const char  * json,long json_len)	//插件向admin发送一些配置信息
{
	E15_Id id;
	id.h = 3;
	id.l = 0; //广播
	E15_ServerCmd cmd;
	cmd.cmd = Stock_Msg_PluginNotifyJson;
//	modules->server->Notify(&id, 0, &cmd, json, strlen(json),1);
}

void E15_StrategyOrderHelper::OnTestFinish(E15_StrategyBundle * bundle)
{
	E15_Debug::Printf(0,"Modules_Msg_Strategy_Finish \n");
	modules->dispatch->Push(0,0,Modules_Msg_Strategy_Finish,0,0,0);
}

void E15_StrategyOrderHelper::OnBusyStatus(E15_StrategyBundle * bundle,unsigned long qc)//> 4000，调用或者小于1000调用一次，用来控制速度
{
	modules->dispatch->Push(0,0,Modules_Msg_Strategy_BusyStatus,qc,0,0);
}

void E15_StrategyOrderHelper::MarkInfo(E15_StrategyBundle * bundle,DiaMarkInfo * info,const char  * json,long json_len)	//显示标记，可以是文字或者线、园、组合图形等
{
	E15_Value * v = new E15_Value;
	v->Json_decode(json,json_len);
	modules->draw->OnMarkInfo(bundle->ins->user_obj->dia_ins,info,v);
}

void E15_StrategyOrderHelper::MarkInfo(E15_StrategyBundle * bundle,DiaMarkInfo * info,E15_String * json)
{
	E15_Value * v = new E15_Value;
	v->Json_decode(json->c_str(),json->Length());
	modules->draw->OnMarkInfo(bundle->ins->user_obj->dia_ins,info,v);
}

void E15_StrategyOrderHelper::MarkInfo(E15_StrategyBundle * bundle,DiaMarkInfo * info,E15_Value * json) //mode:0删除，1新增，2：修改,record，是否需要记录
{
	E15_Value * v = new E15_Value;
	*v = *json;
	modules->draw->OnMarkInfo(bundle->ins->user_obj->dia_ins,info,v);
}
