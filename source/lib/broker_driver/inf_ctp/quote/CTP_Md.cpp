#include <string.h>
#include <time.h>
#include <math.h>

#include "E15_debug.h"
#include "E15_system.h"
#include "E15_file.h"

#include "CTP_Md.h"

#include "instrument_mgr.h"
#include "E15_quote_api.h"

#include "dt_conv.h"

#include "broker_ctrl.h"
/*
#ifdef Future_NoneCN
	long g_price_amplification = 1000000;
#else
	long g_price_amplification = 10000;
#endif
*/

CTP_MdSpi::CTP_MdSpi(QuoteApiMgr * mgr,const char * api_path,const char * _data_path)
{
	api_mgr = mgr;
	m_frontId = 0;
	m_sessionId = 0;

	m_RequestId = 0;

	m_api = 0;

	callback = 0;

	m_bLogin = 0;
	m_try_login = 0;
	m_connected = 0;
	m_invalid_user = 0;

	data_path.Sprintf("%s/sdk_quote/",_data_path);
	E15_FileApi::mkdir(data_path.c_str(), 00750);
}

CTP_MdSpi::~CTP_MdSpi()
{
	api_mgr->ReleaseCtpApi(m_api);
}

const char * CheckServerAddr(const char * addr ,long len);

void CTP_MdSpi::SetServerAddr(const char * addr )
{
	if( !addr )
		return ;
	const char * p = CheckServerAddr(addr,strlen(addr) );
	if( !p )
	{
		E15_Debug::Printf(0,"CTP_MdSpi::地址格式不正确 %s\n",addr);
		return ;
	}
	int i;
	int cnt = m_addr_list.Size();
	for( i=0; i< cnt ; i++)
	{
		if( m_addr_list.At(i)->Equal(p) )
			return ;
	}
	m_addr_list.Add(p);
}

int CTP_MdSpi::Init(const char * addr, const char * BrokerID, const char * AccountName, const char * pwd)
{
	m_Broker.Strcpy(BrokerID);
	m_Account.Reset();
	m_Account.utf8_2_gb18030(AccountName, strlen(AccountName) );
	m_Passwd.Strcpy(pwd);

	SetServerAddr(addr);
	return 1;
}


void CTP_MdSpi::Start(E15_QuoteCallback * dp)
{
	callback = dp;
	if( m_api )
		return ;
	doStart();
}

void CTP_MdSpi::doStart()
{
	if (!api_mgr)
		return ;
	int addr_cnt = m_addr_list.Size();
	if( addr_cnt < 1 )
		return ;

	unsigned int day = 0;
	unsigned int ms = 0;
	E15_SystemApi::GetDayTime(&day,&ms);

	if( !api_mgr->IsLoginTime(day,ms) )
	{
		callback->OnDisConnected(); //驱动下一次登录
		return ;
	}
	E15_FileApi::mkdir(data_path.c_str(), 00750);
	m_api = api_mgr->CreateCtpApi(data_path.c_str());
	if( !m_api )
		return ;
	m_api->ctp->RegisterSpi(this);
	int i;
	for( i=0; i< addr_cnt; i++ )
	{
		const char * addr = m_addr_list.At(i)->c_str();
		m_api->ctp->RegisterFront((char *) addr);

		E15_Debug::Printf(0, "CTP_MdSpi::RegisterFront %s ..\n",addr);
		E15_Debug::Log(0, "CTP_MdSpi::RegisterFront %s ..\n",addr);
	}

	m_api->ctp->Init();
}

void CTP_MdSpi::ReqUserLogin(int force)
{
	if( m_connected )
		return ;
	if( m_bLogin )
	{
		E15_Debug::Printf(0,"CTP_MdSpi::%s 行情服务器连接正常\n",m_Account.c_str());
		return ;
	}
	if( m_try_login )
	{
		E15_Debug::Printf(0,"CTP_MdSpi::%s 行情服务器登录中，请等待....\n",m_Account.c_str());
		return ;
	}

	unsigned int day = 0;
	unsigned int ms = 0;
	E15_SystemApi::GetDayTime(&day,&ms);

	if( m_invalid_user == day )
	{
		E15_Debug::PrintfNT(0, "CTP_MdSpi %s 登录失败，请检查账户和密码是否正确\n",m_Account.c_str());
		E15_Debug::Log(0, "CTP_MdSpi 登录失败，请检查账户和密码是否正确\n");
		return ; //账户不合法，当日不再进行登录
	}

	if( !m_api )
	{
		doStart();
		return ;
	}
	E15_Debug::PrintfNT(0, "Quote:: %s 连接未建立，等待连接中...\n",m_Account.c_str());
	E15_Debug::Log(0, "Quote:: 连接未建立，等待连接中...\n");
}

