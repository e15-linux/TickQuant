#ifndef __Module_Handler_H
#define __Module_Handler_H

#include "E15_dispatch.h"
#include "E15_trade.h"
#include "E15_pool.h"
#include "E15_map.h"
#include "E15_zip.h"

#include "engine_item.h"
#include "engine_mgr.h"
#include "user_data.h"
#include "broker_msg.h"
#include "instrument_mgr.h"

class Trade_Handler;
class Quote_Handler;

struct TradeModuleUserMgrDatas
{
	E15_Strmap hash;
	E15_Pool *res;//所有用户的
	E15_Queue * list;
	E15_Dispatch * dp;
};

class TradeModuleHandler : public E15_DispatchHandler
{
public:
	TradeModuleHandler(E15_Dispatch * dispatch);
	virtual ~TradeModuleHandler();

	ModuleShare m_share;

	void doInitInstrument(E15_QIF_Instrument * ins);
protected:
	virtual long OnMessage(E15_Msg * msg);

private:
	long Init(E15_Msg * msg);
	long Start(E15_Msg * msg);
	void Stop(E15_Msg * msg);
	long AddUser(E15_Msg * msg);

private:
	long doNetMsg(E15_Msg * msg);		//通过网络发布的请求消息

	long doModuleMsg(E15_Msg * msg);	//应用程序内请求
	long doDriverMessage(E15_Msg * msg);	//应用程序内请求
	long doApiMessage(E15_Msg * msg);	//应用程序内请求
	long doTaskMessage(E15_Msg * msg);	//应用程序内请求

	long doTradeMessage(E15_Msg * msg);		//交易消息
	long doEngineInsMessage(E15_Msg * msg);	//合约列表消息
	long doEngineQuoteMessage(E15_Msg * msg);	//行情消息

	long (TradeModuleHandler::*handler_list[E15_Broker_Msg_Category_Max])(E15_Msg *);

	void call_user_handler(E15_Msg *,void (User_Handler::*hf)(E15_Msg *));
	void call_trade_handler(E15_Msg *,void (Trade_Handler::*hf)(E15_Msg *));
//	void call_quote_handler(E15_Msg *,void (Quote_Handler::*hf)(E15_Msg *));

	void doUserCheckDepth(E15_QIF_Instrument * ins,E15_QIF_DepthData * old);

protected:
	TradeModuleUserMgrDatas m_users;
	//完整的参数传递
	User_Handler * AddUser(E15_BrokerEngineItem * engine,E15_BrokerEngineItem * quote_engine,const char * group,const char * username,long init_money, const char * api,const char * broker_id,const char * user,const char * pwd,const char * ms = "主席",const char * auth_key = "CFFT");
	//从配置文件中加载
	User_Handler * AddUser(const char * user,const char * group,int quote_only);
	User_Handler * FindUser(E15_Id * user_id);
private:

	void doSyncInstrument(E15_Value * s );
	int doOnDepth(E15_BrokerEngineItem * engine,E15_QIF_DepthData * depth,int is_settlement);
	struct
	{
		E15_QuoteApi	  * api;
		E15_QuoteCallback * cb;
		E15_BrokerEngineItem * engine;
		unsigned int day;
	}DefQuote;

	E15_BrokerEngineMgr m_engine;

	E15_Queue * m_login_delay; //用户登录排队
	E15_Id		m_check_timer;
	int m_is_init;

	E15_BrokerEngineItem * get_engine_by_full(const char * api_full);

	unsigned long m_depth_group_seq;
	unsigned long m_depth_group_cur;
	unsigned long m_depth_group_cnt;
};

#endif
