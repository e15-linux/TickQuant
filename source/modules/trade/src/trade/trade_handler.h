#ifndef __Trade_Handler_H
#define __Trade_Handler_H

#include "E15_tree.h"

#include "trade_instrument.h"
#include "trade_mgr.h"


class Trade_Handler
{
public:
	Trade_Handler(E15_TradeUserHelper * user);
	virtual ~Trade_Handler();

	void OnTaskLoad(HistoryCallbackData * cbd);
	void LoadTask();
	void Start();
	void Stop();
	void doExit();

	void   Reset();

public:
	void OnInstrumentRemove(E15_QIF_Instrument * ins) ; //合约过期后，从内存中删除
	void OnInstrumentStatus(const char * id,int status ,unsigned int day,unsigned int time);

	void OnInstrumentQueryFinish(unsigned int day);
	void InitPluginUser();

	void OnCheckTimer(unsigned int day,unsigned int t);
	void doQueryInstrument();
	void doCancelOrder(E15_QIF_Instrument * ins,E15_String * key);

	void RestartTrade();
protected:


	void OnTradeConnected(int delay);
	void OnTradeLoginOk(unsigned int day,unsigned int time,int is_day_change);
//	void OnDepth(InstrumentUserDataBundle * ins,E15_QIF_DepthData * depth,E15_QIF_DepthData * old);
	void OnConfirmOk();

	void OnTradeDisconnected(int delay);
	int NeedSubscribe(InstrumentUserDataBundle * data);


public:
	void OnDriverMsg(E15_Msg * msg );
	void OnTaskMsg(E15_Msg * msg);
	void OnAppMsg(E15_Msg * msg);		//其他进程发送的消息
	void OnConsoleMsg(E15_Msg * msg);	//命令行消息
	void OnTradeMsg(E15_Msg * msg);		//交易sdk的消息

private:

	void doSyncTimerTriger(E15_Msg * msg);
	void doHighSpeedDriver(E15_Msg * msg);
	void doPluginTradeReq(E15_Msg * msg,long real_msgid);

private:
	long doAdminMsg(E15_Msg * msg,E15_String * json_req);

	void doRtnOrder(InstrumentUserDataBundle * ins,E15_TIF_OrderData * order,Trader_OrderItem * task_order);

public:
	Trade_Mgr m_mgr;

private:

//	int quote_relogin_flag;
	int trade_relogin_flag;

	int ins_insert_index;

private:
	void UpdateInstrumentStatus(const char * id,int status ,unsigned int day,unsigned int t,int cache = 1);
	void UpdateProductStatus(const char * id,int status,unsigned int day,unsigned int t,int cache = 1);

	ExchangeTimeStamp * TimeSynchronous(E15_QIF_Product * p,unsigned int t,unsigned t_local,long diff);

	void BuildRateReqList(unsigned int day);
	void StartRateReq(int first = 0);

	void InitQuery(unsigned int day);
public:
	E15_TradeUserHelper * user;
	E15_UserTradeData m_trade;

	int req_login_delay;
	void PrintUser(E15_String * s);
	int query_Commission_all;
	int query_Margin_all;

private:

	E15_Queue * cancel_display;

	void NotifyDataAfterInit();

private:
	unsigned int	m_tradingday;
	unsigned int	m_ins_day;
	unsigned int	m_confirm_day;
	union
	{
		struct
		{
			char confirm_qry;	//是否已经查询确认单
			char confirm_ok;	//确认账单完成
			char account_ok;	//资金查询完成
			char instrument_ok;	//合约查询完成
			char order_ok;		//订单查询完成
			char position_ok;	//持仓查询完成
			char task_load_ok;
		};
		long long init_flags;
	};
	unsigned int is_pwd_error;

	int req_login_delay_timer;

	friend class User_Handler;

};

#endif
