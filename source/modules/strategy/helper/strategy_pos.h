#ifndef __Strategy_Pos_H
#define __Strategy_Pos_H

#include "E15_thread.h"
#include "E15_queue.h"
#include "E15_pool.h"

#include "E15_strategy.h"
#include "stock_data.h"

#include "trade_record.h"

#include "trade_limit.h"

class E15_StrategyPos : public E15_StrategyTradeItem
{
public:
	E15_String  req_buffer;
	E15_String admin_req;
	DiaType * dt; //该仓位对应的数据类型，用于在看盘软件上绘制标记
	//E15_StrategyBundle * bundle;
	InstrumentStrategyInfo * info;
	E15_Id reqid;
public:
	E15_StrategyPos();
	virtual ~E15_StrategyPos();
};

class E15_StrategyPosRef : public E15_Object
{
public:
	E15_StrategyPos * pos;
	int is_close;
	virtual void   Reset();
public:
	E15_StrategyPosRef();
	virtual ~E15_StrategyPosRef();
};

class E15_StrategyPosMgr : public E15_StrategyTriger
{
public:
	virtual  E15_Id  OpenTask(E15_StrategyBundle * bundle,const TradeUUID2	*uuid,const E15_StrategySignal * info,DiaType * dt ,E15_StrategyTradeItem * pos);
	virtual int CloseTask(E15_StrategyBundle * bundle,E15_Id * id,const TradeUUID2	*uuid,const E15_StrategySignal * info,DiaType * dt ,E15_StrategyTradeItem * pos);
	//撤销开仓单
	virtual void  CancelOpen(E15_StrategyBundle * bundle,E15_Id * open_id,const TradeUUID2*uuid,E15_StrategyTradeItem * pos = 0);

	virtual unsigned int Close(E15_StrategyBundle * bundle,E15_Id * open_id,const TradeUUID2 * uuid,long long order_price,int volume,int mode,E15_StrategyTradeItem * pos = 0);
	//撤销所有平仓挂单
	virtual void CancelClose(E15_StrategyBundle * ins,E15_Id * open_id,const TradeUUID2 * uuid,E15_StrategyTradeItem * pos = 0) ;
	//更改挂单价格(撤单，重挂)
	virtual void ChangeOpenPrice(E15_StrategyBundle * ins,E15_Id * open_id,const TradeUUID2 * uuid,long long order_price,E15_StrategyTradeItem * pos = 0);
	//所有未平仓的部分都需要重新挂单(先撤，再挂)
	virtual void ChangeClosePrice(E15_StrategyBundle * ins,E15_Id * open_id,const TradeUUID2 * uuid,long long order_price,E15_StrategyTradeItem * pos = 0);

	void ReOrder(E15_StrategyBundle * bundle,E15_Id * handler_id,const TradeUUID2	*uuid,const E15_StrategySignal * info);

	virtual void Init(E15_StrategyPlugin * plugin);
	virtual const char * GetIdentify() {return "mgr";};
	E15_StrategyPosRef  * PeekRef(E15_Id * id);

	virtual void Open(E15_StrategyBundle * bundle,long long order_price,int direct,int volume);	//对价开仓，不关心任务，无关联平仓，
	virtual void Close(E15_StrategyBundle * bundle,long long order_price,int direct,int volume);	//对价平仓，不关心任务
	virtual void Notify(E15_StrategyBundle * bundle,const char  * json,long json_len);	//插件向admin发送一些配置信息

	virtual void MarkInfo(E15_StrategyBundle * bundle,DiaMarkInfo * info,const char  * json,long json_len);	//显示标记，可以是文字或者线、园、组合图形等
	virtual void MarkInfo(E15_StrategyBundle * bundle,DiaMarkInfo * info,E15_String * json);
	virtual void MarkInfo(E15_StrategyBundle * bundle,DiaMarkInfo * info,E15_Value * json); //mode:0删除，1新增，2：修改,record，是否需要记录

public:
	E15_StrategyPosMgr(long strategy_id);
	virtual ~E15_StrategyPosMgr();

	virtual int IsDisableOpen(E15_StrategyBundle * bundle,int Direct, unsigned int overweight);//需要提前判断时
	virtual int IsDisableOpen(E15_StrategyBundle * bundle,const TradeUUID2 * uuid);//开仓时判断

	long long ListPosById( int (*OnPos)(E15_StrategyTradeItem * pos,void * cbdata),void * cbdata, const char * id_filter);
	long long ListPosByProduct( int (*OnPos)(E15_StrategyTradeItem * pos,void * cbdata),void * cbdata, const char * p_filter);

	long long ResetPosById(const char * id_filter);

	E15_Lock lock;
	E15_Pool *res;
	long strategy_id;
	E15_TradeRecord  * m_record; //交易记录

	long long total_profit;

	//在策略层面作开仓配置管理，可以统一策略的行为。避免每个账户还要单独设置。
	E15_TradeLimit 	* limit;
	E15_String errmsg;

	E15_String uuid_fmt;
	E15_String price_str;
	E15_String close_price;

	TradeVolumeParams vol_params;

private:
	int GetTradeLimit(E15_StrategyBundle * bundle,const TradeUUID2 * uuid);
	int GetTradeLimit(E15_StrategyBundle * bundle,int Direct, unsigned int overweight,const TradeUUID2 * uuid);//需要提前判断时

};

#endif
