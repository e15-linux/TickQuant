#ifndef __Quote_Server_H
#define __Quote_Server_H

#include "E15_service.h"
#include "E15_value.h"
#include "E15_zip.h"
#include "E15_queue.h"

#include "store_engine.h"
#include "instrument_mgr.h"

class E15_TradeModule;
class InstrumentInitEvt;
class E15_HttpEmbed;

class Quote_Server : public E15_Service
{
public:
	Quote_Server();
	virtual ~Quote_Server();

	void Start(E15_Socket * sock);
	void Stop();

	virtual int OnOpen(E15_ServiceInfo * info,E15_String *& json) ;
	virtual int OnClose(E15_ServiceInfo * info) ;
	virtual void OnRequest(E15_ServiceInfo * info,E15_ServiceCmd * cmd,E15_String *& data) ;
	virtual void OnResponse(E15_ServiceInfo * info,E15_ServiceCmd * cmd,E15_String *& data);

	virtual void OnStart(E15_ServiceBus * self_info);
	virtual void OnNotify(E15_ServiceInfo * info,E15_ServiceCmd * cmd,E15_String *& data);
//	virtual int OnLoginFailed(E15_ServiceInfo * info,int status,const char * errmsg);
	virtual void OnRegister(E15_ServiceBus * self_info,E15_ServiceInfo * domain_info);

	virtual void OnSelfCall(E15_ServiceInfo * info,E15_ServiceCmd * cmd,E15_Object *  obj);
	virtual void OnTimer(E15_ServiceInfo * info,E15_TimerInfo*ti,E15_ServiceCmd * cmd,E15_String *& data);
public:
	int HandleSubscribeById(E15_ServiceInfo * info,E15_ServiceCmd * cmd,E15_String *& data) ;
	void NotifyDepth(E15_QIF_Instrument * ins ,E15_String * data);
	void doOnDepth(E15_QIF_Instrument * ins);
	E15_TradeModule			*trade;

private:
	E15_Value 	m_vt;
	E15_Zip 		m_zip;
	E15_Value m_instrument_list; 	//合约列表，发送给客户端
	E15_String     m_instrument_buffer; //合约列表的序列化数据
	E15_String price_str[3]; //用来显示的价格
	E15_Queue *  m_subscribe_all;

	E15_InstrumentCache		*cache;
	unsigned int cache_seq;
	unsigned int notify_seq ;

	E15_DepthStore * m_depth_store; //存储
	E15_DepthStore * m_depth_store_bak; //存储

	E15_StoreEngine m_store;
	E15_StoreEngine m_engine_bak;
	E15_Id m_check_timer;
	E15_Id m_speed_timer;
	int print_flag;

	E15_Queue * m_speed;

	E15_StockDataUUID m_depth_time;
	E15_StockDataUUID m_speed_time;


	int 	check_dominant_flag; //是否需要计算主力
	int 	force_check_dominant;

	long  m_flush_cnt;

private:
	void NotifyInstrumentList(E15_ServiceInfo * info );
	void doSpeedOnDepth(E15_QIF_Instrument * ins);
	void doSpeedOnTimer(unsigned long repeat);
	void PrintDepth(E15_String * s);

	void doInsQryFinish();
	void onRtnInsQry(InstrumentInitEvt * e);

public:
	E15_HttpEmbed * http;

};


#endif
