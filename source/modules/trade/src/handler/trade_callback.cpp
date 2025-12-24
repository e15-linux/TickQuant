#include "E15_dispatch.h"
#include "E15_debug.h"

#include "trade_callback.h"
#include "broker_msg.h"

#include "E15_OrderDataObj.h"
#include "E15_TradeDataObj.h"

TradeCallbackHelper::TradeCallbackHelper(E15_Dispatch * dp,E15_Id *id,E15_Log * _log)
{
	dispatch = dp;
	sender.h = E15_Broker_Msg_Category_Trade;
	sender.l = 0;
	userid.id = id->id;
	log = _log;
}

TradeCallbackHelper::~TradeCallbackHelper()
{
}

void TradeCallbackHelper::OnConnected()
{
	dispatch->Push(&sender, &userid, E15_Broker_Trade_Msg_Connected, 0, 0, 0);
}

void TradeCallbackHelper::OnDisConnected()
{
	dispatch->Push(&sender, &userid, E15_Broker_Trade_Msg_DisConnected, 0, 0, 0);
}

void TradeCallbackHelper::OnLogin(unsigned int trading_day,	unsigned int server_time)
{
	//结算确认
	E15_String * s = new E15_String;
	s->Write(trading_day);
	s->Write(server_time);

	dispatch->Push(&sender, &userid, E15_Broker_Trade_Msg_LoginOk, trading_day, s);
}

void TradeCallbackHelper::OnLogout()
{

}

void TradeCallbackHelper::OnLoginFailed(int is_pwd_error)
{
	if( is_pwd_error )
		return ;

	dispatch->Push(&sender, &userid, E15_Broker_Trade_Msg_LoginFailed, is_pwd_error, 0, 0);
}

void TradeCallbackHelper::RtnQryConfirmInfo(E15_String *& info )
{
	dispatch->Push(&sender, &userid, E15_Broker_Trade_Msg_RtnSettmentConfirmInfo, 0, info);
	info = 0;
}

void TradeCallbackHelper::RtnSettlementConfirm()
{
	dispatch->Push(&sender, &userid, E15_Broker_Trade_Msg_SettmentConfirmOk, 0, 0, 0);
}

void TradeCallbackHelper::RtnTradingAccount(long money,long FrozenMoney,long close_profit,long commission,int magnification )	//账户权益 //对应查询账户的动作
{
	E15_String * s = new E15_String;
	s->Write(magnification);
	s->Write(money);
	s->Write(FrozenMoney);
	s->Write(close_profit);
	s->Write(commission);

	dispatch->Push(&sender, &userid, E15_Broker_Trade_Msg_QueryAccountOk, money, s);
}

unsigned long long TradeID2Int(const char * tid)
{
        int i;
        unsigned long long ret = 0;
        for( i=0; i< 21; i++ )
        {
                if( tid[i] == ' ' )
                        continue;
                if( tid[i] > '9' )
                        break;
                if( tid[i] < '0' )
                        break;
                ret *= 10;
                ret += tid[i] - '0';
        }

        return ret;
}

void TradeCallbackHelper::RtnHistoryPosition(const char * ins,long long open_price,int open_vol,int close_vol,
						int direct,unsigned int open_day,const char * TradeID,int bLast,int is_cost )
{
	//
	TradeDataObj * obj = new TradeDataObj;
	obj->SetInstrument(ins);
	obj->price = open_price;
	obj->volume = open_vol;
	obj->direct = direct;
	obj->TradingDay = open_day;
	obj->TradeID()->Strcpy(TradeID);

	obj->is_query = 1;
	obj->query_finish = bLast;
	obj->nTradeID = TradeID2Int(TradeID);
	obj->open_close = 1;	//当前持仓，当成开仓处理

	dispatch->Push(&sender,  &userid, E15_Broker_Trade_Msg_QueryPositionRsp, is_cost, obj);
}

