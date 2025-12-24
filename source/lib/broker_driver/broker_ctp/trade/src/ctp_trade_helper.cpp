#include "E15_system.h"

#include "ctp_trade_helper.h"
#include "CTP_Trade.h"

TradeHelperCtp::TradeHelperCtp()
{
	spi = 0;//
}

TradeHelperCtp::~TradeHelperCtp()
{
	if( !spi )
		return ;
	spi->Stop();
	delete spi;
}


//extern long g_price_amplification;

int TradeHelperCtp::IsSupportBullAndBearPos()
{
#ifdef Future_NoneCN
	return 0;
#else
	return 1;
#endif
	return 0;
}

long  TradeHelperCtp::GetMagnification()
{
	return broker_ctrl->info->amplification;
}

int TradeHelperCtp::IsLoginTime(unsigned int day,unsigned int t)
{
	//return Is_Login_Time(day,t);
	return broker_ctrl->is_login_time(day, t);
}


void TradeHelperCtp::InitSdk(TradeApiMgr * mgr,const char * api_path,const char * data_path)
{
	spi = new CTP_TradeSpi(mgr,api_path,data_path);
}

void TradeHelperCtp::Init(const char * broker_id,const char * user,const char * pwd ,const char * addr)
{
	spi->Init(broker_id,user,pwd,addr);
}

void TradeHelperCtp::SetServerAddr(const char * addr)
{
	spi->SetServerAddr(addr);
}

void TradeHelperCtp::Start(E15_TradeCallback * callback,E15_InstrumentCallback * cb)
{
	if( spi )
		spi->Start( callback,cb);
}


void TradeHelperCtp::Stop()
{
	if( !spi )
		return ;
	spi->Stop();
}

void TradeHelperCtp::ReLogin(int force )
{
	spi->ReqUserLogin(force);
}

long TradeHelperCtp::GetDelayBetweenReq()
{
	return spi->GetDelayBetweenReq();
}

int TradeHelperCtp::QueryInstrument(E15_InstrumentCallback * cb) //查询合约列表，返回0表示不支持,此时只能从交易插件获取合约列表(CTP恶心设计)
{
	return spi->ReqQryInstrument(cb);
}

void TradeHelperCtp::QueryOrder() //查询订单
{
	spi->ReqQryOrder();
}

void TradeHelperCtp::QueryPosition()
{
	spi->ReqQryInvestorPositionDetail();
}

int TradeHelperCtp::QueryAllMargin()			//查所有合约保证金
{
	return 0;
}

int TradeHelperCtp::QueryAllCommissionRate()	//查所有合约手续费
{
	return 0;
}

void TradeHelperCtp::QueryMargin(const char * ins,const ExchangeBaseInfo * exchange,const E15_Id * id  )	//查保证金
{
	spi->ReqQryInstrumentMarginRate(ins,id);
}

void TradeHelperCtp::QueryCommissionRate(const char * ins,const ExchangeBaseInfo * exchange,const E15_Id * id )	//查手续费
{
	spi->ReqQryInstrumentCommissionRate(ins,id);
}

void TradeHelperCtp::ConfirmSettlementInfo()
{
	spi->ReqConfirmSettlement();
}

void TradeHelperCtp::QueryTradingAccount()
{
	spi->QueryTradingAccount();
}

void TradeHelperCtp::ReqOrder( E15_TIF_OrderData * order)
{
	spi->ReqOrder(order->ExchangeID()->c_str(),order->ins, order);
}

void TradeHelperCtp::CancelOrder( E15_TIF_OrderData * order)	//撤单
{
	spi->ReqOrderAction(order->ExchangeID()->c_str(),order->ins, order->sid);
}


int TradeHelperCtp::NeedAuthen()
{
	return broker_ctrl->info->need_auth;
}

//不同账户需要不同的appid和auth_code(目前各期货公司间不同)
void TradeHelperCtp::SetAuthenticate(const char * appid,const char * auth_code)	//支持穿透式监管的api，必须在start前调用
{
	if( !broker_ctrl->info->need_auth )
		return ;
	spi->SetAuth(appid,auth_code);
}

void TradeHelperCtp::SetPIN(const char * gm_type,const char * pin)
{
	spi->SetPIN(gm_type,pin);
}

void TradeHelperCtp::SetUserProductInfo(const char * product_info)
{
	spi->SetUserProductInfo(product_info);
}

int TradeHelperCtp::QuerySettlementInfo()
{
	return spi->QuerySettlementInfo();
}

void TradeHelperCtp::Bank2Future(long money)
{
	spi->Bank2Future(money);
}

void TradeHelperCtp::Future2Bank(long money)
{
	spi->Future2Bank(money);
}

E15_BrokerCtrl * TradeHelperCtp::GetControl()
{
	return broker_ctrl;
}

/*

extern "C"
{
E15_TradeInterface_API E15_TradeApi * Create_E15_TradeApi()
{
	return new TradeHelperCtp;
}
};
*/
