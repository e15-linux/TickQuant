#ifndef __Engine_Item_H
#define __Engine_Item_H

#include "E15_log.h"

#include "broker_engine.h"


class User_Handler ;

class UserHandlerRef;

class  E15_BrokerApi
{
public:
//	E15_Dispatch * dp;

	E15_QuoteApi	*	m_quote;
	E15_TradeApi 	* 	m_trade;
	E15_InstrumentApi * m_ins;	//合约列表查询api

	E15_String m_apiname;
	E15_String m_broker;
	E15_String m_Account;
	//期货公司名称
	E15_String m_broker_name;
	E15_String m_username;

	E15_Id userid;

	E15_Log * log ;

	UserHandlerRef * trade_ref;
	E15_TradeCallback * trade_callback;

	UserHandlerRef * ins_ref;
	E15_InstrumentCallback * instrument_callback;

	UserHandlerRef * quote_ref;
	E15_QuoteCallback * quote_callback;

	E15_String m_quote_broker; //行情对应的broker (当行情和交易非同一个账户的情况下)

public:
	E15_BrokerApi();
	~E15_BrokerApi();

};

typedef union
{
	struct
	{
		ExchangeTimeStamp m_CFFEX_time; //中金所的校对时间点
		ExchangeTimeStamp m_SHFE_time; 	//上期所的校对时间点
		ExchangeTimeStamp m_DCE_time; 	//大商所的校对时间点
		ExchangeTimeStamp m_CZCE_time; 	//郑商所的校对时间点
		ExchangeTimeStamp m_INE_time;	//能源交易
		ExchangeTimeStamp m_GFEX_time;	//能源交易
		ExchangeTimeStamp m_other_time;	//新增未知
	};
	ExchangeTimeStamp all[7];
}TimeStampGroup;

ExchangeTimeStamp * GetTimeStamp(TimeStampGroup * tg,int ExchangeId );

struct BatchSubscribeInfo;
class E15_TradeTriger;

class E15_BrokerEngineItem : public E15_Object
{
public:
	E15_Id id;

	E15_Queue * trade_users;	//所有使用该交易引擎的用户（合约列表和状态广播）
	E15_Queue * instrument_users;

	E15_InstrumentCache * m_cache;
	E15_InstrumentStore * m_store; //
	unsigned int trading_day;

	int IsLoginTime(unsigned int day, unsigned int ms);
	E15_TradeApi * CreateTrade(User_Handler * user,const char * path,E15_BrokerApi * cb);
	E15_QuoteApi * CreateQuote(User_Handler * user,E15_BrokerApi * cb);

	int QueryInstrument(unsigned int day,E15_InstrumentApi *,E15_InstrumentCallback * cb);

//	const char * auth_type;
	const char * api_name;
	const char * api_path;

	//当前用来做合约查询的api
	E15_InstrumentApi * ins_api;
	//当前用来接收行情的api
	E15_QuoteApi * quote_api;
	E15_InstrumentCallback * instrument_callback;

	void doCheckTime(unsigned int day,unsigned int t);
	void doUpdateDominant();
	void OnQuoteDisconnected();
	void OnQuoteConnected();
	void OnQuoteLoginOk(unsigned int day,unsigned int time,int day_is_change);
	E15_Queue * depth_cache;
	E15_BrokerEngine *engine;
public:
	E15_QIF_Instrument * OnDepth(E15_QIF_Instrument * ins,E15_QIF_DepthData * depth,int qs = 0);
	E15_QIF_Instrument * OnInstrumentStatus(const char * id,int status ,unsigned int day,unsigned int time,int &flag,int cache = 0);
	E15_QIF_Product * OnProductStatus(const char * id,int status,unsigned int day,unsigned int time,int &flag,int cache = 0);
	E15_Queue * OnInstrumentQueryFinish(unsigned int day,E15_TradeTriger * triger);
	int CheckDiscard(E15_ContractInfo * info);

	long ReSubscribeMd(E15_QuoteApi * api,int force);
	void SubscribeMd(E15_QuoteApi * api,E15_QIF_Product * p,int force,BatchSubscribeInfo * bsi = 0);
	void SubscribeMd(E15_QuoteApi * api,E15_QIF_Instrument * ins,int force,BatchSubscribeInfo * bsi = 0);

	E15_QIF_DepthData * OnDepth(E15_QIF_Instrument * ins,E15_String *& depth,int qs);
public:
	E15_BrokerEngineItem(TimeStampGroup * tg,const char * api,const char * trade_so,const char * quote_so,const char * auth = 0);
	virtual ~E15_BrokerEngineItem();

private:
	ExchangeTimeStamp * TimeSynchronous(E15_QIF_Product * p,unsigned int t,unsigned t_local,long diff);

private:
	unsigned int query_day;

	E15_Tree     status_cache_map;
	E15_Queue * status_cache;
	int is_login_time; //当前是否可交易时间 ,从可交易切换到不可交易时，进行主力计算

	//抢单对时用的
	TimeStampGroup * m_time_stamp;
	unsigned int m_ins_req_day;

	int quote_relogin_flag;
};

#endif
