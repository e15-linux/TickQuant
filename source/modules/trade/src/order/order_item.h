#ifndef __Order_Item_H
#define __Order_Item_H

#include "E15_fsm.h"
#include "E15_queue.h"

#include "stock_data.h"

class Trader_UserTask;
class Trader_OrderItem;
class E15_TIF_OrderData;
class E15_TradeApi;
class E15_Intmap;
class E15_QIF_Instrument;

class E15_OrderDataObj;

class Trader_Order : public E15_FsmObject
{
public:
	E15_Id      user_id; //订单所属用户
	E15_TIF_OrderData * order; 			//与CTP交易接口的相关信息
	int exchange_sys;
	int Finish_Volume;	//定单结束时已应该已成交的数量，此时可能RtnTrade还未返回，需要等待 （trade_volume == VolumeTraded）
	int Order_Volume;		//订单数量(原始下单量)
	int Trade_Volume;	//RtnTrade返回的已成交数量

public:
	void DoOpen(E15_FsmMsg * msg,E15_FsmState * pre,E15_FsmState *current,E15_FsmState*next);
	void DoClose(E15_FsmMsg * msg,E15_FsmState * pre,E15_FsmState *current,E15_FsmState*next);
	void DoCancel(E15_FsmMsg * msg,E15_FsmState * pre,E15_FsmState *current,E15_FsmState*next);

	void DoChangePrice(E15_FsmMsg * msg,E15_FsmState * pre,E15_FsmState *current,E15_FsmState*next);
	void UpdateOrderPrice(E15_FsmMsg * msg,E15_FsmState * pre,E15_FsmState *current,E15_FsmState*next);

	void ReOrder(E15_FsmMsg * msg,E15_FsmState * pre,E15_FsmState *current,E15_FsmState*next);

	void OnOrderFinish(E15_FsmMsg * msg,E15_FsmState * pre,E15_FsmState *current,E15_FsmState*next);
	void OnTrade(E15_FsmMsg * msg,E15_FsmState * pre,E15_FsmState *current,E15_FsmState*next);

	void OnExit(E15_FsmMsg * msg,E15_FsmState * pre,E15_FsmState *current,E15_FsmState*next);

	int is_finish();

	void DoReset(E15_FsmMsg * msg,E15_FsmState * pre,E15_FsmState *current,E15_FsmState*next);
	void Reset();

	void DelayCheckCancel(E15_FsmMsg * msg,E15_FsmState * pre,E15_FsmState *current,E15_FsmState*next);
	void ClearRedoCancelTimer(E15_FsmMsg * msg,E15_FsmState * pre,E15_FsmState *current,E15_FsmState*next);
	void CheckExit(E15_FsmMsg * msg,E15_FsmState * pre,E15_FsmState *current,E15_FsmState*next);

public:
	Trader_Order();
	virtual ~Trader_Order();

	E15_Log * log;

private:
	char		direct; 		//订单方向，1：多单，-1:空单
	long long change_price;
	E15_Id      cancel_redo_timer;
	

	Trader_OrderItem * item;
	int over;
	int rounded;
	int OffsetFlag; //开仓或者平仓
	friend class Trader_OrderItem;
	friend class E15_OrderMgr;
};

class E15_ArbitrageTrade;

class Trader_OrderItem : public E15_QueueItem
{
public:
	E15_ArbitrageTrade *ar;//订单对应的套利交易

	Trader_UserTask		* task; //该订单对应的原始交易任务
	Trader_Order 		order;
	unsigned int 		index; //序号

	int in_cancel;
	int cancel_flag;//主动请求的cancel而非改价的
	void OnFinish();
	void RemoveHash();
	void SetHash();

	void ReqCancel(E15_TradeApi * spi,const char * id);

	void Reset();
public:
	Trader_OrderItem(E15_Intmap	* hash,E15_Log * log);
	virtual ~Trader_OrderItem();

private:
	E15_Intmap	* hash;
};

class E15_Dispatch;
struct FmsDriver_Params
{
	E15_TradeApi * api;
	E15_Dispatch * dp;
	E15_Id * evt_id;
	long long price;
	int volume;
	int dir;

	E15_QIF_Instrument * ins;

	int close_today;
};

enum OrderMsg
{
	OrderMsg_Open,
	OrderMsg_Close,
	OrderMsg_Trade,
	OrderMsg_Cancel,
	OrderMsg_ChangePrice,
	OrderMsg_OrderFinish,
	OrderMsg_CheckReOrder,
	OrderMsg_CloseOver,
	OrderMsg_OrderStatus,
	OrderMsg_Reset,
	OrderMsg_RedoCancel,
	OrderMsg_Exit,
};


class DelayOrder : public E15_QueueItem
{
public:
	int trade_mode;
	unsigned int index;
	int volume;
	long long price;

public:
	DelayOrder();
	virtual ~DelayOrder();
};

class DelayCancel : public E15_QueueItem
{
public:

	union
	{
		struct
		{
			long FrontID;
			long SessionID;
			long OrderRef;
		};
		union
		{
			long order_id[3];
			long sid[3];
		};
	};
public:
	DelayCancel(){};
	virtual ~DelayCancel(){};
};

class Trader_OrderInfo;


class Trader_OrderInfo : public E15_QueueItem
{
public:
	const char * nick_id;
	E15_ContractInfo	* info; //该订单的合约信息
	Trader_Order 		order;
	void * 				callback;
	E15_ArbitrageTrade * ar_ref;
public:
	Trader_OrderInfo(E15_ContractInfo	* i,const E15_Id * user_id);
	virtual ~Trader_OrderInfo();

};

class Order_TimerInfo : public E15_Object
{
public:
	E15_QIF_Instrument * ins;
	union
	{
		long order_id[3];
		long sid[3];
	};
};

#endif
