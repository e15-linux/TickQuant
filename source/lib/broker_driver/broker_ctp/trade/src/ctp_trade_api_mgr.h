#ifndef __CTP_Trade_Mgr_H
#define __CTP_Trade_Mgr_H

#include "E15_trade_api.h"
#include "ThostFtdcTraderApi.h"
#include "broker_ctrl.h"

class TradeApiItem : public E15_QueueItem
{
public:
	CThostFtdcTraderApi * ctp;
public:
	TradeApiItem(){};
	virtual ~TradeApiItem(){};
};

typedef CThostFtdcTraderApi * (*pfCreateTradeApi)(const char * );
typedef CThostFtdcTraderApi * (*pfCreateTradeApiV2)(const char * ,bool blsProductionMode);

class TradeApiMgr : public E15_TradeApiMgr
{
public:
	TradeApiMgr();
	virtual ~TradeApiMgr();

public:
	virtual E15_TradeApi * CreateApi(const char * data_path);
	virtual int Init(const char *api_path,const char * version);

	virtual int IsSupportBullAndBearPos(); //是否支持同时持有多仓和空仓
	virtual long GetMagnification();// 获取价格放大系数
	virtual int IsLoginTime(unsigned int day,unsigned int t); //查看系统是否可以登录,非登录期间，直接把API卸载，可以避免很多不必要的问题

	virtual int NeedAuthen();

	TradeApiItem * CreateCtpApi(const char * path);
	void ReleaseCtpApi(TradeApiItem *& item);
	E15_BrokerCtrl * broker_ctrl;

private:
	void load_api_so();

	E15_String dll_path;
	E15_String api_path;
	void * sdk_dll;

	E15_Queue * api_list;

	union
	{
		void * func;
		pfCreateTradeApi v1;
		pfCreateTradeApiV2 v2;
	}create_func;
	int api_func_ver;
};

#endif
