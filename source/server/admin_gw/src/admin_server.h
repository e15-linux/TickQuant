#ifndef _TradeAdminServer_H_
#define _TradeAdminServer_H_

#include "E15_service.h"
#include "E15_ini.h"
#include "E15_zip.h"

#include "admin_data.h"
#include "price_info.h"

#include "E15_db_module_api.h"
#include "db_callback.h"

#include "DiaTypeMap.h"

class PriceNotifyTimer;
class StrategyPositionItem;

struct InstrumentPrice
{
	PriceMgr price;
	E15_InstrumentCache * cache;
};

class TradeAdminServer : public E15_Service
{
public:
	TradeAdminServer();
	virtual ~TradeAdminServer();

	virtual int OnOpen(E15_ServiceInfo * info,E15_String *& json);
	virtual int OnClose(E15_ServiceInfo * info);
	virtual void OnRequest(E15_ServiceInfo * info,E15_ServiceCmd * cmd,E15_String *& data);
	virtual void OnResponse(E15_ServiceInfo * info,E15_ServiceCmd * cmd,E15_String *& data);

	virtual void OnNotify(E15_ServiceInfo * info,E15_ServiceCmd * cmd,E15_String *& data);

	virtual void OnSelfCall(E15_ServiceInfo * info,E15_ServiceCmd * cmd,E15_Object *  obj);
	virtual void OnTimer(E15_ServiceInfo * info,E15_TimerInfo*ti,E15_ServiceCmd * cmd,E15_String *& data);

	virtual void OnStart(E15_ServiceBus * self_info);

public:
	int AdminNotifyDepth(AppItem * ue ,int force = 0);

	int Start(E15_Socket * sock,const char * inifile);
	void Stop();

private:	//gw admin for ue
	int AdminNotifyAccount();

	void doSubscribeDepth(AppItem * ue,StrategyAdminItem * admin);
	void doUnSubscribeDepth(AppItem * ue,StrategyAdminItem * admin);

	void HandTradeItemChange(AppItem * u,const char * id,long strategy_id);
	void HandStrategyItemChange(AppItem * u,const char * id);

	void OnSubscribeAccount(AppItem * u);

	void NofityAllApp(E15_ServiceCmd * cmd,const char * data,int len);
	void NofityAllApp(E15_ServiceCmd * cmd,E15_Value * v);

	int on_user_change(UserAdminItem * admin,AppItem * ue);
	int on_strategy_change(StrategyAdminItem * admin,AppItem * ue);

	void NotifyUserPosition(UserAdminItem * admin);

	void ClearPosition(AppItem *ue, E15_ServiceCmd * cmd, E15_String * json_data);
	void doClearStrategyPosition(StrategyAdminItem * admin);
	void doClearTradePosition(StrategyAdminItem * admin);

	void BatchReOrder(AppItem * ue,unsigned int strategy_id,int type ,const char * filter,int len);


private:  // for trade
	void OnOpenTrade(E15_ServiceInfo * info,E15_String *& json);

	void HandleTradeInfo(StrategyAdminItem * admin,E15_Value * vt,int close_flag);
	void HandlePosInfo(UserAdminItem * admin,E15_String * json);
	int CalcMoney(UserAdminItem * admin,int force);
	void ForwardPosRemove(E15_Id * id,E15_ServiceCmd * cmd,E15_String * data);

	void BuildAcountPositionCache(StrategyAdminItem * admin);

	StrategyPositionItem * FindUserPos(UserAdminItem * admin,const char * ins,TradeUUID2 * uuid);

private: // for strategy
	void OnOpenStrategy(E15_ServiceInfo * info,E15_String *& json);

	int HandleTradeInfo(E15_Id * resid,StrategyAdminItem * admin,E15_String * data,int close_flag,E15_Value * notify_data = 0);
	void BuildStrategyServerInfoCache();
	void NotifyStrategyServerList();

	E15_Value strategy_server_info_v;

