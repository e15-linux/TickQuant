#ifndef __Trade_Inf_H
#define __Trade_Inf_H

#include "E15_trade.h"
#include "stock_modules.h"

class E15_TradeTrigerHelper : public E15_TradeTriger
{
public:
	E15_TradeTrigerHelper(E15_StockModuleBundle * m);
	virtual ~E15_TradeTrigerHelper();

public:
	void OnInstrumentFinish();
	virtual E15_QIF_Instrument * OnInstrumentInfo(const E15_QIF_Instrument * ins ,const E15_QIF_DepthData * depth); //返回应用层对该合约的管理对象
	virtual void OnInstrumentRemove(E15_ContractInfo * info );
	virtual void OnProductStatus(ProductBaseInfo * info,int status,unsigned int day,unsigned int hhmiss );
	virtual void OnInstrumentStatus(E15_ContractInfo * info,int status,unsigned int day,unsigned int ms );

	virtual void OnUserInit(E15_TradeUser * user,const char * ini) ;
	virtual void OnUserUnInit(E15_TradeUser * user) ;

	virtual void OnTradeLoginOk(E15_TradeUser * user,unsigned int trading_day);
	virtual void OnQuoteLoginOk(E15_TradeUser * user,unsigned int trading_day);

	virtual void OnTradeDisConnect(E15_TradeUser * user,unsigned int trading_day);
	virtual void OnQuoteDisConnect(E15_TradeUser * user,unsigned int trading_day);

	virtual int  OnSettlementConfirm(E15_TradeUser * user,const char * info); //结算信息确认(为将来软件的合规使用)

	virtual void OnDepth(E15_QIF_Instrument * info,E15_QIF_DepthData * depth,E15_QIF_DepthData * old) ;


	//获取用户列表时返回
	virtual void OnUserInfo(E15_TradeUser * user);
	//获取用户持仓时返回
	virtual void OnPosition(E15_TradeUser * user,E15_QIF_Instrument * ins,TradePosition * pos);
	virtual void OnDominant(E15_TradeUser * user,E15_QIF_Instrument * ins);
	virtual void OnMoneyRate(E15_TradeUser * user,E15_QIF_Instrument * ins); //保证金，手续费率查询结果

//由于交易行为产生的异步事件
	//开盘信号
	virtual void OnOpenQuotation(E15_TradeUser * user,ExchangeTimeStamp * sync_time);
	//收盘信号
	virtual void OnCloseQuotation(E15_TradeUser * user,ExchangeTimeStamp * sync_time);
	//交易所时间信息
	virtual void OnExchangeTime(E15_TradeUser * user,ExchangeTimeStamp * sync_time );//交易所时间同步,diff是本地时间与交易所时间差,ms
	//同步定时器
	virtual void OnSyncTimer(E15_TradeUser * user,ExchangeTimeStamp * sync_time);
	//由交易系统回调(成交回报)
	virtual void OnOpenTrade(E15_TradeUser * user,E15_QIF_Instrument * ins,TradePosition * position,int direct,long long price,int Trade_Volume,TradeTaskCallback * cb);
	//当开平仓结束后，系统自动释放任务
	virtual void OnCloseTrade(E15_TradeUser * user,E15_QIF_Instrument * ins,TradePosition * position,int direct,long long price,int Trade_Volume,TradeTaskCallback * cb);

	virtual void * OnTaskBegin(E15_TradeUser * user,E15_QIF_Instrument * ins,TradeTaskCallback * cb);
	virtual void OnOpenFinish(E15_TradeUser * user,E15_QIF_Instrument * ins,TradeTaskCallback * cb);
	//当开平仓结束后，系统自动释放任务
	virtual void OnTaskFinish(E15_TradeUser * user,E15_QIF_Instrument * ins,TradeTaskCallback * cb);

	virtual void OnCancel(E15_TradeUser * user,E15_QIF_Instrument * ins,TradeTaskCallback * cb);

	virtual void * OnOrderBegin(E15_TradeUser * user,E15_QIF_Instrument * ins,const E15_TIF_OrderData * order,TradeUUID2 * uuid);
	virtual void OnOrderStatus(E15_TradeUser * user,E15_QIF_Instrument * ins,const E15_TIF_OrderData * order);
	virtual void OnOrderFinish(E15_TradeUser * user,E15_QIF_Instrument * ins,const E15_TIF_OrderData * order);

	virtual void * OnPositionChange(E15_TradeUser * user,E15_QIF_Instrument * ins,const TradePosition * position);
	virtual void OnInitOk(E15_TradeUser * user,unsigned int trading_day); //所有查询工作完毕，可以开始正常工作

	virtual void OnOpenFailed(E15_TradeUser * user,E15_QIF_Instrument * ins,TradeTaskCallback * cb,const char * errmsg);
	virtual void OnCloseFailed(E15_TradeUser * user,E15_QIF_Instrument * ins,TradeTaskCallback * cb,const char * errmsg);
	virtual void Printf(int level,const char * fmt,...);
public:
	virtual void RspQryPisition(E15_TradeUser * user,E15_QIF_Instrument * ins,TradePosition * pos);
protected:
	E15_StockModuleBundle * modules;
	unsigned  int close_index;

	E15_ServiceCmd cmd_ins;
	E15_ServiceCmd cmd_depth;
	E15_ServiceCmd cmd_task;
	E15_ServiceCmd cmd_order;
};

#endif