void CTP_MdSpi::Stop()
{
	if (!m_api)
		return;

	E15_Debug::Printf(0, "CTP_MdSpi::Stop \n");
	E15_Debug::Log(0, "CTP_MdSpi::Stop \n");

	api_mgr->ReleaseCtpApi(m_api);

	m_bLogin = 0;
	m_try_login = 0;
	m_connected = 0;
}

int CTP_MdSpi::SubscribeMarketData(const char * pInstrumentID)
{
	if (!m_api)
		return 0;

	if( !m_bLogin )
		return 0; //未登录成功
	char * InstrumentID[1];
	InstrumentID[0] = (char *) pInstrumentID;

	int ret = m_api->ctp->SubscribeMarketData(InstrumentID, 1);

	//E15_Debug::PrintfNT(0,"CTP_MdSpi::SubscribeMarketData(%s) ret = %d\n",pInstrumentID,ret);
	//E15_Debug::Log(0,"CTP_MdSpi::SubscribeMarketData(%s) ret = %d\n",pInstrumentID,ret);

	return ret;
}

int CTP_MdSpi::UnSubscribeMarketData(const char *pInstrumentID)
{
	if (!m_api)
		return 0;
	char * InstrumentID[1];
	InstrumentID[0] = (char *) pInstrumentID;
	int ret = m_api->ctp->UnSubscribeMarketData(InstrumentID, 1);
	return ret;
}

int CTP_MdSpi::SubscribeMarketData(const char * pInstrumentID[],int cnt)
{
	if (!m_api)
		return 0;

	if( !m_bLogin )
		return 0; //未登录成功

	char **id_list = (char **)pInstrumentID;
	int ret = 0;
	while( cnt > api_mgr->broker_ctrl->info->batch_subscribe_limit )
	{
		ret |= m_api->ctp->SubscribeMarketData(id_list, api_mgr->broker_ctrl->info->batch_subscribe_limit);
		id_list += api_mgr->broker_ctrl->info->batch_subscribe_limit;
		cnt -= api_mgr->broker_ctrl->info->batch_subscribe_limit;
	}
	if( cnt > 0 )
		ret |= m_api->ctp->SubscribeMarketData(id_list, cnt);
	return ret;
}

int CTP_MdSpi::UnSubscribeMarketData(const char *pInstrumentID[],int cnt)
{
	if (!m_api)
		return 0;
	char **id_list = (char **)pInstrumentID;
	int ret = 0;
	while( cnt > api_mgr->broker_ctrl->info->batch_subscribe_limit )
	{
		ret |= m_api->ctp->UnSubscribeMarketData(id_list, api_mgr->broker_ctrl->info->batch_subscribe_limit);
		id_list += api_mgr->broker_ctrl->info->batch_subscribe_limit;
		cnt -= api_mgr->broker_ctrl->info->batch_subscribe_limit;
	}
	if( cnt > 0 )
		ret |= m_api->ctp->UnSubscribeMarketData(id_list, cnt);

	return ret;
}

void CTP_MdSpi::OnFrontConnected()
{
	if (!m_api)
		return;

	m_connected = 1;

	m_try_login = true;
	CThostFtdcReqUserLoginField req;
	memset(&req, 0, sizeof(req));

	strcpy(req.BrokerID, m_Broker.c_str());
	strcpy(req.UserID, m_Account.c_str());
	strcpy(req.Password, m_Passwd.c_str());

	strcpy(req.UserProductInfo, "E15MD");

	m_api->ctp->ReqUserLogin(&req, m_RequestId++);
}

