#ifndef _Admin_Data_H_
#define _Admin_Data_H_

#include "E15_map.h"
#include "E15_value.h"
#include "E15_zip.h"
#include "stock_data.h"

#include "E15_queue.h"
#include "E15_tree.h"

#include "trade_limit.h"
#include "instrument_mgr.h"

#include "E15_pool.h"

#include "E15_db_module_api.h"

//用于在m_station 中获取对象

//服务器对象
enum  AdminItem_Type
{
	AdminItem_Type_Hash = 0,	//用来获取服务器类型
	AdminItem_Type_Trade,		//交易服务器
	AdminItem_Type_Strategy,	//策略服务器
	AdminItem_Type_Dia,			//图表服务器
	AdminItem_Type_Quote,		//实时行情服务器
	AdminItem_Type_History,		//历史行情服务器
	AdminItem_Type_StrategyId,	//策略管理对象
	AdminItem_Type_User			//账户管理对象
};

//udp 连接对端类型
#define RemoteType_Unknown 0	//未知
#define RemoteType_UE 1			//配置管理終端
#define RemoteType_Trade 2		//交易終端
#define RemoteType_Strategy 3	//策略服务服务器
#define RemoteType_User 4		//账户
#define RemoteType_Dia 5		//图表
#define RemoteType_Quote 6		//行情
#define RemoteType_History 7	//历史数据

class StrategyAdminItem;
class TradeAdminItem ;
class SubscribeAccountItem;
class AppRef;
class E15_ServiceInfo;
class UserAdminItem;

class AdminStationItem : public E15_QueueItem
{
public:
	int 		type; //交易服务器，客户端（app),策略服务器,行情服务器。。。
	E15_Id		station_id; //1个交易服务器
	E15_String	station_name;
	E15_String	login_name;
	E15_ServiceInfo * info;
	unsigned int N;
	struct
	{
		char force_notify;
		char remove_flag;
	};
	AdminStationItem(){force_notify = 0;type = 0;remove_flag = 0;}
	virtual ~AdminStationItem(){};
};

class AppItem : public AdminStationItem
{
public:
	E15_Id id;

	UserAdminItem * user;		//当前管理的账户
	StrategyAdminItem * strategy;//当前选中的策略

	E15_Tree    m_ins; //订阅行情的合约列表管理

	AppRef * ref_by_trade;
	AppRef * ref_by_strategy;
	AppRef * ref_by_account;

	AppRef * ref_dia;	//订阅K线

	int is_subscribe_pos;
	int is_web;

    E15_DB_Module_ReqBase dbreq;	

	void UnSubscribeDepth(const char * id);
	void SubscribeDepth(const char * id,InstrumentQuoteInfo * price);

	void UnSubscribeTradeDepth(UserAdminItem * t);
	void SubscribeTradeDepth(UserAdminItem * t);

	AppItem();
	virtual ~AppItem();
};


class AppRef : public E15_QueueItem
{
public:
	AppItem * ue;
public:
	AppRef(AppItem * item){ue = item;};
	virtual ~AppRef(){};
};

class SubscribeAccountItem : public E15_QueueItem
{
public:
	AppItem * ue;

public:
	SubscribeAccountItem();
	virtual ~SubscribeAccountItem();
};


class TradeAdminItem : public AdminStationItem
{
public:
	E15_Queue * m_users;//

	E15_Intmap m_hash;

	TradeAdminItem();
	virtual ~TradeAdminItem();

	UserAdminItem * FindUser(E15_Id * id);
	void LoadUser(E15_String * data,E15_Tree * tree);
	void LoadUser(E15_Value * user,E15_Tree * tree);
public:
	void OnOffline();
};

class StrategyAdminItem : public AdminStationItem
{
public:
	unsigned long m_strategy_id;
	E15_Tree	m_ins_map; //0:策略持仓，1：账户持仓，用于权益计算
	E15_Queue  * m_app_list; //

	E15_Queue   *m_ins_list;	//策略开仓后对应的合约分组
	E15_Queue   *m_pos_list;

	E15_Value  m_strategy_list_v;
	E15_Value  m_pos_cache_v;

	double m_money[3];

	int is_money_change;

	int m_magnification; //价格放大倍数

	E15_String * strategy_info;

	E15_Queue   *m_account_pos; //账户持仓
	E15_Value trade_pos_cache;

	E15_String strategy_id_str;

	StrategyAdminItem();
	virtual ~StrategyAdminItem();

};




class UserAdminItem : public StrategyAdminItem
{
public:
	E15_Id user_id;

	TradeAdminItem * trade_server;
	E15_TradeLimit * strategy_set;
	E15_Value  m_limit_cache_v;

	unsigned long m_init_money; //初始资金

	double   m_base_money;	//权益金基础
	double   m_frozen; 		//冻结
	long long  m_profit;	//平仓盈亏
	double  m_charge;	//平仓盈亏

	int status ;		//柜台连接状态

	UserAdminItem(TradeAdminItem * trade);
	virtual ~UserAdminItem();

};

class UserAdminItemRef : public E15_QueueItem
{
public:
	UserAdminItem * user;

public:
	UserAdminItemRef();
	virtual ~UserAdminItemRef();

};

class E15_Service;
class E15_ServiceCmd;

typedef struct ForwardStrategySigInfo
{
	E15_Service * service;
	E15_ServiceCmd * cmd;
	E15_String * json;
}ForwardStrategySigInfo;


#endif
