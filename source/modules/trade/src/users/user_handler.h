#ifndef __User_Handler_H
#define __User_Handler_H

#include "E15_dispatch.h"
#include "E15_log.h"
#include "E15_queue.h"

#include "instrument_mgr.h"

class Trade_Handler;
class E15_TradeUserHelper;
class E15_BrokerEngineItem;
struct ModuleShare;

class User_Handler : public E15_QueueItem
{
public:
	E15_TradeUserHelper * m_user;
	Trade_Handler 		* m_trade;

	E15_String m_quote_addr_type;
	E15_String m_trade_addr_type;
public:
	User_Handler();
	virtual ~User_Handler();

	void Start();
	void Stop();

	void Init(ModuleShare * m,unsigned int user_index,E15_Id *userid,const char * group,const char * username,long init_money = 0); //初始化
	//交易和行情可以是不一样的api和账号
	void InitTrade(E15_BrokerEngineItem * engine,const char * broker_id,const char * user,const char * pwd,const char * ms = "主席",const char * auth_key = "CFFT");
	void InitQuote(E15_BrokerEngineItem * engine,const char * broker_id,const char * user,const char * pwd,const char * ms = "主席");

	void OnNewInstrument(E15_QIF_Instrument * ins) ;
	void OnCheckTimer(unsigned int day,unsigned int t);

public:
	void OnDriverMsg(E15_Msg * msg );
	void OnAppMsg(E15_Msg * msg );
};

typedef void (User_Handler::*User_OnMsg)(E15_Msg * msg);

#endif