void TradeCallbackHelper::RtnHistoryPositionFinish()
{
	dispatch->Push(&sender, &userid, E15_Broker_Trade_Msg_QueryPositionFinish, 0, 0,0);
}

void TradeCallbackHelper::RtnMarginRate(const char * ins,long LongMargin,long ShortMargin,int ok,int is_last,E15_Id * qry_id) //查询保证金
{
	E15_TIF_ChargeMarginRateData * rate = new E15_TIF_ChargeMarginRateData;
	if( ins )
		rate->ins.Strcpy(ins);
	rate->LongMargin = LongMargin;
	rate->ShortMargin = ShortMargin;
	rate->qry_id.id = qry_id->id;

	dispatch->Push(&sender, &userid, E15_Broker_Trade_Msg_QueryMarginRateRsp, is_last, rate);
}

void TradeCallbackHelper::RtnCommissionRate(const char * ins,E15_QIF_Charge * charge,int is_last,E15_Id * qry_id)
{
	E15_TIF_ChargeMarginRateData * rate = new E15_TIF_ChargeMarginRateData;
	if( ins )
		rate->ins.Strcpy(ins);
	rate->charge = *charge;
	rate->qry_id.id = qry_id->id;

	dispatch->Push(&sender, &userid, E15_Broker_Trade_Msg_QueryCommissionRateRsp, is_last, rate);
}

E15_TIF_OrderData * TradeCallbackHelper::CreateOrderInfo()
{
#ifdef Quote_Depth_Only
	return 0;
#endif
	return new OrderDataObj;
}
//撤单响应
void TradeCallbackHelper::OnCancelOrderResp(E15_TIF_OrderData * order,int status)
{
	dispatch->Push(&sender, &userid, E15_Broker_Trade_Msg_N_RspCancelOrder, status, order);
}
//柜台反馈的报单
void TradeCallbackHelper::OnReqOrderFailed(E15_TIF_OrderData * order)
{
	if( order->is_query )
		dispatch->Push(&sender, &userid, E15_Broker_Trade_Msg_QueryOrderRsp, 0, order);
	else
		dispatch->Push(&sender, &userid, E15_Broker_Trade_Msg_N_RspOrder, 0, order);
}

void TradeCallbackHelper::OnOrderQueryFinish() //查询完成
{
	dispatch->Push(&sender, &userid, E15_Broker_Trade_Msg_QueryOrderFinish, 0, 0,0);
}
//交易所反馈的报单
//order_mode == 0,不成即撤，1，挂单
void TradeCallbackHelper::OnRtnOrder(E15_TIF_OrderData * order)
{
	dispatch->Push(&sender, &userid, E15_Broker_Trade_Msg_N_RtnOrder, 0, order);
}

E15_TIF_TradeData * TradeCallbackHelper::CreateTradeInfo()
{
#ifdef Quote_Depth_Only
	return 0;
#endif
	return new TradeDataObj;
}

void TradeCallbackHelper::OnRtnTrade(E15_TIF_TradeData * trade)
{
	dispatch->Push(&sender, &userid, E15_Broker_Trade_Msg_N_RtnTrade, 0, trade );
}

void TradeCallbackHelper::OnMarginRateAllFinish()
{
	dispatch->Push(&sender, &userid, E15_Broker_Trade_Msg_QueryMarginRateFinish, 0, 0);
}

void TradeCallbackHelper::OnCommissionRateAllFinish()
{
	dispatch->Push(&sender, &userid, E15_Broker_Trade_Msg_QueryCommissionRateFinish, 0, 0);
}


void TradeCallbackHelper::Log(int level,const char * fmt,...)
{
	va_list ap;
	va_start(ap,fmt);

	LogV(level,fmt,ap);
	va_end(ap);

}

void TradeCallbackHelper::LogV(int level,const char * fmt,va_list ap)
{
	do
	{
		if( !log )
			break;
		log->PrintfV(level, fmt, ap);
		return ;
	}while(0);

	E15_Debug::LogV(level, fmt, ap);
}

