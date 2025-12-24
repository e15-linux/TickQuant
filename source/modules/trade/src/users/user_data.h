#ifndef __User_Data_H
#define __User_Data_H

#include "E15_queue.h"
#include "E15_map.h"
#include "E15_pool.h"

#include "E15_trade_api.h"
#include "trade_record.h"
#include "trade_limit.h"

#include "engine_item.h"
#include "stock_data.h"

class E15_BrokerApi;

class E15_UserTradeData
{
public:
	void Clear();
	void Init(int quote_only = 0);
	E15_TradeRecord * trade_record;
	E15_Queue *m_tasks; //所有的开仓任务
	E15_Queue * position;	//所有持仓
	

	E15_Strmap * m_order_hash;
	E15_Queue * m_orders; 		//当前挂单信息();用来做撤单操作

	E15_TradeLimit * m_limit;
	TradeStatistic statistic;

	long m_FrozenMoney;

public:
	E15_UserTradeData();
	~E15_UserTradeData();
};

class User_Handler;
class UserHandlerRef : public E15_QueueItem
{
public:
	User_Handler * user;
	E15_BrokerApi * callback;
	union
	{
		E15_InstrumentApi * instrument;
		E15_TradeApi * trade;
		E15_QuoteApi * quote;
	};
	int type ;

public:
	UserHandlerRef();
	virtual ~UserHandlerRef();
};


class InstrumentUserInfo
{
public:
	InstrumentUserInfo();
	virtual ~InstrumentUserInfo();

public:
	E15_QIF_Instrument * app_ins;	//应用层的对象
	E15_BrokerEngineItem * engine;  //对应的交易引擎
	E15_Pool 	*		 users;	//每个用户对应一个数据对象
};

void Del_InstrumentUserInfo(void * );

class ProductUserDataBundle : public E15_Object
{
public:
	const char * id;	
	E15_Tree ins_list;//品种下的合约信息
	E15_QIF_RateParams rate;
	E15_QIF_Margin     margin;
	E15_QIF_Charge     charge;
	// memset(&margin,0,sizeof(margin));
	// memset(&charge,0,sizeof(charge));
	// rate.margin = &margin;
	// rate.charge = &charge;

	ExchangeBaseInfo * exchange;
	int query_tring;
public:
	ProductUserDataBundle(){
		query_tring = 0;
		rate.charge = &charge;
		rate.margin = &margin;
	};
	~ProductUserDataBundle(){};
};

class InstrumentUserDataBundle : public E15_Object
{
public:
	User_Handler * h;
	E15_Id UserId;
	E15_QIF_Instrument * ins;

	InstrumentTradeInfoByUser info;
	InstrumentTradeInfo * trade_obj;
	E15_QIF_RateParams rate;
	E15_QIF_Margin     margin;
	E15_QIF_Charge     charge;
	// memset(&margin,0,sizeof(margin));
	// memset(&charge,0,sizeof(charge));
	// rate.margin = &margin;
	// rate.charge = &charge;

	int query_tring;
public:
	InstrumentUserDataBundle(User_Handler * h);
	virtual ~InstrumentUserDataBundle();

	virtual void Reset();
};

class InstrumentUserDataBundleRef : public E15_QueueItem
{
public:
	InstrumentUserDataBundleRef(InstrumentUserDataBundle * b)
	{
		bundle = b;
		day.margin = 0;
		day.commision = 0;
	}
public:
	struct
	{
		unsigned long margin;
		unsigned long commision;
	}day;
	InstrumentUserDataBundle * bundle;
};

class E15_TradeTriger;
class E15_TradeUserHelper;

typedef struct ModuleShare
{
	int exit_flag ;
	TimeStampGroup stamp;
	E15_TradeTriger * triger;
	E15_Dispatch * dp;
	int quote_only;
	E15_Id broadcast;
	E15_Id api;
	E15_Id task;
	E15_Id driver;

	E15_Tree instruments; //快速搜索合约的接口(系统中可能有多个engine存在的情况)
	E15_String price_str[3];
	E15_String arbitrage;

	E15_Queue * users;
	void doFollowedOpen(E15_TradeUserHelper * user,E15_QIF_Instrument * ins,int vol ,int dir);
	void doFollowedClose(E15_TradeUserHelper * user,E15_QIF_Instrument * ins,int vol ,int dir );
}ModuleShare;

#endif


