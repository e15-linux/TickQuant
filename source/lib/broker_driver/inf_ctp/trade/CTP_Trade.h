#ifndef __CTP_Trade_H
#define __CTP_Trade_H

#include "ThostFtdcTraderApi.h"

#include "E15_string_array.h"
#include "E15_queue.h"
#include "E15_thread.h"

class E15_InstrumentCallback ;
class E15_TradeCallback ;

#include "ctp_trade_api_mgr.h"

class GM_Helper;

class CTP_TradeSpi : public CThostFtdcTraderSpi
{
public:
	CTP_TradeSpi(TradeApiMgr * mgr,const char * api_path,const char * data_path);
	virtual ~CTP_TradeSpi();

	void SetServerAddr(const char * addr);
	int Init( const char * BrokerID,const char * AccountName,const char * pwd,const char * addr);
	void SetAuth(const char * appid,const char * auth_code);
	//开始
	void Start( E15_TradeCallback * _tcb,E15_InstrumentCallback * _icb); //事件通知模式
	void Stop();

	void Restart(); //出现一些异常情况后重新登录

	int ReqOrder(const char * exchange_id,const char* chInstrment, E15_TIF_OrderData * order);//下单，开仓或者平仓
	int ReqOrderAction(const char * exchange_id,const char* chInstrment,long 	order_id[3]);//撤单
	int ReqQryInvestorPositionDetail();

	void ReqConfirmSettlement();
	void QueryTradingAccount();
	long GetDelayBetweenReq();
	int ReqQryInstrument(E15_InstrumentCallback * _icb);
	void ReqQryOrder();

	void ReqAuth();

	int QuerySettlementInfo();
	void SetPIN(const char * gm_type,const char * pin);
	void SetUserProductInfo(const char * info_str);
//protected:
public:

	//当客户端与交易后台建立起通信连接时（还未登录前），该方法被调用。
	virtual void OnFrontConnected();
	virtual void OnFrontDisconnected( int nReason );
	virtual void OnHeartBeatWarning(int nTimeLapse);

	//登录请求响应
	virtual void OnRspUserLogin(CThostFtdcRspUserLoginField *pRspUserLogin,	CThostFtdcRspInfoField *pRspInfo, int nRequestID, bool bIsLast);
	virtual void OnRspSettlementInfoConfirm( CThostFtdcSettlementInfoConfirmField *pSettlementInfoConfirm, CThostFtdcRspInfoField *pRspInfo, int nRequestID, bool bIsLast );
	//登出请求响应
	virtual void OnRspUserLogout(CThostFtdcUserLogoutField *pUserLogout, CThostFtdcRspInfoField *pRspInfo, int nRequestID, bool bIsLast);

	//请求查询合约响应
	virtual void OnRspQryInstrument(CThostFtdcInstrumentField *pInstrument, CThostFtdcRspInfoField *pRspInfo, int nRequestID, bool bIsLast);

	virtual void OnRspQryInstrumentCommissionRate(CThostFtdcInstrumentCommissionRateField *pInstrumentCommissionRate, CThostFtdcRspInfoField *pRspInfo, int nRequestID, bool bIsLast);


	virtual void OnRspOrderInsert( CThostFtdcInputOrderField *pInputOrder, CThostFtdcRspInfoField *pRspInfo, int nRequestID, bool bIsLast );
	virtual void OnRspOrderAction(CThostFtdcInputOrderActionField *pInputOrderAction, CThostFtdcRspInfoField *pRspInfo, int nRequestID, bool bIsLast);

	//报单通知
	virtual void OnRtnOrder(CThostFtdcOrderField *pOrder) ;
	//成交通知
	virtual void OnRtnTrade(CThostFtdcTradeField *pTrade) ;
	virtual void OnRspQryInvestorPositionDetail(CThostFtdcInvestorPositionDetailField *pInvestorPositionDetail, CThostFtdcRspInfoField *pRspInfo, int nRequestID, bool bIsLast);

	virtual void OnRtnInstrumentStatus(CThostFtdcInstrumentStatusField *pInstrumentStatus); //合约交易状态更改

	//查询资金情况
	virtual void OnRspQryTradingAccount(
			CThostFtdcTradingAccountField *pTradingAccount,
			CThostFtdcRspInfoField *pRspInfo,
			int nRequestID,
			bool bIsLast);

