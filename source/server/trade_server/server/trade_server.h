#ifndef __Trade_Server_H
#define __Trade_Server_H

#include "E15_zip.h"
#include "E15_ini.h"
#include "E15_service.h"
#include "E15_trade.h"

#include "dia_base.h"

#include "trade_server_msg.h"

class E15_StockModuleBundle;
class E15_TradeServer;
class TS_TaskItem;

typedef void (E15_TradeServer::*doSelfCall)(E15_ServiceCmd * cmd,E15_Object *  obj);


struct TradeServerPrintString
{
	E15_String buy_price_str ;
	E15_String sell_price_str;

	E15_String profit_buy;
	E15_String profit_sell;

	E15_String buy;
	E15_String sell;
};

class E15_TradeServer: public E15_Service
{
public:
	E15_TradeServer(E15_Ini * inf );
	virtual ~E15_TradeServer();

	virtual int OnOpen(E15_ServiceInfo * info, E15_String *& json);
	virtual int OnClose(E15_ServiceInfo * info);
	virtual void OnRequest(E15_ServiceInfo * info, E15_ServiceCmd * cmd, E15_String *& data);
	virtual void OnResponse(E15_ServiceInfo * info, E15_ServiceCmd * cmd, E15_String *& data);
	virtual void OnNotify(E15_ServiceInfo * info, E15_ServiceCmd * cmd, E15_String *& data);
	virtual void OnSelfCall(E15_ServiceInfo * info,E15_ServiceCmd * cmd,E15_Object *  obj);
	virtual void OnRegister(E15_ServiceBus * self_info,E15_ServiceInfo * domain_info);
	virtual void OnStart(E15_ServiceBus * self_info);

	virtual void OnTimer(E15_ServiceInfo * info,E15_TimerInfo*ti,E15_ServiceCmd * cmd,E15_String *& data);

	unsigned int m_trade_date;

	E15_StockModuleBundle * m_modules;

	void OnArbitrageDepth(E15_QIF_Instrument * ins);
private:

	long doAdminMsg(E15_ServiceInfo * info, E15_ServiceCmd * cmd, E15_String *& data);
	void Admin_BuildPosList();
	E15_String json_buffer;

	void Admin_ClosePos(E15_Id * id,E15_String * json);
	void Admin_ReOrder(E15_Id * id,E15_String * json);
	void Admin_ReOrderByType(int type,E15_String * json);

private:
	E15_String m_role_admin;

	E15_Id admin_gw;
	int admin_port;

	unsigned int node_N ;

	void Admin_Online(const E15_Id * id);
	E15_Value json_user_list;
	

private:
	E15_QIF_DepthData * depth_cache;
	E15_QIF_DepthData * OnServerDepth(E15_String * &json,int history_flag);
	E15_QIF_DepthData * OnZipDepth(E15_String * &json,unsigned int day,unsigned int minute,int history_flag);

	E15_QIF_DepthData * OnDepth(E15_QIF_Instrument * ins,E15_QIF_DepthData * depth,int history_flag);
private:
	E15_Queue * print_q;
	E15_Ini * g_inf ;

	E15_Zip m_zip;
	E15_Zip m_unzip;
	int unzip_method;

	E15_String price_str[3];

	E15_Id check_dominant_timer; //每秒
	int 	check_dominant_flag; //是否需要计算主力
	int 	force_check_dominant;


	TradeServerPrintString m_ps;
private:

	void (E15_TradeServer::*self_call[TradeServerMsg_Base_Max])(E15_ServiceCmd * cmd,E15_Object *  obj);
	void InitSelfCall();

	void SC_UserInit(E15_ServiceCmd * cmd,E15_Object *  obj);
	void SC_UserUnInit(E15_ServiceCmd * cmd,E15_Object *  obj);

	void SC_Depth(E15_ServiceCmd * cmd,E15_Object *  obj);
	void SC_InsInit(E15_ServiceCmd * cmd,E15_Object *  obj);
	void SC_InsRemove(E15_ServiceCmd * cmd,E15_Object *  obj);
	void SC_InsFinish(E15_ServiceCmd * cmd,E15_Object *  obj);
	void SC_PrintProduct(E15_ServiceCmd * cmd,E15_Object *  obj);
	void SC_PrintInstrument(E15_ServiceCmd * cmd,E15_Object *  obj);
	void SC_PrintDepth(E15_ServiceCmd * cmd,E15_Object *  obj);