	void BuildStrategyPositionCache(StrategyAdminItem * admin );


private:
	void OnDepth(E15_ServiceInfo * info,E15_ServiceCmd * cmd,E15_String *& data);
	void doNotify(int flag );

	E15_Tree m_station; //所有外部连接的节点,策略服务器，交易服务器
	E15_Value m_trader_info; //在线交易服务器
	E15_Queue * m_strategy;

	E15_Queue * m_trade;
	E15_Queue * m_ue;

	E15_String * m_instrument;//合约列表

	E15_String m_admin_account;

	E15_Value  m_vt;
	E15_Value  m_ins_json;
	E15_Zip m_unzip;
	int unzip_method;

	E15_TradeLimit * strategy_set; //平台策略列表
	E15_Value m_strategy_list_v;

	E15_String m_account_cache;
	E15_Value  m_account_json;
	int accont_cache_cnt;

	int BuildAccountInfo(TradeAdminItem * trade,E15_Value * s,int force = 0);
	void BuildAccountInfo(int force = 0);
	void PrintAccountInfo();

	int BuildDepthInfo(E15_String *s);

	InstrumentPrice m_price;

	E15_Queue * m_price_ref;
	E15_Queue * m_notify_account;

private: //for template var or cache
	E15_ServiceCmd cmd;

	E15_Id   			m_timer_id;

private:
	E15_Zip   zip;
	E15_String *zip_buff;
	E15_Value value_buf;

private:	//gw admin for ue
	E15_Tree web_hash;
	void do_web_request(E15_ServiceInfo * info,E15_ServiceCmd * cmd,E15_Object * o);
	void OnOpenWeb(E15_Id * web_id);
	void OnCloseWeb(E15_Id * web_id);
	
	void NotifyUE(AppItem * ue,  E15_ServiceCmd * cmd, E15_Value * v, int safe_flag = 0);
	void NotifyUE(AppItem * ue,  E15_ServiceCmd * cmd, const char * data, int len, int safe_flag = 0);
	

	AppItem * GetWeb(E15_Id * web_id);
	AppItem * FindWeb(E15_Id * web_id);
	AppItem * RemoveWeb(E15_Id * web_id);
private:
	void do_ue_request(AppItem * ue,E15_ServiceInfo * info,E15_ServiceCmd * cmd,E15_String * data);

	//图表数据缓存，用来显示开仓信息
	E15_Value dia_finish;

	//历史数据读写,全异步
	E15_DB_Module * db_module;
	E15_DB_Module_ReqBase dbreq;	

	DBCallbackHelper db_cb;	

	void InitDB(E15_Service * service);

private:
	void do_Strategy_Notify(StrategyAdminItem * strategy_item,E15_ServiceInfo * info,E15_ServiceCmd * cmd,E15_String *& data);
	void do_Trade_Notify(TradeAdminItem * strategy_item,E15_ServiceInfo * info,E15_ServiceCmd * cmd,E15_String *& data);

private:
	void do_Dia_Notify(E15_ServiceInfo * info,E15_ServiceCmd * cmd,E15_String *& data);
	int HandleReqHistory(E15_ServiceInfo * info,E15_ServiceCmd * cmd,E15_String *&  json,E15_HttpEmbed * http );
	E15_Zip					m_zip;
	DiaTypeMap m_desc;

	E15_String 			m_unzip_buffer;
	E15_String			m_diagram_info;
	int diagram_info_zip_method;

	E15_String dia_json;
	int dia_type; //1,本地配置，0,图表服务器同步	

private:
	void do_Quote_Notify(E15_ServiceInfo * info,E15_ServiceCmd * cmd,E15_String *& data);
	E15_String depth_notify_data;

	StrategyAdminItem * by_strategy_id( long long id);

private:
	E15_Id history_net;
	E15_Id quote_net;
	E15_Id dia_net;
	E15_Id strategy_net;
};


#endif /* TradeAdminServer_H_ */
