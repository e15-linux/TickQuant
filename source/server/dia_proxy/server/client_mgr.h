#ifndef __Client_Mgr_H
#define __Client_Mgr_H

#include "E15_service.h"
#include "E15_value.h"
#include "E15_tree.h"

#include "E15_map.h"
#include "E15_queue.h"
#include "E15_zip.h"
#include "data_mgr.h"
#include <instrument_mgr.h>

#include "E15_dispatch.h"

#include "E15_db_module_api.h"

class E15_HttpEmbed;
class UE_Datas;

class Client_Mgr : public E15_Service
{
public:
	Client_Mgr(E15_DB_Module *);
	virtual ~Client_Mgr();

	virtual int OnOpen(E15_ServiceInfo * info,E15_String *& json);
	virtual int OnClose(E15_ServiceInfo * info) ;
	virtual void OnRequest(E15_ServiceInfo * info,E15_ServiceCmd * cmd,E15_String *& data);
	virtual void OnResponse(E15_ServiceInfo * info,E15_ServiceCmd * cmd,E15_String *& data);
	virtual void OnNotify(E15_ServiceInfo * info,E15_ServiceCmd * cmd,E15_String *& data);

	virtual void OnSelfCall(E15_ServiceInfo * info,E15_ServiceCmd * cmd,E15_Object *  obj);
	virtual void OnStart(E15_ServiceBus * self_info);

public:

	int  HandleSubscribeById(E15_ServiceInfo * info,E15_ServiceCmd * cmd,E15_String *& data) ;
	void HandleSubscribeAll(E15_ServiceInfo * info,E15_ServiceCmd * cmd,E15_String *&  json);
	int HandleReqHistory(E15_ServiceInfo * info,E15_ServiceCmd * cmd,E15_String *&  json,E15_HttpEmbed * http = 0);

public:
	E15_HttpEmbed * http;

private:

	E15_Intmap 			* m_subscribe_all; 		//订阅全部数据的client
	E15_InstrumentCache 	* m_cache;				//查找订阅关系

	E15_Value 	m_notify;
	E15_Value  m_vt;

	E15_Value	m_instrument_list;
	E15_String 		  m_instrument_list_buffer;
	E15_String			m_diagram_info;
	int diagram_info_zip_method;


	E15_Zip					m_zip;
	DiaTypeMap m_desc;

	E15_Zip					m_unzip;
	E15_String 			m_unzip_buffer;

	int unzip_method;

	E15_String dia_json;
	int dia_type; //1,本地配置，0,图表服务器同步

private:
	void WriteHistory(MarketDepthBase2 * depth,E15_Value * v);
	E15_Value dia_finish;

	//历史数据读写,全异步
	E15_DB_Module * db_module;
	E15_DB_Module_ReqBase dbreq;

	E15_Id  net_id[8];   
	// 0 dia_server
	// 1 quote_server
	// 2 tick_history
	// 3 domain
	// 4 strategy
	E15_Tree server_type;

	UE_Datas * self_obj;


};

extern Client_Mgr * g_server;


#endif
