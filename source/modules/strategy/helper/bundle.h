#ifndef __Bundle_H
#define __Bundle_H

#include "E15_strategy.h"
#include "E15_strategy_module.h"

class E15_StrategyBundleObj : public E15_StrategyBundle //策略运行时，信号触发，合约与策略对象的关联
{
public:
	E15_StrategyBundleObj(E15_StrategyPluginObj * obj,E15_QIF_Instrument * ins);
	virtual ~E15_StrategyBundleObj();

	virtual void SetData( void * data,void (*del_func)(void *));
	virtual void SetThreadHash(long hash);
	virtual TradeTimeType CheckTimeStatus(const MarketDepthBase2 *base);

	StrategyTradeLimit m_limit;
	E15_StrategyProductGroup m_group;
	E15_Strategy_ProductGroupInfo  group_info;
	E15_StrategyPuginGroupInfo  	group_data;
	E15_StrategyProductVolume  total_volume;
	StrategyTradeDisableOpen  disable_open;
	ProductBundleMember       product_bundle;
private:
	void (*del_func)(void *) ;

};

#endif