	void SC_TaskInfo(E15_ServiceCmd * cmd,E15_Object *  obj);
	void SC_PrintTask(E15_ServiceCmd * cmd,E15_Object *  obj);
	void SC_CloseTask(E15_ServiceCmd * cmd,E15_Object *  obj);
	void SC_RemoveTask(E15_ServiceCmd * cmd,E15_Object *  obj);

	void SC_OrderInfo(E15_ServiceCmd * cmd,E15_Object *  obj);
	void SC_PrintOrder(E15_ServiceCmd * cmd,E15_Object *  obj);
	void SC_CancelOrder(E15_ServiceCmd * cmd,E15_Object *  obj);

	void SC_PluginCmd(E15_ServiceCmd * cmd,E15_Object *  obj);
	void SC_PluginEnable(E15_ServiceCmd * cmd,E15_Object *  obj);

	void SC_OnUserLoginOk(E15_ServiceCmd * cmd,E15_Object *  obj);
	void SC_OnUserOffline(E15_ServiceCmd * cmd,E15_Object *  obj);

	void SC_UpdateUserPosition(E15_ServiceCmd * cmd,E15_Object *  obj);
	void SC_UserReady(E15_ServiceCmd * cmd,E15_Object *  obj);
	void SC_PrintPosition(E15_ServiceCmd * cmd,E15_Object *  obj);
	void SC_ClearPosition(E15_ServiceCmd * cmd,E15_Object *  obj);
	void SC_UpdateDominant(E15_ServiceCmd * cmd,E15_Object *  obj);

private:
	void OnWebBase(E15_ServiceInfo * info,E15_ServiceCmd * cmd,E15_Object *  obj);
	void OnWebStrategy(E15_ServiceInfo * info,E15_ServiceCmd * cmd,E15_Object *  obj);
	void OnWebStrategyExt(E15_ServiceInfo * info,E15_ServiceCmd * cmd,E15_Object *  obj);
	void OnWebUser(E15_ServiceInfo * info,E15_ServiceCmd * cmd,E15_Object *  obj);
	void OnWebAdmin(E15_ServiceInfo * info,E15_ServiceCmd * cmd,E15_Object *  obj);

private:
	void Admin_OnUserReady(E15_TradeUser * user);
	void Admin_OnUserPositionChange(E15_TradeUser * user);
	void Admin_OnTask(E15_TradeUser * user,TS_TaskItem * task,int status);

	//清仓用的时间标志，只有当前im过才能按照该值进行,避免误操作
private:
	E15_Value temp_json;

private:
	E15_Value m_ins_json;
	E15_ServiceCmd m_cmd;
	E15_Tree web_hash;
	void do_web_request(E15_ServiceInfo * info,E15_ServiceCmd * cmd,E15_Object * o);
	void OnOpenWeb(E15_Id * web_id);
	void OnCloseWeb(E15_Id * web_id);
	E15_Value m_account_json;

	void do_notify_web(long msgid,long submsg,E15_Value * v);
	void do_notify_web(long msgid,long submsg,E15_String * s);

	void do_notify_web(E15_ServiceCmd * cmd,E15_Value * v);
	void do_notify_web(E15_ServiceCmd * cmd,E15_String * v);

	void Admin_StrategeCtrlS(E15_ServiceInfo * info,E15_ServiceCmd * cmd,E15_String *  json);
	void Admin_Reopen(E15_ServiceInfo * info,E15_ServiceCmd * cmd,E15_String *  json);
	void Admin_Close(E15_ServiceInfo * info,E15_ServiceCmd * cmd,E15_String *  json);
	void Admin_ClearPosition(E15_ServiceInfo * info,E15_ServiceCmd * cmd,E15_String *  json);

	void Admin_OnUserChange(E15_ServiceInfo * info,E15_ServiceCmd * cmd,E15_String *  json);
};


#endif
