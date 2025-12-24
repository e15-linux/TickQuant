#ifndef __Arbitrage_H
#define __Arbitrage_H

#include "instrument_mgr.h"
#include "trade_task.h"
#include "order_mgr.h"
#include "user_helper.h"
#include "trade_mgr.h"

#include "order_item.h"

class ArbitrageTrade_Data;

class Arbitrage_Trade;

class E15_ArbitrageTradeRef;
class E15_ArbitrageTrade
{
public:
	E15_ArbitrageTrade();
	virtual ~E15_ArbitrageTrade();

public:
	void Init(E15_TradeUserHelper * user,Trade_Mgr * tm,InstrumentUserDataBundle * bundle,Trader_UserTask * task = 0) ; //task与某个任务相关联,如果为NULL，则为手动开仓
	int UserClose(int direct,int volume,long long order_price ,int mode = 0 ) ;
	int OpenTask(int direct,int volume,long long order_price ,int mode = 0 ) ;
	void CloseTask(long long order_price ,int mode = 0) ; //整个任务平仓

	void ChangeOpen(long long price);
	void ChangeClose(long long price);

	void OnOpenFailed(E15_QIF_Instrument * ins,TradeTaskCallback * cb);
	void OnCloseFailed(E15_QIF_Instrument * ins,TradeTaskCallback * cb);
	//由交易系统回调(成交回报)
	void OnOpenTrade(E15_QIF_Instrument * ins,long long price,int Trade_Volume,TradeTaskCallback * cb);
	void OnCloseTrade(E15_QIF_Instrument * ins,long long price,int Trade_Volume,TradeTaskCallback * cb);

	void OnOpenFinish(E15_QIF_Instrument * ins, TradeTaskCallback * cb);
	void OnCloseFinish(E15_QIF_Instrument * ins, TradeTaskCallback * cb);

	void OnTaskFinish(E15_QIF_Instrument * ins, TradeTaskCallback * cb);//单腿交易完毕

	void OnDepth(E15_QIF_Instrument * ins); //用来驱动交易执行


public:
	E15_TradeUserHelper * user;
	Trade_Mgr * tm;
	InstrumentUserDataBundle * bundle;
	Trader_UserTask * ar_task;
	E15_QIF_Arbitrage * ar;

	long long order_open_price;
	long long order_close_price;

	int order_vol;
	int order_direct;
	int order_mode;

	int vol;

	Trader_UserTask *  task1;
	Trader_UserTask *  task2;

	E15_ArbitrageTradeRef * ref1;
	E15_ArbitrageTradeRef * ref2;

	InstrumentUserDataBundle * item_a ;
	InstrumentUserDataBundle * item_b ;

	int close_req;

	struct
	{
		Trader_OrderInfo * open;
		Trader_OrderInfo * close;
	}order;
private:
	Trader_UserTask * BuildReq(InstrumentUserDataBundle * item,int direct,int volume,int level,unsigned int seq);
	void CheckOpen();
	void CheckClose();
	int state;

	int Build_Task(int direct,int volume,long long order_price ,int mode);
};


class E15_ArbitrageTradeRef : public E15_QueueItem
{
public:
	E15_ArbitrageTrade * trade;
};

#endif