void CTP_MdSpi::OnFrontDisconnected(int nReason)
{
	E15_Debug::Printf(0, "%s CTP_MdSpi::OnFrontDisconnected Reason=%d\n",m_Account.c_str(), nReason);
	E15_Debug::Log(0, "CTP_MdSpi::OnFrontDisconnected Reason=%d\n", nReason);

	m_bLogin = 0;
	m_try_login = 0;
	m_connected = 0;

	m_frontId = 0;
	m_sessionId = 0;

	callback->OnDisConnected();
}



void CTP_MdSpi::OnRspUserLogin(CThostFtdcRspUserLoginField *pRspUserLogin, CThostFtdcRspInfoField *pRspInfo, int nRequestID, bool bIsLast)
{
	m_try_login = 0;
	if (!bIsLast || ((pRspInfo) && (pRspInfo->ErrorID != 0)) )
	{
		m_bLogin = false;
		E15_String utf8;
		utf8.gb18030_2_utf8(pRspInfo->ErrorMsg, strlen(pRspInfo->ErrorMsg));
		E15_Debug::Printf(0, "CTP_MdSpi::User(%s) Login Failure ErrCode:%d, ErrMsg:%s \n",m_Account.c_str(), pRspInfo->ErrorID, utf8.c_str());
		E15_Debug::Log(0, "CTP_MdSpi::User Login Failure ErrCode:%d, ErrMsg:%s \n", pRspInfo->ErrorID, utf8.c_str());

		if( (3 == pRspInfo->ErrorID ) || (48 == pRspInfo->ErrorID ) ) //不合法的登录
		{
			//<error id="INVALID_INVESTORIDORPASSWORD" value="48" prompt="CTP:无效的投资者或者密码"/>
			//<error id="INVALID_LOGIN" value="3" prompt="CTP:不合法的登录"/>
			E15_SystemApi::GetDayTime(&m_invalid_user,0);//账户密码错误，当日不允许再登,避免账户被锁
		}
		callback->OnLoginFailed(m_invalid_user);

		return;
	}

	m_frontId = pRspUserLogin->FrontID;
	m_sessionId = pRspUserLogin->SessionID;
	E15_Debug::Printf(0, "CTP_MdSpi::OnRspUserLogin %s FrontID=%d , SessionID=%d\n",m_Account.c_str(), m_frontId, m_sessionId);
	E15_Debug::Log(0, "CTP_MdSpi::OnRspUserLogin FrontID=%d , SessionID=%d\n", m_frontId, m_sessionId);

	m_bLogin = 1;
	m_try_login = 0;

	if (!callback)
		return;

	unsigned int trading_day = YYYYMMDD2Int(pRspUserLogin->TradingDay);
	unsigned int trading_time = HHMISS2time(pRspUserLogin->LoginTime);

	callback->OnLogin(trading_day, trading_time);
}

void CTP_MdSpi::OnRspUserLogout(CThostFtdcUserLogoutField *pUserLogout, CThostFtdcRspInfoField *pRspInfo, int nRequestID, bool bIsLast)
{
	m_bLogin = 0;
}

void CTP_MdSpi::OnRspSubMarketData(CThostFtdcSpecificInstrumentField *pSpecificInstrument, CThostFtdcRspInfoField *pRspInfo, int nRequestID, bool bIsLast)
{
}

