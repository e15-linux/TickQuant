#ifndef __Http_Quote_Helper_H
#define __Http_Quote_Helper_H

#include <E15_quote_api.h>
#include "E15_dispatch.h"

#include "HttpQuoteData.h"

class HttpQuoteSpi;


class HttpQuoteHelper : public E15_QuoteApi{
public:
    HttpQuoteHelper();
    virtual ~HttpQuoteHelper();
public:
    //账户密码在应用层解密后传入
    virtual int IsLoginTime(unsigned int day,unsigned int t) ;

    virtual void Init(const char * broker_id,const char * user,const char * pwd ,const char * addr) ;
    virtual void Start(E15_QuoteCallback * callback);
    virtual void Stop();
    virtual void ReLogin(int f = 0);

    virtual int SubscribeMarketData(const char * pInstrumentID,const ExchangeBaseInfo * exchange = 0) ;	//订阅行情
    virtual int UnSubscribeMarketData(const char *pInstrumentID,const ExchangeBaseInfo * exchange = 0);	//取消订阅

    virtual int QueryInstrument(E15_InstrumentCallback * cb) ; //查询合约列表，返回0表示不支持,此时只能从交易插件获取合约列表

    virtual int SubscribeMarketData(const char **  ins_list,int cnt,const ExchangeBaseInfo * exchange = 0) ;	//订阅行情
	virtual int UnSubscribeMarketData(const char **  ins_list,int cnt,const ExchangeBaseInfo * exchange = 0) ;	//取消订阅

    virtual E15_BrokerCtrl * GetControl();

    E15_BrokerCtrl * broker_ctrl;
private:
    HttpQuoteSpi *spi;  
    E15_Dispatch * dp;
    HttpQuoteInitInfo init_info;
    struct
    {
        E15_String id;
        E15_String user;
        E15_String pwd;
        E15_String addr;
        E15_String lua_file;
    }broker;
    E15_Id timer_id;
};

class QuoteApiMgr : public E15_QuoteApiMgr{
public:
    QuoteApiMgr();
    virtual ~QuoteApiMgr();
public:
    virtual int Init(const char * api_path,const char * auth = 0) ;
    virtual E15_QuoteApi * CreateApi(const char * data_path) ;
    virtual int IsSupportQueryInstrument() ;
    //根据合约信息再次调整或者过滤部分数据(主要是针对部分交易所成交量和成交额)，当返回 -1，表示该数据被放弃（由于行情中无交易所字段，所以通过回调的方式来处理）
    virtual int AdjustDepth(E15_ContractInfo * ins,MarketDepthData2 * depth,const MarketDepthData2 * pre_tick) {return 0;};
    virtual int IsLoginTime(unsigned int day,unsigned int t);
    virtual int BatchSubscribeList() ;
private:
    E15_BrokerCtrl * broker_ctrl;
};

#endif
