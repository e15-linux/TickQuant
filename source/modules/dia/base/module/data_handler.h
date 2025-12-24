#ifndef __Data_Handler_H
#define __Data_Handler_H


#include "E15_zip.h"
#include "E15_value.h"
#include "E15_dispatch.h"
#include "E15_server.h"

#include "dia_base.h"
#include "zip_store_api.h"

class Data_Server;
class DiagramDataTriger;
class DiagramDataHistory;
class DiaInstrumentObjs;
class DiaFactoryHelper;
class DiaPluginMgr;

enum DiaDepthHandlerMsg
{
	DiaDepthHandlerMsg_InitIns = 0,
	DiaDepthHandlerMsg_Depth,
	DiaDepthHandlerMsg_DepthZip,
	DiaDepthHandlerMsg_DepthMinCache,
	DiaDepthHandlerMsg_Bar,
	DiaDepthHandlerMsg_TradeStatus,//交易状态，用来完成最后一根K线
	DiaDepthHandlerMsg_AddDT,
	DiaDepthHandlerMsg_AddTT,
	DiaDepthHandlerMsg_RemoveDT,
	DiaDepthHandlerMsg_RemoveTT,
	DiaDepthHandlerMsg_ReInitIns,
	DiaDepthHandlerMsg_AddType,
	DiaDepthHandlerMsg_MapType,
	DiaDepthHandlerMsg_Reset,
};

class DiaDepthHandlerParam : public E15_Object
{
public:
	DiaDepthHandlerParam();
	virtual ~DiaDepthHandlerParam();

	E15_DiaBundle * bundle;

	unsigned int master_month;
	union
	{
		E15_Object * obj;
		E15_String * depth;
		E15_String * bar;
		E15_String * s;
		E15_DepthMinBlock * block;
	};

	int zip_flag ;
	int first_flag;

	BarTypeIndex  bar_type;
	long bar_param;
};


class AddDataTagParams : public E15_Object
{
public:
	DiaType * dt;
	DiaType ** param_list;
	int param_cnt;

	DiaType * data;
public:
	AddDataTagParams()
	{
		dt = 0;
		param_list = 0;
		param_cnt = 0;
	}
	virtual ~AddDataTagParams()
	{
		delete [] param_list;
	}
};

class DiaDepthHandler : public E15_DispatchHandler
{
public:
	DiaDepthHandler(int idx,DiaTypeMap * dia,DiaPluginMgr * plugins);
	virtual ~DiaDepthHandler();
	virtual long OnMessage(E15_Msg * msg);

	void OnData(E15_ContractInfo *ins,DiaType * dt,DiaData * data,int mode,E15_Intmap * subscriber);
	void OnTag(E15_ContractInfo *ins,DiaType * tt,DiaTag * tag,int mode,E15_Intmap * subscriber);

private:

	long OnInit(E15_Msg * msg);
	long OnDepth(E15_Msg * msg);
	long OnDepthZip(E15_Msg * msg);
	long OnDepthMinCache(E15_Msg * msg);

	long OnBar(E15_Msg * msg);
	long OnTradeStatus(E15_Msg * msg);

/*	long OnAddDT(E15_Msg * msg);
	long OnAddTT(E15_Msg * msg);*/
	long OnRemoveDT(E15_Msg * msg);
	long OnRemoveTT(E15_Msg * msg);


	DiaFactoryHelper * m_factory;

	E15_Zip m_zip;
	int zip_method;

	DiaKlineData m_Kline;
private:
	void doZipDepth(DiaDepthHandlerParam * p,int history_flag);
};


#endif