long CheckActionDay(CThostFtdcDepthMarketDataField *pDepthMarketData, unsigned int trading_day, unsigned int trading_time)
{
	struct tm * r;
	time_t t = time(0);
#ifdef WIN32
	r = localtime((time_t*)&t);
#else
	struct tm result;
	r = localtime_r(&t, &result);
#endif
	if (!r)
	{
		E15_Debug::Log(0, "转换时间失败 t = %ld\n", t);
		return 0;
	}

	//本地的年月日
	unsigned int action_day = (r->tm_year + 1900) * 10000 + (r->tm_mon + 1) * 100 + r->tm_mday; //年月日
	//本地时间
	unsigned int action_time = r->tm_hour * 10000 + r->tm_min * 100 + r->tm_sec;

	//校正交易发生日action_day
	do
	{

		if (trading_time > action_time)
		{
			//情况1：action_day > trading_day,本地时间与服务器真实时间误差,跨0点，假定本地时间误差在秒级， , （trading_time - action_time）> 23*3600
			//情况2: action_day < trading_day,本地时间与服务器真实时间误差,且本地时间慢于服务器，假定本地时间误差在秒级， (trading_time - action_time) < 600 //最大允许误差10分钟
			int diff = diff_time_hhmiss(trading_time, action_time);
			if (diff > 23 * 3600) //本机跨0点，本机时间快于服务器
			{   //此时，服务器还没有跨0点，应该以服务器为准，日期不做切换，action_day回退一天
				t -= 24 * 3600;

#ifdef WIN32
	r = localtime((time_t*)&t);
#else
	r = localtime_r(&t, &result);
#endif
				if (!r)
				{
					E15_Debug::Log(0, "转换时间失败 t = %ld\n", t);
					return 0;
				}
				action_day = (r->tm_year + 1900) * 10000 + (r->tm_mon + 1) * 100 + r->tm_mday; //年月日
				break;
			}
			if( diff > 1*3600 )
			{
				//if(trading_time > 210000000 && action_time < 90000000 )
				{
					return 0; //当每天早上7点左右自动连接服务器后，可能有昨日夜盘数据再传输
				}
			}
			break; //小误差，无需调整，日期不一致应该是夜盘数据结算日期和交易实际发生自然日不一致
		}

		int diff = diff_time_hhmiss(action_time, trading_time);
		if (diff > 23 * 3600) //服务器时间跨0点，本机时间慢于服务器
		{   //此时，服务器还没有跨0点，应该以服务器为准，日期不做切换，action_day前进1个交易日
			action_day = trading_day; //服务器0点以后的数据，trading_day应该等于action day
			break;
		}
		if( diff > 3600 )
		{
			//if(trading_time <= 10000000 && action_time > 20000000 )
			{
				return 0; //当每天早上7点左右自动连接服务器后，可能有昨日夜盘数据再传输,直接忽略即可
			}
		}
		break; //小误差，无需调整，日期不一致应该是夜盘数据结算日期和交易实际发生自然日不一致
	} while (0);

	return action_day;
}

const long long price_val_over = ( 0x7fffffffll << 13 );

long long ctp_get_valid_price(double p,long long def,long amplification)
{
	if( memcmp(&p,"\xff\xff\xff\xff\xff\xff\xef\x7f",sizeof(p)) == 0 )
		return def;
	// if( isnan(p) )
	// 	return def;
	// if( !isnormal(p) )
	// 	return def;
	long long ret = 0;
	ret = (p + 0.0000000001)*amplification;
	// if( ret > price_val_over)
	// 	return def;
	// if( ret < -price_val_over )
	// 	return def;
	return ret;
}

