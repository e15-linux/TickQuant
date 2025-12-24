#ifndef __CTP_Quote_Mgr_H
#define __CTP_Quote_Mgr_H

#include "E15_quote_api.h"
#include "ThostFtdcMdApi.h"
#include "broker_ctrl.h"

class MdApiItem : public E15_QueueItem
{
public:
	CThostFtdcMdApi * ctp;
public:
	MdApiItem(){};
	virtual ~MdApiItem(){};
};

typedef CThostFtdcMdApi * (*pfCreateMdApiFunc)(const char * path ,const bool udp ,const bool blsMulticast);
typedef CThostFtdcMdApi * (*pfCreateMdApiFuncV2)(const char * path,const bool udp ,const bool blsMulticast,bool blsProductionMode );

class QuoteApiMgr : public E15_QuoteApiMgr
{
public:
	QuoteApiMgr();
	virtual ~QuoteApiMgr();

public:
	virtual E15_QuoteApi * CreateApi(const char * data_path);
	virtual int Init(const char *api_path,const char * auth);

	virtual int IsSupportQueryInstrument() ;
	//根据合约信息再次调整或者过滤部分数据(主要是针对部分交易所成交量和成交额)，当返回 -1，表示该数据被放弃（由于行情中无交易所字段，所以通过回调的方式来处理）
	virtual int AdjustDepth(E15_ContractInfo * ins,MarketDepthData2 * depth,const MarketDepthData2 * pre_tick);

	virtual int IsLoginTime(unsigned int day,unsigned int t);
	virtual int BatchSubscribeList();

	MdApiItem * CreateCtpApi(const char * path);
	void ReleaseCtpApi(MdApiItem *& item);
	E15_BrokerCtrl * broker_ctrl;
private:

	void load_api_so();

	int doAdjust(E15_ContractInfo * ins,MarketDepthData2 * depth,const MarketDepthData2 * pre_tick);

	E15_String api_path;
	void * sdk_dll;

	E15_Queue * api_list;

	union
	{
		void * func;
		pfCreateMdApiFunc v1;
		pfCreateMdApiFuncV2 v2;
	}create_func;

	int api_func_ver;
	
	E15_String sdk_dll_path;

};

#endif
