#ifndef __CTP_Quote_Helper_H
#define __CTP_Quote_Helper_H

#include "E15_quote_api.h"
#include "broker_ctrl.h"
class CTP_MdSpi;
class QuoteApiMgr;

class QuoteHelperCtp : public E15_QuoteApi
{
public:
	QuoteHelperCtp();
	virtual ~QuoteHelperCtp();

public:
	virtual int IsLoginTime(unsigned int day,unsigned int t);

	virtual void Init(const char * broker_id,const char * user,const char * pwd ,const char * addr);
	virtual void Start(E15_QuoteCallback * callback ) ;
	virtual void Stop();
	virtual void ReLogin(int force);

	virtual int QueryInstrument(E15_InstrumentCallback * cb); //查询合约列表，返回0表示不支持,此时只能从交易插件获取合约列表(CTP恶心设计)

	virtual int SubscribeMarketData(const char * pInstrumentID,const ExchangeBaseInfo * exchange = 0);	//订阅行情
	virtual int UnSubscribeMarketData(const char *pInstrumentID,const ExchangeBaseInfo * exchange = 0);	//取消订阅
	virtual void SetServerAddr(const char * addr);

	virtual int SubscribeMarketData(const char **  ins_list,int cnt,const ExchangeBaseInfo * exchange = 0) ;	//订阅行情
	virtual int UnSubscribeMarketData(const char **  ins_list,int cnt,const ExchangeBaseInfo * exchange = 0) ;	//取消订阅

	virtual E15_BrokerCtrl * GetControl();

public:
	void InitSdk(QuoteApiMgr * mgr,const char * api_path,const char * data_path);
	E15_BrokerCtrl * broker_ctrl;
private:

	CTP_MdSpi  * spi;
	E15_QueueItem * qi;
};

#endif