void CTP_MdSpi::OnRtnDepthMarketData(CThostFtdcDepthMarketDataField *pDepthMarketData)
{
	// static unsigned long m_depth_group_cnt = 0;
	// m_depth_group_cnt++;

	// E15_Debug::Log(0,"OnRtnDepthMarketData %lu  %s:%s:%s:%d\n",m_depth_group_cnt,pDepthMarketData->ExchangeID,pDepthMarketData->InstrumentID,pDepthMarketData->UpdateTime,pDepthMarketData->UpdateMillisec);
	// return ;
	//ExchangeTypeIndex type = _get_exchange_type( pDepthMarketData->ExchangeID );
	if (!callback)
	{
		static unsigned long index = 0;
		index++;
		if ((index & 0x1f) == 0)
		{
			E15_Debug::Printf(0, "[time:ms] 合约 [价格:成交量:成交金额] [买1价:买1量] [卖1价:卖1量] %s\n",m_Account.c_str());
			E15_Debug::Log(0, "[time:ms] 合约 [价格:成交量:成交金额] [买1价:买1量] [卖1价:卖1量]\n");
		}

		E15_Debug::Printf(0, "[%s:%03d] %s [%.3f:%10d:%18.3f] [%.3f:%8d] [%.3f:%8d] %s\n", pDepthMarketData->UpdateTime, pDepthMarketData->UpdateMillisec, pDepthMarketData->InstrumentID, pDepthMarketData->LastPrice, pDepthMarketData->Volume, pDepthMarketData->Turnover, pDepthMarketData->BidPrice1, pDepthMarketData->BidVolume1, pDepthMarketData->AskPrice1, pDepthMarketData->AskVolume1,m_Account.c_str());
		E15_Debug::Log(0, "[%s:%03d] %s [%.3f:%10d:%18.3f] [%.3f:%8d] [%.3f:%8d]\n", pDepthMarketData->UpdateTime, pDepthMarketData->UpdateMillisec, pDepthMarketData->InstrumentID, pDepthMarketData->LastPrice, pDepthMarketData->Volume, pDepthMarketData->Turnover, pDepthMarketData->BidPrice1, pDepthMarketData->BidVolume1, pDepthMarketData->AskPrice1, pDepthMarketData->AskVolume1);
		return ;
	}

	// if( strcmp(pDepthMarketData->InstrumentID,"OI501") == 0 )
	// {
	// 	E15_Debug::Printf(0, "[%s:%03d] %s [%.3f:%10d:%18.3f] [%.3f:%8d] [%.3f:%8d] %s\n", pDepthMarketData->UpdateTime, pDepthMarketData->UpdateMillisec, pDepthMarketData->InstrumentID, pDepthMarketData->LastPrice, pDepthMarketData->Volume, pDepthMarketData->Turnover, pDepthMarketData->BidPrice1, pDepthMarketData->BidVolume1, pDepthMarketData->AskPrice1, pDepthMarketData->AskVolume1,m_Account.c_str());		
	// }

	unsigned int trading_day = YYYYMMDD2Int(pDepthMarketData->TradingDay);
	unsigned int trading_time = HHMISS2time(pDepthMarketData->UpdateTime);
	unsigned int action_day = 0;

	if( api_mgr->broker_ctrl->info->CheckActionDay )
		action_day = CheckActionDay(pDepthMarketData, trading_day, trading_time);
	else
		action_day = YYYYMMDD2Int(pDepthMarketData->ActionDay);

	if( action_day == 0 ) //时间不对，无效数据(重复的数据)
		return ;

	E15_QIF_DepthData * data = callback->CreateDepthData(pDepthMarketData->InstrumentID);
	if( !data )
		return ;		

	data->depth->base.price_amplification = api_mgr->broker_ctrl->info->amplification;
	long long SettlementPrice = ctp_get_valid_price(pDepthMarketData->SettlementPrice,0,data->depth->base.price_amplification);
	do
	{	
		if( SettlementPrice !=  0)
		{
//			E15_Debug::Log(0, "[%s:%03d] %s [%.3f:%10d:%18.3f] [%.3f:%8d] [%.3f:%8d]\n", pDepthMarketData->UpdateTime, pDepthMarketData->UpdateMillisec, pDepthMarketData->InstrumentID, pDepthMarketData->LastPrice, pDepthMarketData->Volume, pDepthMarketData->Turnover, pDepthMarketData->BidPrice1, pDepthMarketData->BidVolume1, pDepthMarketData->AskPrice1, pDepthMarketData->AskVolume1);
			break;
		}
		if( !api_mgr->IsLoginTime(action_day, trading_time*1000) )
		{
			delete data;
			return ;
		}
	} while (0);

	long long LastPrice = ctp_get_valid_price(pDepthMarketData->LastPrice,0,data->depth->base.price_amplification);

	if( (SettlementPrice == 0) && (LastPrice == 0) )
	{
		delete data;
		return; //错误的数据
	}

	data->depth->base.nActionDay = action_day;
	data->depth->base.nTradeDay = trading_day;

	data->depth->base.nTime = trading_time * 1000 + pDepthMarketData->UpdateMillisec;

	data->depth->base.nPrice = LastPrice;

	data->depth->base.iVolume = pDepthMarketData->Volume;

	data->depth->base.OpenInterest = pDepthMarketData->OpenInterest; //期货有，股票没有
	data->depth->base.AveragePrice = 0;//(pDepthMarketData->AveragePrice + 0.0000000001) * 10000;

	//节省空间，历史数据只保存一档行情
	data->depth->base.bid_ask.Bid = ctp_get_valid_price(pDepthMarketData->BidPrice1,LastPrice,data->depth->base.price_amplification);
	data->depth->base.bid_ask.BidVolume = pDepthMarketData->BidVolume1;
	data->depth->base.bid_ask.Ask = ctp_get_valid_price(pDepthMarketData->AskPrice1,LastPrice,data->depth->base.price_amplification);
	data->depth->base.bid_ask.AskVolume = pDepthMarketData->AskVolume1;

	data->depth->fix.PreClose = ctp_get_valid_price(pDepthMarketData->PreClosePrice,0,data->depth->base.price_amplification);

	if( data->depth->base.iVolume > 0)
	{
		data->depth->base.dyn.HighestPrice = ctp_get_valid_price(pDepthMarketData->HighestPrice,0,data->depth->base.price_amplification);
		data->depth->base.dyn.LowestPrice = ctp_get_valid_price(pDepthMarketData->LowestPrice,0,data->depth->base.price_amplification);
		data->depth->fix.OpenPrice = ctp_get_valid_price(pDepthMarketData->OpenPrice,0,data->depth->base.price_amplification);
	}
	else
	{
		data->depth->base.dyn.HighestPrice = data->depth->fix.PreClose;
		data->depth->base.dyn.LowestPrice = data->depth->fix.PreClose;
		data->depth->fix.OpenPrice = data->depth->fix.PreClose;
	}

	data->depth->base.dyn.UpperLimitPrice = ctp_get_valid_price(pDepthMarketData->UpperLimitPrice,0,data->depth->base.price_amplification);
	data->depth->base.dyn.LowerLimitPrice = ctp_get_valid_price(pDepthMarketData->LowerLimitPrice,0,data->depth->base.price_amplification);
	data->depth->fix.PreSettlementPrice = ctp_get_valid_price(pDepthMarketData->PreSettlementPrice,0,data->depth->base.price_amplification);

	data->depth->fix.SettlementPrice = SettlementPrice;

	data->depth->fix.PreOpenInterest = pDepthMarketData->PreOpenInterest ;//昨持仓量

	data->depth->base.dyn.AveragePrice = ctp_get_valid_price(pDepthMarketData->AveragePrice,0,data->depth->base.price_amplification);
	data->depth->base.iTurnover = ctp_get_valid_price(pDepthMarketData->Turnover,0,data->depth->base.price_amplification);

	do
	{
		if( api_mgr->broker_ctrl->info->depth_deep < 2 )
			break;

		MarketBidAsk * bid_ask = data->InitBidAsk(api_mgr->broker_ctrl->info->depth_deep - 1);
        TThostFtdcPriceType    * BidPrice = &pDepthMarketData->BidPrice2;
        TThostFtdcVolumeType   * BidVolume = &pDepthMarketData->BidVolume2;
        TThostFtdcPriceType    * AskPrice = &pDepthMarketData->AskPrice2;
        TThostFtdcVolumeType   * AskVolume = &pDepthMarketData->AskVolume2;

		long long offset = &pDepthMarketData->BidPrice2 - &pDepthMarketData->BidPrice1;
		for( int i= 0;i< api_mgr->broker_ctrl->info->depth_deep -1;i++)
		{
			bid_ask[i].Bid = ctp_get_valid_price(*BidPrice,0,data->depth->base.price_amplification);
			bid_ask[i].BidVolume = *BidVolume;
			bid_ask[i].Ask = ctp_get_valid_price(*AskPrice,0,data->depth->base.price_amplification);
			bid_ask[i].AskVolume = *AskVolume;

			BidPrice = (TThostFtdcPriceType*)( ((char *)BidPrice) + offset);
			BidVolume = (TThostFtdcVolumeType*)( ((char *)BidVolume) + offset);
			AskPrice = (TThostFtdcPriceType*)( ((char *)AskPrice) + offset);
			AskVolume = (TThostFtdcVolumeType*)( ((char *)AskVolume) + offset);

		}
	} while (0);

	data->depth->base.tick_volume = 0;

	callback->OnDepthData(data,SettlementPrice != 0 );
}

