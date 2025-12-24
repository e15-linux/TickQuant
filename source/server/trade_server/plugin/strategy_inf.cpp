#include <string.h>
#include "E15_debug.h"

#include "E15_server.h"
#include "stock_msg.h"

#include "strategy_inf.h"
#include "E15_trade.h"
#include "trade_limit.h"
#include "callback_obj.h"

E15_StrategyOrderHelper::E15_StrategyOrderHelper(E15_TradeUser * u,E15_StockModuleBundle * m)
{
	user = u;
	modules = m;
	vol_params.errmsg = 0;
}

E15_StrategyOrderHelper::~E15_StrategyOrderHelper()
{

}


E15_Id E15_StrategyOrderHelper::OpenTask(E15_StrategyBundle * bundle,const TradeUUID2	*uuid,const E15_StrategySignal * info,DiaType * dt ,E15_StrategyTradeItem * pos)
{
	int trade_vol =  info->volume;
	if( trade_vol > 0 )
		trade_vol = 1;
	// do
	// {
	// 	if( trade_vol > 0 )
	// 		break;

	// 	vol_params.instrument = bundle->ins->nick_id;
	// 	vol_params.product = bundle->ins->info->product->id;
	// 	vol_params.master_flag = bundle->ins->info->base->master_flag;

	// 	vol_params.direct = info->Direct;
	// 	vol_params.overweight = uuid->overweight;
	// 	vol_params.vol_ref = 0;

	// 	trade_vol = user->limit->GetTradeVolume(uuid->strategy,&vol_params);
	// 	if( trade_vol > 0 )
	// 		break;
	// 	return info->signal_id;
	// }while(0);

	user->OpenTask(bundle->ins,uuid,info->order_price,info->Direct,trade_vol,info->trade_mode,&pos->id);

	return info->signal_id;
}

int E15_StrategyOrderHelper::CloseTask(E15_StrategyBundle * bundle,E15_Id * handler_id,const TradeUUID2	*uuid,const E15_StrategySignal * info,DiaType * dt ,E15_StrategyTradeItem * pos )
{
	//req_id 主要用来对比是否有问题
	user->CloseTask(bundle->ins,uuid,&pos->id,info->order_price,info->volume,info->trade_mode);
	return 0;
}

void  E15_StrategyOrderHelper::CancelOpen(E15_StrategyBundle * bundle,E15_Id * handler_id,const TradeUUID2*req_id,E15_StrategyTradeItem * pos)
{
	//req_id 主要用来对比是否有问题
	if( pos )
		user->CancelOpen(bundle->ins,req_id,&pos->id);
	else
		user->CancelOpen(bundle->ins,req_id,0);
}

unsigned int E15_StrategyOrderHelper::Close(E15_StrategyBundle * bundle,E15_Id * open_id,const TradeUUID2 * uuid,long long order_price,int volume,int mode,E15_StrategyTradeItem * pos )
{
	//E15_QIF_Instrument * ins,const TradeUUID2 * uuid,long long order_price,int volume,int mode
	if( pos )
		return user->Close(bundle->ins,uuid,order_price,volume,mode,&pos->id);
	else
		return user->Close(bundle->ins,uuid,order_price,volume,mode,0);
}

//撤销所有平仓挂单
void E15_StrategyOrderHelper::CancelClose(E15_StrategyBundle * bundle,E15_Id * open_id,const TradeUUID2 * uuid,E15_StrategyTradeItem * pos)
{
	if( pos )
		user->CancelClose(bundle->ins,uuid,&pos->id);
	else
		user->CancelClose(bundle->ins,uuid,0);
}

//更改挂单价格(撤单，重挂)
void E15_StrategyOrderHelper::ChangeOpenPrice(E15_StrategyBundle * bundle,E15_Id * open_id,const TradeUUID2 * uuid,long long order_price,E15_StrategyTradeItem * pos)
{
	if( pos )
		user->ChangeOpenPrice(bundle->ins,uuid,order_price,&pos->id);
	else
		user->ChangeOpenPrice(bundle->ins,uuid,order_price,0);
}
//所有未平仓的部分都需要重新挂单(先撤，再挂)
void E15_StrategyOrderHelper::ChangeClosePrice(E15_StrategyBundle * bundle,E15_Id * open_id,const TradeUUID2 * uuid,long long order_price,E15_StrategyTradeItem * pos)
{
	if( pos )
		user->ChangeClosePrice(bundle->ins,uuid,order_price,&pos->id);
	else
		user->ChangeClosePrice(bundle->ins,uuid,order_price,0);
}

const char * E15_StrategyOrderHelper::GetIdentify()
{
	return user->data->info->username;
}

void E15_StrategyOrderHelper::NeedChange(E15_StrategyModule * m,E15_StrategyBundle * bundle,int flag )
{
	InstrumentUserInfo * iu = (InstrumentUserInfo *)bundle->triger_cbdata ;

	if( flag )
		iu->is_need = 1;
	else
		iu->is_need = m->IsNeed(iu->bundle, iu->bundle_cnt);

	E15_Debug::Printf(0, "%s 的行情 需求 =%d\n",bundle->ins->nick_id,iu->is_need);
}

void E15_StrategyOrderHelper::Open(E15_StrategyBundle * bundle,long long order_price,int direct,int volume)	//对价开仓，不关心任务，无关联平仓，
{
	user->Open(bundle->ins->nick_id,order_price,direct,volume,2);
}

void E15_StrategyOrderHelper::Close(E15_StrategyBundle * bundle,long long order_price,int direct,int volume)	//对价平仓，不关心任务
{
	user->Close(bundle->ins->nick_id,order_price,direct,volume,2);
}

void E15_StrategyOrderHelper::Notify(E15_StrategyBundle * bundle,const char  * json,long json_len)	//插件向admin发送一些配置信息
{
	E15_Id id;
	id.h = 3;
	id.l = 0; //广播
	E15_ServiceCmd cmd;
	cmd.cmd = Stock_Msg_PluginNotifyJson;
	modules->server->Notify(&id, &cmd, json, json_len,1);
}
