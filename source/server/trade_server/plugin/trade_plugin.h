#ifndef __Trade_Plugin_H
#define __Trade_Plugin_H

#include "trade_inf.h"
class E15_StockModuleBundle;

class E15_TradeTrigerPlugin : public E15_TradeTrigerHelper
{
public:
	E15_TradeTrigerPlugin(E15_StockModuleBundle * m);
	virtual ~E15_TradeTrigerPlugin();

public:

	virtual void OnDepth(E15_QIF_Instrument * info,E15_QIF_DepthData * depth,E15_QIF_DepthData * old) ;

//由于交易行为产生的异步事件
	virtual void OnTradeLoginOk(E15_TradeUser * user,unsigned int trading_day);
	//开盘信号
	virtual void OnOpenQuotation(E15_TradeUser * user,ExchangeTimeStamp * sync_time);
	//收盘信号
	virtual void OnCloseQuotation(E15_TradeUser * user,ExchangeTimeStamp * sync_time);
	//交易所时间信息
	virtual void OnExchangeTime(E15_TradeUser * user,ExchangeTimeStamp * sync_time );//交易所时间同步,diff是本地时间与交易所时间差,ms
	//同步定时器
	virtual void OnSyncTimer(E15_TradeUser * user,ExchangeTimeStamp * sync_time);
	//高速交易驱动
	virtual void OnHighSpeedDriver(E15_TradeUser * user,ExchangeTimeStamp * sync_time);

	virtual void OnOpenFailed(E15_TradeUser * user,E15_QIF_Instrument * ins ,TradeTaskCallback * cb,const char * errmsg);
	virtual void OnCloseFailed(E15_TradeUser * user,E15_QIF_Instrument * ins ,TradeTaskCallback * cb,const char * errmsg);
	//由交易系统回调(成交回报)
	virtual void OnOpenTrade(E15_TradeUser * user,E15_QIF_Instrument * ins,TradePosition * position,int direct,long long price,int Trade_Volume, TradeTaskCallback * cb);
	//当开平仓结束后，系统自动释放任务
	virtual void OnCloseTrade(E15_TradeUser * user,E15_QIF_Instrument * ins,TradePosition * position,int direct,long long price,int Trade_Volume, TradeTaskCallback * cb);

	virtual void OnOpenFinish(E15_TradeUser * user,E15_QIF_Instrument * ins, TradeTaskCallback * cb);
	//当开平仓结束后，系统自动释放任务
	virtual void OnTaskFinish(E15_TradeUser * user,E15_QIF_Instrument * ins, TradeTaskCallback * cb);

	virtual void OnCancel(E15_TradeUser * user,E15_QIF_Instrument * ins , TradeTaskCallback * cb);

	virtual void OnInitOk(E15_TradeUser * user,unsigned int trading_day);

};

#endif
