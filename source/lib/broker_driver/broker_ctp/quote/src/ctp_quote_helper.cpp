#include "E15_system.h"
#include "E15_debug.h"

#include "ctp_quote_helper.h"
#include "CTP_Md.h"


QuoteHelperCtp::QuoteHelperCtp()
{
	spi = 0;//
	qi = new E15_QueueItem;
}

QuoteHelperCtp::~QuoteHelperCtp()
{
	spi->Stop();
	delete spi;
	delete qi;
}


void QuoteHelperCtp::InitSdk(QuoteApiMgr * mgr,const char * api_path,const char * data_path)
{
	spi = new CTP_MdSpi(mgr,api_path,data_path);
}

void QuoteHelperCtp::Init(const char * broker_id,const char * user,const char * pwd ,const char * addr )
{
	E15_String path_str;
	spi->Init(addr,broker_id,user,pwd);
}

void QuoteHelperCtp::SetServerAddr(const char * addr)
{
	spi->SetServerAddr(addr);
}

void QuoteHelperCtp::Start(E15_QuoteCallback * callback)
{
	if( spi )
		spi->Start( callback);
}

void QuoteHelperCtp::Stop()
{
	spi->Stop();
}

void QuoteHelperCtp::ReLogin(int force)
{
	if( spi )
		spi->ReqUserLogin(force);
}

int QuoteHelperCtp::QueryInstrument(E15_InstrumentCallback * cb) //查询合约列表，返回0表示不支持,此时只能从交易插件获取合约列表(CTP恶心设计)
{
	return 0;
}

int QuoteHelperCtp::SubscribeMarketData(const char * pInstrumentID,const ExchangeBaseInfo * exchange)	//订阅行情
{
	return spi->SubscribeMarketData(pInstrumentID);
}

int QuoteHelperCtp::UnSubscribeMarketData(const char *pInstrumentID,const ExchangeBaseInfo * exchange)	//取消订阅
{
	return spi->UnSubscribeMarketData(pInstrumentID);
}

int QuoteHelperCtp::SubscribeMarketData(const char **  ins_list,int cnt,const ExchangeBaseInfo * exchange )	//订阅行情
{
	return spi->SubscribeMarketData(ins_list,cnt);
}

int QuoteHelperCtp::UnSubscribeMarketData(const char **  ins_list,int cnt,const ExchangeBaseInfo * exchange )	//取消订阅
{
	return spi->UnSubscribeMarketData(ins_list,cnt);
}

int QuoteHelperCtp::IsLoginTime(unsigned int day,unsigned int t)
{
	//return Is_Login_Time(day,t);
	return broker_ctrl->is_login_time(day, t);
}

E15_BrokerCtrl * QuoteHelperCtp::GetControl()
{
	return broker_ctrl;
}