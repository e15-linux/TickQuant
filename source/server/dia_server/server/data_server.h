#ifndef __Data_Server_H
#define __Data_Server_H

#include "E15_service.h"
#include "E15_value.h"

#include "E15_map.h"
#include "E15_queue.h"
#include "E15_zip.h"
#include "E15_timer.h"
#include "E15_dispatch.h"

#include "DiaTypeMap.h"

#include "data_store.h"
#include "instrument_mgr.h"

class DiaInstrumentObjs;

class DiagramDataTriger;
class DiagramDataHistory;

struct TrigerDatas
{
	E15_Id id;
	DiagramDataTriger * triger;
	DiagramDataHistory * history;
    E15_Zip  m_zip;
    E15_String m_buffer_data;
    E15_String m_buffer_zip;
    E15_ServiceCmd m_cmd;
};

struct ForwardDatas
{
	E15_ServiceCmd * cmd;
	E15_String * s;
	E15_Id id;
};

class Data_Server : public E15_Service
{
public:
	Data_Server();
	virtual ~Data_Server();

	int Start(E15_Socket * sock,const char * engine_ini,int save_flag,int handler_cnt,const char * dia_ini);

	virtual int OnOpen(E15_ServiceInfo * info,E15_String *& json) ;
	virtual int OnClose(E15_ServiceInfo * info) ;
	virtual void OnRequest(E15_ServiceInfo * info,E15_ServiceCmd * cmd,E15_String *& data) ;
	virtual void OnResponse(E15_ServiceInfo * info,E15_ServiceCmd * cmd,E15_String *& data);
	virtual void OnNotify(E15_ServiceInfo * info,E15_ServiceCmd * cmd,E15_String *& data);

	virtual void OnSelfCall(E15_ServiceInfo * info,E15_ServiceCmd * cmd,E15_Object * data);
	virtual void OnTimer(E15_ServiceInfo * info,E15_TimerInfo*ti,E15_ServiceCmd * cmd,E15_String *& data);

	virtual void OnStart(E15_ServiceBus * self_info);

public:

	int HandleSubscribeById(E15_ServiceInfo * info,E15_ServiceCmd * cmd,E15_String *& data) ;
	void HandleSubscribeAll(E15_ServiceInfo * info,E15_ServiceCmd * cmd,E15_String *&  json);

public:

	void DoNotify( int idx, DiaInstrumentObjs * data,int history_flag  );
	void DoNotifyTradingDay(E15_ServiceCmd * cmd);
//	void DoForward(DiaInstrumentObjs * iObj, ForwardDatas * fd );

	Data_StoreHandler * m_store;
	E15_Dispatch * m_store_dia; //存储调度器

	E15_Intmap * 	m_subscribe_all; 		//订阅全部数据的client
private:
	TrigerDatas ** m_trigers;
	unsigned int m_handler_cnt; //配置处理器数量，默认2个

	void OnNewProduct(int market,E15_String *& json);
	void OnNewInstrument(int market,E15_String *& json);
	void OnFinishInstrument(int save_file);

	void ReConfig(E15_String * json);

	E15_Lock m_all_lock;

	E15_InstrumentCache 	* m_cache;
	E15_Value 			m_info;

	E15_Value 	m_notify;
	E15_Value  m_vt;


	E15_Value	m_ins_list; //合约列表
	E15_String 		m_instrument_list_buffer;
	short			m_ins_refresh;

	E15_Zip			m_zip;

	DiaModule * 	m_dia;

	E15_Dispatch   			*m_ins_dispatch; //合约列表处理器
	E15_DispatchHandler 	*m_ins_handler;		//由于合约列表非常大，需要单独线程来处理，

	unsigned long m_ins_cnt; //合约数量
	unsigned long m_ins_finish; //合约数量

	E15_Id m_w_timer;

	DiaTypeMap type_map;

	friend class DiagramDataTriger;
	friend class DiagramDataHistory;

	E15_Id task_req_user;

	int stop_flag;

	E15_Ini m_role;
	E15_Id quote_net_id;
	E15_Id history_net_id;
	E15_Id proxy_net_id;

	char product_type_enable[256];
};

extern Data_Server * g_server;


#endif
