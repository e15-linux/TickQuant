#ifndef __Strategy_Triger_H
#define __Strategy_Triger_H

#include "E15_strategy.h"
#include "E15_service.h"

#include "trade_limit.h"

class E15_StrategyOrderHelper : public E15_StrategyTriger
{
public:
	E15_StrategyOrderHelper(E15_Service * _server);
	virtual ~E15_StrategyOrderHelper();

public:
	virtual E15_Id  OpenTask(E15_StrategyBundle * bundle,const TradeUUID2	*uuid,const E15_StrategySignal * info,DiaType * dt = 0,E15_StrategyTradeItem * pos = 0);
	virtual int  CloseTask(E15_StrategyBundle * bundle,E15_Id * handler_id,const TradeUUID2	*uuid,const E15_StrategySignal * info,DiaType * dt = 0,E15_StrategyTradeItem * pos = 0);
	virtual void  CancelOpen(E15_StrategyBundle * bundle,E15_Id * handler_id,const TradeUUID2*req_id,E15_StrategyTradeItem * pos = 0);

	virtual unsigned int Close(E15_StrategyBundle * bundle,E15_Id * open_id,const TradeUUID2 * uuid,long long order_price,int volume,int mode,E15_StrategyTradeItem * pos );
	//撤销所有平仓挂单
	virtual void CancelClose(E15_StrategyBundle * ins,E15_Id * open_id,const TradeUUID2 * uuid,E15_StrategyTradeItem * pos );

	//更改挂单价格(撤单，重挂)
	virtual void ChangeOpenPrice(E15_StrategyBundle * ins,E15_Id * open_id,const TradeUUID2 * uuid,long long order_price,E15_StrategyTradeItem * pos );
	//所有未平仓的部分都需要重新挂单(先撤，再挂)
	virtual void ChangeClosePrice(E15_StrategyBundle * ins,E15_Id * open_id,const TradeUUID2 * uuid,long long order_price,E15_StrategyTradeItem * pos );

	virtual const char * GetIdentify();

	virtual void Open(E15_StrategyBundle * bundle,long long order_price,int direct,int volume);	//对价开仓，不关心任务，无关联平仓，
	virtual void Close(E15_StrategyBundle * bundle,long long order_price,int direct,int volume);	//对价平仓，不关心任务
	virtual void Notify(E15_StrategyBundle * bundle,const char  * json,long json_len);	//插件向admin发送一些配置信息

	virtual int IsBackTest();
	virtual void MarkInfo(E15_StrategyBundle * bundle,DiaMarkInfo * info,const char  * json,long json_len);	//显示标记，可以是文字或者线、园、组合图形等
	virtual void MarkInfo(E15_StrategyBundle * bundle,DiaMarkInfo * info,E15_String * json);
	virtual void MarkInfo(E15_StrategyBundle * bundle,DiaMarkInfo * info,E15_Value * json); //mode:0删除，1新增，2：修改,record，是否需要记录
private:
	E15_Service * server;
	unsigned  int close_index;
};

#endif
