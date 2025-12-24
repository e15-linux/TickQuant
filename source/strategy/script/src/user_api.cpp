#include "strategy_api.h"
#include "E15_trade.h"
//对于套利，单独给个标志
void user_api_OpenTask(E15_TradeUser* user,E15_QIF_Instrument * ins,const TradeUUID2 * uuid,long long order_price,int direct,int volume,int trade_mode)
{
    user->OpenTask(ins,uuid,order_price,direct,volume,trade_mode);
}

void user_api_CloseTask(E15_TradeUser* user,E15_QIF_Instrument * ins,const TradeUUID2 * uuid,long long order_price ,int volume ,int trade_mode )
{
    user->CloseTask(ins,uuid,0,order_price,volume,trade_mode);
}
void user_api_RemoveTask(E15_TradeUser* user,E15_QIF_Instrument * ins,const TradeUUID2 * uuid) //强制移除已经无效的任务(被第三方平仓后仓位不存在等情况)
{
    user->RemoveTask(ins,uuid);
}

//更改挂单价格(撤单，重挂)
void user_api_ChangeOpenPrice(E15_TradeUser* user,E15_QIF_Instrument * ins,const TradeUUID2 * uuid,long long order_price)
{
    user->ChangeOpenPrice(ins,uuid,order_price);
}

//所有未平仓的部分都需要重新挂单(先撤，再挂)
void user_api_ChangeClosePrice(E15_TradeUser* user,E15_QIF_Instrument * ins,const TradeUUID2 * uuid,long long order_price)
{
    user->ChangeClosePrice(ins,uuid,order_price);
}

//撤销开仓单
void user_api_CancelOpen(E15_TradeUser* user,E15_QIF_Instrument * ins,const TradeUUID2 * uuid)
{
    user->CancelOpen(ins,uuid);
}
//撤销所有平仓挂单
void user_api_CancelClose(E15_TradeUser* user,E15_QIF_Instrument * ins,const TradeUUID2 * uuid)
{
    user->CancelClose(ins,uuid);
}

void user_api_ClearTask(E15_TradeUser* user) //所有任务
{
    user->ClearTask();
}

void user_api_ClearPos(E15_TradeUser* user)	//所有持仓
{
    user->ClearPos();
}

void user_api_ReqSyncTimer(E15_TradeUser* user,int ExchangeId,long ms )
{
    user->ReqSyncTimer(ExchangeId,ms);
}
void user_api_ReqHighSpeedDriver(E15_TradeUser* user,int ExchangeId,int working )
{
    user->ReqHighSpeedDriver(ExchangeId,working);
}

//与策略无关，纯粹的账户开平仓
void user_api_Open(E15_TradeUser* user, const char * ins,long long order_price,int direct,int volume,int mode)
{
    user->Open(ins,order_price,direct,volume, mode);
}
void user_api_Close(E15_TradeUser* user,const char * ins,long long order_price,int direct,int volume,int mode)
{
    user->Close(ins,order_price,direct,volume, mode);
}
        
//查询显示类API接口
void user_api_PrintRate(E15_TradeUser* user,const char * id )
{
    user->PrintRate(id);
}

void user_api_SetInitMoney(E15_TradeUser* user,double m)
{
    user->SetInitMoney(m);
}
void user_api_CancelOrder(E15_TradeUser* user,const char * ins,E15_String * sys_order_id) //撤单
{
    user->CancelOrder(ins,sys_order_id);
}
const InstrumentTradeInfoByUser * user_api_GetInstrumentInfo(E15_TradeUser* user,const char * ins)
{
    return user->GetInstrumentInfo(ins);
}
//银期转帐
void user_api_Bank2Future(E15_TradeUser* user,long money)
{
    user->Bank2Future(money);
}

void user_api_Future2Bank(E15_TradeUser* user,long money)
{
    user->Future2Bank(money);
}

E15_TradeUserApi g_user_trade_api = 
{
    user_api_OpenTask,
    user_api_CloseTask,
    user_api_RemoveTask,

    //更改挂单价格(撤单，重挂)
    user_api_ChangeOpenPrice,
    //所有未平仓的部分都需要重新挂单(先撤，再挂)
    user_api_ChangeClosePrice,

    //撤销开仓单
    user_api_CancelOpen,
    //撤销所有平仓挂单
    user_api_CancelClose,

    user_api_ClearTask,
    user_api_ClearPos,

    user_api_ReqSyncTimer,
    user_api_ReqHighSpeedDriver,

    //与策略无关，纯粹的账户开平仓
    user_api_Open,
    user_api_Close,
            
    //查询显示类API接口
    user_api_PrintRate,
    user_api_SetInitMoney,
    user_api_CancelOrder,
    user_api_GetInstrumentInfo,
    //银期转帐
    user_api_Bank2Future,
    user_api_Future2Bank
};