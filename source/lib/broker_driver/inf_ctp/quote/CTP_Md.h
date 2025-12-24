#ifndef __CTP_Md_H
#define __CTP_Md_H

#include "ThostFtdcMdApi.h"

#include "E15_string_array.h"

#include "ctp_quote_api_mgr.h"


class E15_QuoteCallback;

class CTP_MdSpi : public CThostFtdcMdSpi
{
public:
	CTP_MdSpi(QuoteApiMgr * mgr,const char * api_path,const char * data_path);
	virtual ~CTP_MdSpi();

public:
	int Init(const char * addr ,const char * BrokerID = "9999",const char * AccountName = "E15001",const char * pwd = "123456");
	void Start(E15_QuoteCallback * dp);
	void Stop();
//	void Restart();

	int SubscribeMarketData(const char * pInstrumentID);
	int UnSubscribeMarketData(const char *pInstrumentID);

	int SubscribeMarketData(const char * pInstrumentID[],int cnt);
	int UnSubscribeMarketData(const char *pInstrumentID[],int cnt);

	void ReqUserLogin(int force);
	void SetServerAddr(const char * addr );

protected:
	virtual void OnFrontConnected();
	virtual void OnFrontDisconnected(int nReason);

	virtual void OnRspUserLogin(CThostFtdcRspUserLoginField *pRspUserLogin, CThostFtdcRspInfoField *pRspInfo, int nRequestID, bool bIsLast);
	virtual void OnRspUserLogout(CThostFtdcUserLogoutField *pUserLogout, CThostFtdcRspInfoField *pRspInfo, int nRequestID, bool bIsLast);

    virtual void OnRspSubMarketData(CThostFtdcSpecificInstrumentField *pSpecificInstrument, CThostFtdcRspInfoField *pRspInfo, int nRequestID, bool bIsLast);
	virtual void OnRtnDepthMarketData(CThostFtdcDepthMarketDataField *pDepthMarketData);

private:

	void doStart();

	QuoteApiMgr * api_mgr;

	E15_String data_path;

	MdApiItem * m_api;
	int m_RequestId;

	TThostFtdcFrontIDType 	m_frontId;
	TThostFtdcSessionIDType m_sessionId;

	E15_StringArray		m_addr_list;


	E15_String      m_Broker;
	E15_String      m_Account;
	E15_String      m_Passwd;

	E15_QuoteCallback * callback;

	volatile bool	m_bLogin;
	volatile bool	m_try_login;
	volatile bool	m_connected;

	unsigned int	m_invalid_user;

};

#endif
