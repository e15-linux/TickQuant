#ifndef __Trade_Callback_H
#define __Trade_Callback_H

#include "E15_log.h"

#include "E15_trade_api.h"

class TradeCallbackHelper : public E15_TradeCallback
{
public:
	TradeCallbackHelper(E15_Dispatch * dispatch,E15_Id *id,E15_Log * log);
	virtual ~TradeCallbackHelper();

public:
	virtual void OnConnected();
	virtual void OnDisConnected();

	virtual void OnLogin(unsigned int trading_day,	unsigned int server_time);
	virtual void OnLogout();
	virtual void OnLoginFailed(int is_pwd_error) ;

	virtual void RtnQryConfirmInfo(E15_String *& info );
	virtual void RtnSettlementConfirm() ;
	virtual void RtnTradingAccount(long money,long FrozenMoney,long close_profit,long commission,int magnification = 100) ;	//账户权益 //对应查询账户的动作

	virtual void RtnHistoryPosition(const char * ins,long long open_price,int open_vol,int close_vol,
							int direct,unsigned int open_day,const char * TradeID,int bLast,int is_cost = 0) ;

	virtual void RtnHistoryPositionFinish() ;

	virtual void RtnMarginRate(const char * ins,long LongMargin,long ShortMargin,int ok,int is_last,E15_Id * qry_id) ;//查询保证金
	virtual void RtnCommissionRate(const char * ins,E15_QIF_Charge * charge,int is_last,E15_Id * qry_id);

	virtual E15_TIF_OrderData * CreateOrderInfo();
	//撤单响应
	virtual void OnCancelOrderResp(E15_TIF_OrderData * order,int status) ;
	//柜台反馈的报单
	virtual void OnReqOrderFailed(E15_TIF_OrderData * order) ;


	virtual void OnOrderQueryFinish() ; //查询完成
	//交易所反馈的报单
	//order_mode == 0,不成即撤，1，挂单
	virtual void OnRtnOrder(E15_TIF_OrderData * order) ;

	virtual E15_TIF_TradeData * CreateTradeInfo() ;
	virtual void OnRtnTrade(E15_TIF_TradeData * trade);

	virtual void OnMarginRateAllFinish() ;
	virtual void OnCommissionRateAllFinish() ;

	virtual void Log(int level,const char * fmt,...);
	virtual void LogV(int level,const char * fmt,va_list ap);

private:
	E15_Dispatch * dispatch;
	E15_Id sender;
	E15_Id userid;

	E15_Log * log;

};

#endif
