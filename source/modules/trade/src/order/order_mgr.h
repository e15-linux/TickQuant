#ifndef __Order_Mgr_H
#define __Order_Mgr_H

class E15_Intmap;

class Trader_OrderItem;
class Trader_UserTask;
class FmsDriver_Params;
class E15_Queue;

class E15_TradeApi;
class E15_Fsm;
class E15_Log;
class E15_Dispatch;

class E15_OrderMgr
{
public:
	E15_OrderMgr();
	virtual ~E15_OrderMgr();

	void SetSpi(E15_TradeApi * spi,E15_Dispatch * dp,E15_Id *driver);

	void Clear();
public:
	Trader_OrderItem * AllocOrder(Trader_UserTask * task,E15_Log * log,const E15_Id * user_id);
	Trader_OrderItem * PeekOrder(long sid[3]);

	void Open(Trader_OrderItem * order,long long price,int volume,int dir,int trade_mode, E15_QIF_Instrument * ins );
	void Close(Trader_OrderItem* order,long long price,int volume,int trade_mode,unsigned int day, E15_QIF_Instrument * ins);
	void Cancel(Trader_OrderItem * order, E15_QIF_Instrument * ins,int is_timer_redo = 0);
	void ChangePrice(Trader_OrderItem * order,long long price,unsigned int depth_date,E15_QIF_Instrument * ins);

	int TradeTriger(E15_QIF_Instrument * ins,Trader_OrderItem * order,int volume,long long price);	//订单完成后返回非空
	int OrderTriger(E15_QIF_Instrument * ins,Trader_OrderItem * order,int order_vol,int traded_vol,int is_cancel); //订单完成后返回非空
	int OrderStatus(E15_QIF_Instrument * ins,Trader_OrderItem * order,int order_vol,int traded_vol,long long price);//用来驱动改价或者撤单

	void Reset(Trader_OrderItem * order);

private:
	E15_Fsm  * m_fsm;
	E15_Intmap  * m_hash;

	E15_Queue * m_orders;

	FmsDriver_Params *driver;
};

//ModuleShare;

#endif
