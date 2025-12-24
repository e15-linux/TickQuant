#ifndef __Trade_Mgr_H
#define __Trade_Mgr_H

#include "E15_dispatch.h"

#include "E15_trade_api.h"
#include "order_mgr.h"

#include "trade_instrument.h"
#include "trade_record.h"
#include "user_data.h"
class E15_TradeUserHelper;

class Trade_Mgr
{
public:
	Trade_Mgr();
	~Trade_Mgr();

public:
	void SetShareData(E15_TradeUserHelper * data){user = data;};
	void SetTradingDay(unsigned int day,unsigned int time,int is_day_change);
	void doRetry(InstrumentUserDataBundle * item,int status,long diff);

public:
	void doRespAction(InstrumentUserDataBundle * item,E15_TIF_OrderData * order);
	void doRespOrder(InstrumentUserDataBundle * item,E15_TIF_OrderData * order);
	void doRtnOrder(InstrumentUserDataBundle * item,E15_TIF_OrderData * order,Trader_OrderItem * task_order);
	void doRtnTrade(InstrumentUserDataBundle * item,E15_TIF_TradeData * trade);

	void doUserOpen(InstrumentUserDataBundle * item,long long price,int direct, int vol,int mode);
	void doUserClose(InstrumentUserDataBundle * item,long long price,int direct, int vol,int mode);

	void doOpen(InstrumentUserDataBundle * item,Trader_UserTask * task);
	void doClose(InstrumentUserDataBundle * item,Trader_UserTask * task,int trade_mode,unsigned int index,int volume = 0,long long price = 0);
	void doRemove(InstrumentUserDataBundle * stock,TradeTaskRequest2 * req);

	void doUserOpenArbitrage(InstrumentUserDataBundle * item,long long price,int direct, int vol,int mode);
	void doUserCloseArbitrage(InstrumentUserDataBundle * item,long long price,int direct, int vol,int mode);

public: //其他应用程序发送的命令处理
	long doReqCancelOpen(InstrumentUserDataBundle * stock,TradeTaskRequest2 * req);
	long doReqCancelClose(InstrumentUserDataBundle * stock,TradeTaskRequest2 * req);

	long doChangeOpenPrice(InstrumentUserDataBundle * stock,TradeTaskRequest2 * req);
	long doChangeClosePrice(InstrumentUserDataBundle * stock,TradeTaskRequest2 * req);

	long doReqOpen(InstrumentUserDataBundle * stock,TradeTaskRequest2 * req); //type = 0,普通，= 1，套利，由上层来指定
	long doReqClose(InstrumentUserDataBundle * stock,TradeTaskRequest2 * req);
	long doReqRemove(InstrumentUserDataBundle * stock,TradeTaskRequest2 * req);

private:

	int TryCloseAgain(InstrumentUserDataBundle * item,Trader_UserTask * task,int force = 0);
	int TryOpenAgain(InstrumentUserDataBundle * item,Trader_UserTask * task);

	void CheckOrderFinish(InstrumentUserDataBundle * item,Trader_OrderItem * order,int is_reject = 0,int is_cancel = 0);

	void CheckOpenOrderFinish(InstrumentUserDataBundle * item,Trader_OrderItem * order,int is_reject = 0,int is_cancel = 0);
	void CheckCloseOrderFinish(InstrumentUserDataBundle * item,Trader_OrderItem * order,int is_reject = 0,int is_cancel = 0);

	void CheckOpenFinish(InstrumentUserDataBundle * item,Trader_UserTask * task,int trade_driver = 1);
	int CheckCloseFinish(InstrumentUserDataBundle * item,Trader_UserTask * task,int trade_driver = 1);

	void CheckTradeClose(InstrumentUserDataBundle * item,Trader_UserTask * task,E15_TIF_TradeData *ctp,Trader_OrderItem * order);

	int CheckPositionForTask(InstrumentUserDataBundle * item,Trader_UserTask * task,int volume);

private:

	void UpdatePosition(InstrumentUserDataBundle * item,Trader_UserTask * task,E15_TIF_TradeData *ctp,Trader_OrderItem 	* order);

public:
	void UpdateHistory(InstrumentUserDataBundle * item,E15_TIF_TradeData * trade,unsigned int trading_day,Trader_OrderItem * order);

	E15_OrderMgr order_mgr;
	unsigned int m_day;

	TradeTaskCallback callback;
	TradeTaskStatus  pos;
	TradeUUID2 		 uuid;
	unsigned int 	ar_seq;

	void RecordTask(Trader_UserTask *);
	void UpdateTaskOpen(Trader_UserTask *);
	void UpdateTaskClose(Trader_UserTask * ,unsigned int nDate,unsigned int nTime);
	void RecordTrade(Trader_UserTask *,E15_TIF_TradeData * ctp);

private:
	E15_TradeUserHelper * user;

	E15_String limit_errmsg;
	TradeVolumeParams vol_params;
};

long long Build_OrderPrice(unsigned int &day,InstrumentUserDataBundle * item,long long price,int direct,int trade_mode ,int tick );
long long Build_OrderPrice(unsigned int &day,InstrumentUserDataBundle * item,TradeTaskRequest2 * req);

#endif
