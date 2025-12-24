#ifndef __CTP_Trade_Helper_H
#define __CTP_Trade_Helper_H

#include "broker_ctrl.h"
#include "E15_trade_api.h"
class CTP_TradeSpi;

class TradeApiMgr;

class TradeHelperCtp : public E15_TradeApi
{
public:
	TradeHelperCtp();
	virtual ~TradeHelperCtp();

public:
	virtual int IsSupportBullAndBearPos(); //是否支持同时持有多仓和空仓
	virtual long GetMagnification();// 获取价格放大系数
	virtual int IsLoginTime(unsigned int day,unsigned int t);

	virtual long GetDelayBetweenReq(); //两次请求间时间延迟（流控）

	virtual void Init(const char * broker_id,const char * user,const char * pwd ,const char * addr);
	virtual void Start(E15_TradeCallback * callback,E15_InstrumentCallback * cb);
	virtual void Stop();
	virtual void ReLogin(int force );

	virtual void ConfirmSettlementInfo();	//结算确认
	virtual void QueryTradingAccount();		//账户资金
	virtual int QueryInstrument(E15_InstrumentCallback * cb) ; //查询合约列表，返回0表示不支持
	virtual void QueryOrder(); //查询订单
	virtual void QueryPosition() ; //查询当前持仓

	virtual void QueryMargin(const char * ins,const ExchangeBaseInfo * exchange,const E15_Id * id = 0);	//查保证金
	virtual void QueryCommissionRate(const char * ins,const ExchangeBaseInfo * exchange,const E15_Id * id = 0);	//查手续费

	virtual void ReqOrder(E15_TIF_OrderData * order) ;		//下单
	virtual void CancelOrder( E15_TIF_OrderData * order);	//撤单

	virtual int QueryAllMargin() ;			//查所有合约保证金
	virtual int QueryAllCommissionRate() ;	//查所有合约手续费

	virtual int NeedAuthen();
	//不同账户需要不同的appid和auth_code(目前各期货公司间不同)
	virtual void SetAuthenticate(const char * appid,const char * auth_code);	//支持穿透式监管的api，必须在start前调用

	virtual int QuerySettlementInfo();

	virtual void Bank2Future(long money);
	virtual void Future2Bank(long money);
	virtual void SetServerAddr(const char * addr);

	//国密
	virtual void SetPIN(const char * gm_type,const char * pin);
	virtual void SetUserProductInfo(const char * product_info);
	virtual E15_BrokerCtrl * GetControl();

public:
	void InitSdk(TradeApiMgr * mgr,const char * api_path,const char * data_path);
	E15_BrokerCtrl * broker_ctrl;
private:
	CTP_TradeSpi  * spi;

};


#endif
