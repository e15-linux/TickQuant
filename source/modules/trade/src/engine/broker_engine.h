#ifndef __Broker_Engine_H
#define __Broker_Engine_H

#include "E15_queue.h"
#include "E15_trade_api.h"

#include "instrument_mgr.h"

class Broker_Handler;

class E15_BrokerEngine : public E15_QueueItem
{
public:
	const char * api_name;
	const char * api_path;
public:
	E15_BrokerEngine();
	virtual ~E15_BrokerEngine();

	int isInitOk();
	int Init(const char * api,const char * trade_so,const char * quote_so,const char * version = "api");

	E15_TradeApi * CreateTrade(const char * path);
	E15_QuoteApi * CreateQuote(const char * path);

	int AdjustDepth(E15_ContractInfo * ins,MarketDepthData2 * depth,const MarketDepthData2 * pre_tick);

	E15_QuoteApiMgr * quote_mgr;
	E15_TradeApiMgr * trade_mgr;
private:

	void * 	m_quote_handler; //行情插件
	void * 	m_trade_handler; //交易插件

	int m_init;
	E15_String m_path;
	E15_String m_api;

};

#endif
