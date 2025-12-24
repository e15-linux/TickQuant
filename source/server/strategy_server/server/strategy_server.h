#ifndef __Strategy_Server_H
#define __Strategy_Server_H

#include "E15_zip.h"
#include "E15_service.h"
#include "E15_strategy.h"


class E15_StockModuleBundle;

class E15_StrategyServer: public E15_Service
{
public:
	E15_StrategyServer(E15_Ini * inf );
	virtual ~E15_StrategyServer();

	virtual int OnOpen(E15_ServiceInfo * info, E15_String *& json);
	virtual int OnClose(E15_ServiceInfo * info);
	virtual void OnRequest(E15_ServiceInfo * info, E15_ServiceCmd * cmd, E15_String *& data);
	virtual void OnResponse(E15_ServiceInfo * info, E15_ServiceCmd * cmd, E15_String *& data);
	virtual void OnNotify(E15_ServiceInfo * info, E15_ServiceCmd * cmd, E15_String *& data);
	virtual void OnSelfCall(E15_ServiceInfo * info,E15_ServiceCmd * cmd,E15_Object * data);
	virtual void OnRegister(E15_ServiceBus * self_info,E15_ServiceInfo * domain_info);
	virtual void OnStart(E15_ServiceBus * self_info);
	unsigned int m_trade_date;

	E15_StockModuleBundle * m_modules;

	unsigned int strategy_id;

	virtual void OnTimer(E15_ServiceInfo * info,E15_TimerInfo*ti,E15_ServiceCmd * cmd,E15_String *& data);
	void do_DiaData( E15_String *& s,int history = 0);

public:
	void doTradeReq(E15_ServiceCmd * cmd,E15_String * json);
	void PrintProduct();

private:
	void OnDiaNotify(E15_ServiceInfo * info, E15_ServiceCmd * cmd, E15_String *& data);

private:
	void Admin_BuildPosList(E15_Value * json);
	E15_Value json_buffer;

	void Admin_ClosePos(E15_Id * id,E15_String * json);
	void Admin_ReOrder(E15_Id * id,E15_String * json);
	void Admin_ReOrderByType(int type,E15_String * json);

private:

	E15_Id admin_gw;
	int admin_port;

	unsigned int node_N ;
private:
	E15_Queue * trader_server_list;
	E15_Queue * print_q;
	E15_Ini * g_inf ;

	int zip_method;
	E15_Zip m_unzip;
	E15_String m_unzip_buffer;
	//主力计算
	E15_Id check_dominant_timer; //每秒
	int 	check_dominant_flag; //是否需要计算主力
	int 	force_check_dominant;

	void OnServerDepth(E15_QIF_Instrument * ins,E15_String * &json,int history_flag);
	void OnZipDepth(E15_QIF_Instrument * ins,E15_String * &json,int history_flag);

	int stop_flag;
	E15_Id  quote_net_id;
	E15_Id  dia_net_id;
	E15_Id  history_net_id;
	E15_Id task_req_user;

	E15_String  ins_cache_data;
};

class TradeServerID : public E15_QueueItem
{
public:
	E15_Id   id;
};

extern E15_Id g_proxy;

#endif
