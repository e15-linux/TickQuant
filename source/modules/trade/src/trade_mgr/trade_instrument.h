#ifndef __Trade_Instrument_H
#define __Trade_Instrument_H

#include "E15_queue.h"
#include "E15_map.h"

#include "E15_trade_api.h"

#include "trade_data.h"

class Trader_History;
class E15_QIF_Instrument;
class E15_TIF_TradeData;
class Trader_OrderItem;
class InstrumentUserDataBundle;
class E15_TradeUserHelper;

class E15_ArbitrageTrade;
class InstrumentTradeInfo : public E15_QueueItem
{
public:
	InstrumentUserDataBundle * bundle;
	E15_Intmap  * hash_user; 	//客户端下单列表 //根据客户端ID查找交易
	E15_Strmap  * hash_ctp; 	//CTP下单列表 //根据交易所id查找
	E15_Log     * log;

	E15_Queue * arbitrage;//套利交易对象，需要行情触发
	int OnDayChange(unsigned int day);
public:
	int doUpdateHistory(InstrumentUserDataBundle * ins,E15_TIF_TradeData * ctp ,unsigned int trading_day,E15_TradeUserHelper * user,Trader_OrderItem * order);
	int doUpdateHistoryOpen(InstrumentUserDataBundle * ins,E15_TIF_TradeData * ctp ,unsigned int trading_day,int calc_charge,E15_TradeUserHelper * user);
	long long doUpdateHistoryClose(InstrumentUserDataBundle * ins,E15_TIF_TradeData * ctp,E15_TradeUserHelper * user);

	int doUpdateArbitrageOpen(E15_TradeUserHelper * user,InstrumentUserDataBundle * ins,E15_ArbitrageTrade * ar,int vol,long long ar_price);
	int doUpdateArbitrageClose(E15_TradeUserHelper * user,InstrumentUserDataBundle * ins,E15_ArbitrageTrade * ar,int vol,long long ar_price);
	Trader_History * history;	//当前持仓
private:
	long long doUpdateHistoryClose_SHFE_IME(InstrumentUserDataBundle * ins,E15_TIF_TradeData * ctp,E15_TradeUserHelper * user);
	long long doUpdateHistoryClose_Other(InstrumentUserDataBundle * ins,E15_TIF_TradeData * ctp ,E15_TradeUserHelper * user);

public: //行情和保证金，手续费信息
//	int cancel_cnt; //当日撤单次数
//	E15_Queue * charge_calc_delay; //需要等待手续费查询完成后再计算

	TradePosition    position; //当前持仓以及平仓盈亏
public:
	long  	OpenInterest; 	//持仓,用来判断是否需要订阅行情
	int 	need_subscribe; //是否需要订阅行情数据

	E15_Queue * m_wait_close_task;		//等待开盘后继续平仓的任务
	E15_Queue * m_wait_open_task;		//等待开盘后继续开仓的任务 //主要是针对交易开盘前发出的指令
	E15_Queue * m_wait_cancel_order;	//等待开盘后继续撤单(只有盘中的才重新撤，跨交易日自动撤销)

public:
	ExchangeTimeStamp * sync_time;	//抢单策略用来对时

public:
	InstrumentTradeInfo();
	virtual ~InstrumentTradeInfo();
};

#endif