	virtual void OnRspQryInstrumentMarginRate(CThostFtdcInstrumentMarginRateField *pInstrumentMarginRate, CThostFtdcRspInfoField *pRspInfo, int nRequestID, bool bIsLast);

	virtual void OnRspQryOrder(CThostFtdcOrderField *pOrder, CThostFtdcRspInfoField *pRspInfo, int nRequestID, bool bIsLast);
	virtual void OnRspAuthenticate(CThostFtdcRspAuthenticateField *pRspAuthenticateField, CThostFtdcRspInfoField *pRspInfo, int nRequestID, bool bIsLast);
	virtual void OnRspQrySettlementInfo(CThostFtdcSettlementInfoField *pSettlementInfo, CThostFtdcRspInfoField *pRspInfo, int nRequestID, bool bIsLast);
	virtual void OnRspQryClassifiedInstrument(CThostFtdcInstrumentField *pInstrument, CThostFtdcRspInfoField *pRspInfo, int nRequestID, bool bIsLast);
public:
	//用户登录请求
	void ReqUserLogin(int force);
	//用户登出请求
	void ReqUserLogout();

	//查询保证金率
	int ReqQryInstrumentMarginRate(const char * id,const E15_Id * qry_id);
	//请求查询合约手续费率
	int ReqQryInstrumentCommissionRate(const char * id,const E15_Id * qry_id);

	int Bank2Future(long money);
	int Future2Bank(long money);

	void ReqUserLoginSM(int force);
	void ReqUserLoginNormal(int force);
private:
	//请求查询合约

	void CheckInstrument(CThostFtdcInstrumentField *pInstrument, CThostFtdcRspInfoField *pRspInfo, int nRequestID,bool finish);
	void CheckCommissionRate(CThostFtdcInstrumentCommissionRateField *pInstrumentCommissionRate, CThostFtdcRspInfoField *pRspInfo, int nRequestID);

	// 是否收到成功的响应
	bool IsErrorRspInfo(CThostFtdcRspInfoField *pRspInfo);
	// 是否我的报单回报
	bool IsMyOrder(CThostFtdcOrderField *pOrder);
	// 是否正在交易的报单
	bool IsTradingOrder(CThostFtdcOrderField *pOrder);

private:
	//前置编号
	TThostFtdcFrontIDType		m_frontID;
	//会话编号
	TThostFtdcSessionIDType		m_sessionID;
	//报单引用
	TThostFtdcOrderRefType		m_orderRef;
	//请求编号
	int				m_nRequestId;
	//是否自动报单
	bool			m_bRunning;
	unsigned int	m_iNextOrderRef;


	E15_String      m_Broker;
	E15_String      m_Account;
	E15_String      m_AccountDisplay;
	E15_String      m_Passwd;

	E15_StringArray m_addr_list; //地址池

	long 			req_sec;	//上一次请求的时间戳
	long 			req_usec;

	void Delay1SBetweenReq();

//	E15_String m_last_query_ins_id;
	E15_Id 	   m_last_query_id;

private:
	E15_String data_path;

	TradeApiMgr * api_mgr;
	TradeApiItem* m_api;
	volatile int m_is_connected;
	int disconnected_notify_flag;
	//两个回调接口
	E15_InstrumentCallback * icb;
	E15_TradeCallback * tcb;

public:
		//处理登录时间同步，便于开盘前抢单

	long tv_sec;
	long tv_usec;

	long tv_sec2;
	long tv_usec2;

	long tv_sec3;
	long tv_usec3; //

	volatile bool	m_bLogin;
	volatile bool	m_try_login;
	unsigned int 	m_try_time; //上一次登录尝试的时间戳
	unsigned int 	m_req_time; //上一次调用登陆函数的时间戳

	unsigned int	m_invalid_user; //账户密码不合法，禁止重复登录

	unsigned int server_date; //最后登录日期
	unsigned int server_time; //最后登录的时间
	double 		m_diff_ms; //服务器估计时间的最大误差

	double 		m_money; //权益(不包含持仓盈亏)
    double     	FrozenMoney;

private:
	E15_QIF_Charge charge;
	E15_String msg;

	long GetDelayBetweenReq(long ,long);

	const char * m_appid;
	const char * m_authcode;
	int m_auth_failed;

	E15_String appid_buf;
	E15_String autocode_buf;

	E15_String m_ConfirmInfo;
	unsigned int m_ConfirmDay;

	E15_String pin_buf;
	const char * m_pin_code;

	GM_Helper * gm_helper;
	E15_String user_product_info;
};

#endif
