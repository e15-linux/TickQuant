#include <unistd.h>
#include <string.h>
#include <stdlib.h>
#include <stdio.h>

#include "E15_debug.h"
#include "E15_system.h"
#include "E15_file.h"
#include "E15_trade_api.h"
#include "CTP_Trade.h"
#include "dt_conv.h"

#ifdef GM_SSL
#include "gm_helper.h"
#endif
/*

#ifdef Future_NoneCN
	long g_price_amplification = 1000000;
#else
	long g_price_amplification = 10000;
#endif

*/

inline unsigned int convert_server_time(const char * st)
{
	//相对于当天0点的秒数
	if (st[0] > '9')
		return 0;
	if (st[0] < '0')
		return 0;
	unsigned int ret = 0;
	ret = ((st[0] - '0') * 10 + (st[1] - '0')) * 3600;
	ret += ((st[3] - '0') * 10 + (st[4] - '0')) * 60;
	ret += (st[6] - '0') * 10 + (st[7] - '0');
	return ret;
}

CTP_TradeSpi::CTP_TradeSpi(TradeApiMgr * mgr,const char * _api_path,const char * _data_path)
{
	m_is_connected = 0;
	m_api = 0;
	m_nRequestId = 1;
	m_bLogin = false;
	m_try_login = false;
	m_try_time = 0;
	m_req_time = 0;
	m_invalid_user = 0;

	m_bRunning = 0;

	api_mgr = mgr;
	data_path.Sprintf("%s/ctp_sdk_trade/",_data_path);
	E15_FileApi::mkdir(data_path.c_str(), 00750);
	server_time = 0;
	server_date = 0;

	tcb = 0;
	icb = 0;

	m_diff_ms = 0;

	tv_sec = 0;
	tv_usec = 0;

	tv_sec2 = 0;
	tv_usec2 = 0;

	tv_sec3 = 0;
	tv_usec3 = 0;

	m_money = 0;
	FrozenMoney = 0;

	req_sec = 0;
	req_usec = 0;

	m_appid = 0;
	m_authcode = 0;

	m_auth_failed = 0;
	m_ConfirmDay = 0;
	m_pin_code = 0;

	gm_helper = 0;
}

CTP_TradeSpi::~CTP_TradeSpi()
{
	Stop();
#ifdef GM_SSL
	delete gm_helper;
#endif	
	api_mgr = 0;
}

const char * CheckServerAddr(const char * addr ,long len);


void CTP_TradeSpi::SetServerAddr(const char * addr)
{
	if( !addr )
		return ;
	const char * p = CheckServerAddr(addr,strlen(addr) );
	if( !p )
	{
		E15_Debug::Printf(0,"CTP_TradeSpi::地址格式不正确 %s\n",addr);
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

int CTP_TradeSpi::Init(const char * BrokerID, const char * AccountName, const char * pwd,const char * addr)
{
	if (m_api != 0) //已经初始化过
		return 0;

	if (!api_mgr)
		return 0;

	SetServerAddr(addr);

	m_Broker.Strcpy(BrokerID);

	m_AccountDisplay.Strcpy(AccountName);
	m_Account.iconv_gb18030(AccountName, strlen(AccountName) );

	m_Passwd.Strcpy(pwd);

	return 1;
}

void CTP_TradeSpi::SetAuth(const char * appid,const char * auth_code)
{
	appid_buf.Strcpy(appid);
	autocode_buf.Strcpy(auth_code);

	m_appid = appid_buf.c_str();
	m_authcode = autocode_buf.c_str();
}

void CTP_TradeSpi::SetPIN(const char * gm_type,const char * pin)
{
#ifdef GM_SSL	
	delete gm_helper;
	gm_helper = GM_Helper_Create2(gm_type);
	pin_buf.Strcpy(pin);
	m_pin_code = pin_buf.c_str();
#endif	
}

void CTP_TradeSpi::SetUserProductInfo(const char * info_str)
{
	user_product_info.Strcpy(info_str);
}

void CTP_TradeSpi::ReqAuth()
{
	if( !m_appid )
		return ;
	if( !m_authcode )
		return ;

	if( !m_api )
		return ;

	CThostFtdcReqAuthenticateField field;
	memset(&field,0,sizeof(field));
	E15_STRNCPY(field.BrokerID,m_Broker.c_str() );
	E15_STRNCPY(field.UserID,m_Account.c_str() );
	E15_STRNCPY(field.AuthCode,m_authcode);

//#ifdef CTP_AUTH_AppID
	E15_STRNCPY(field.AppID,m_appid);
//#endif


	E15_Debug::Printf(0,"ReqAuth field.BrokerID=%s,field.UserID=%s Authcode= %s field.AppID=%s\n",field.BrokerID,field.UserID,field.AuthCode,field.AppID);

	m_api->ctp->ReqAuthenticate(&field, m_nRequestId++);

}

int CTP_TradeSpi::QuerySettlementInfo()
{
	if( !m_bLogin )
		return 0;
	if( m_ConfirmDay == server_date )
	{
		//已经查询过
		E15_String * utf8 = new E15_String ;
		utf8->iconv_utf8(m_ConfirmInfo.c_str(),m_ConfirmInfo.Length());
		//E15_Debug::Printf(0,"%s 确认单:%d:\n%s\n",pSettlementInfo->TradingDay,pSettlementInfo->SettlementID,m_ConfirmInfoUtf8.c_str() );
		tcb->RtnQryConfirmInfo(utf8);
		delete utf8;

		return 1;
	}

	m_ConfirmInfo.Reset();

	CThostFtdcQrySettlementInfoField info = { 0 };

	strcpy(info.BrokerID,m_Broker.c_str() );
	strcpy(info.InvestorID,m_Account.c_str() );

	int ret = m_api->ctp->ReqQrySettlementInfo(&info, m_nRequestId++);
	//查询
	return ret == 0;
}

void CTP_TradeSpi::OnRspQrySettlementInfo(CThostFtdcSettlementInfoField *pSettlementInfo, CThostFtdcRspInfoField *pRspInfo, int nRequestID, bool bIsLast)
{
	if( pSettlementInfo )
		m_ConfirmInfo.Strcat(pSettlementInfo->Content);
	if( !bIsLast )
		return ;

	m_ConfirmDay = server_date;
	E15_String * utf8 = new E15_String ;
	utf8->iconv_utf8(m_ConfirmInfo.c_str(),m_ConfirmInfo.Length());

	//E15_Debug::Printf(0,"%s 确认单:%d:\n%s\n",pSettlementInfo->TradingDay,pSettlementInfo->SettlementID,m_ConfirmInfoUtf8.c_str() );
	tcb->RtnQryConfirmInfo(utf8);
	delete utf8;
}

void CTP_TradeSpi::OnRspAuthenticate(CThostFtdcRspAuthenticateField *pRspAuthenticateField, CThostFtdcRspInfoField *pRspInfo, int nRequestID, bool bIsLast)
{
	E15_Debug::Printf(0, "OnRspAuthenticate\n");
	do
	{
		if( !pRspInfo )
			break;
		if( pRspInfo->ErrorID != 0 )
			break;
		//建立了正确的连接
		tcb->OnConnected();//需要请求登录
		return ;
	}while(0);

	m_auth_failed = 1;
	if( pRspInfo )
	{
		E15_String utf8;
		utf8.iconv_utf8(pRspInfo->ErrorMsg, strlen(pRspInfo->ErrorMsg));

		E15_Debug::Printf(0, "认证失败，ErrorID = %d %s\n",pRspInfo->ErrorID,utf8.c_str() );
		tcb->Log(0, "认证失败，ErrorID = %d %s\n",pRspInfo->ErrorID,utf8.c_str() );

		if( pRspInfo->ErrorID == 7 || pRspInfo->ErrorID == 8 )
		{
			m_auth_failed = 0;
		}
		return ;
	}
	E15_Debug::Printf(0, "认证失败\n");
	tcb->Log(0, "认证失败 \n" );

}

void CTP_TradeSpi::Start(E15_TradeCallback * dp,E15_InstrumentCallback * _icb)
{
	if( dp )
		tcb = dp;
	icb = _icb;

	if (m_bRunning)
		return;

	int addr_cnt = m_addr_list.Size();
	if( addr_cnt < 1 )
		return ;

	unsigned int day = 0;
	unsigned int ms = 0;
	E15_SystemApi::GetDayTime(&day,&ms);
	if( !api_mgr->IsLoginTime(day,ms) )
	{
		tcb->OnLoginFailed(m_invalid_user);
		return ;
	}

	m_api = api_mgr->CreateCtpApi(data_path.c_str());
	if( !m_api )
		return ;
	m_api->ctp->RegisterSpi(this);

	int i;
	for( i=0; i< addr_cnt; i++ )
	{
		const char * addr = m_addr_list.At(i)->c_str();
		m_api->ctp->RegisterFront((char *) addr);

		E15_Debug::Printf(0, "%s CTP_TradeSpi::RegisterFront %s ..\n",m_AccountDisplay.c_str(),addr);
		tcb->Log   (0, "CTP_TradeSpi:: RegisterFront %s ..\n",addr);
	}

	m_api->ctp->SubscribePrivateTopic(THOST_TERT_QUICK);
	//m_api->ctp->SubscribePrivateTopic(THOST_TERT_RESTART);
	m_api->ctp->SubscribePublicTopic(THOST_TERT_RESTART);
	//m_api->ctp->SubscribePublicTopic(THOST_TERT_QUICK);
	m_bRunning = true;
	m_api->ctp->Init();
}

void CTP_TradeSpi::Restart()
{
	if( m_api )
		return ;
	if( !api_mgr )
		return;

	int addr_cnt = m_addr_list.Size();
	if( addr_cnt < 1 )
		return ;

	m_is_connected = 0;
	m_nRequestId = 1;
	m_bLogin = false;
	m_try_login = false;
	m_try_time = 0;
	m_req_time = 0;

	m_bRunning = 0;

	server_time = 0;
	server_date = 0;

	m_diff_ms = 0;

	tv_sec = 0;
	tv_usec = 0;

	tv_sec2 = 0;
	tv_usec2 = 0;

	tv_sec3 = 0;
	tv_usec3 = 0;

	m_api = api_mgr->CreateCtpApi(data_path.c_str());
	if (!m_api)
	{
		E15_Debug::Printf(0, "%s Restart error m_api = NULL \n",m_AccountDisplay.c_str());
		tcb->Log   (0, "Restart error m_api = NULL \n");
		return ;
	}

	E15_Debug::Printf(0, "%s Restart RegisterSpi ..\n",m_AccountDisplay.c_str());
	tcb->Log   (0, "Restart RegisterSpi .. \n");

	m_api->ctp->RegisterSpi(this);


	int i;
	for( i=0; i< addr_cnt; i++ )
	{
		const char * addr = m_addr_list.At(i)->c_str();
		m_api->ctp->RegisterFront((char *) addr);
		E15_Debug::Printf(0, "%s CTP_TradeSpi:: RegisterFront %s ..\n",m_AccountDisplay.c_str(),addr);
		tcb->Log   (0, "CTP_TradeSpi:: RegisterFront %s ..\n",addr);
	}

	m_api->ctp->SubscribePrivateTopic(THOST_TERT_QUICK);
	//m_api->ctp->SubscribePublicTopic(THOST_TERT_RESTART);
	//m_api->ctp->SubscribePublicTopic(THOST_TERT_QUICK);
	m_api->ctp->SubscribePublicTopic(THOST_TERT_RESTART);


	m_bRunning = true;

	m_api->ctp->Init();

}

void CTP_TradeSpi::Stop()
{
	if (!m_api)
		return;

	if (!m_bRunning)
		return;
	m_bRunning = false;

	server_date = 0;
	m_bLogin = 0;
	m_try_login = 0;
	m_try_time = 0; //上一次登录尝试的时间戳
	m_req_time = 0; //上一次调用登陆函数的时间戳

	api_mgr->ReleaseCtpApi(m_api);

}


void CTP_TradeSpi::OnHeartBeatWarning(int nTimeLapse)
{
	if( m_is_connected )
		return ;
	//没有连接成功
	E15_Debug::Printf(0, "%s CTP_TradeSpi::OnHeartBeatWarning nTimeLapse: %d,主动重联\n",m_AccountDisplay.c_str(), nTimeLapse);
	tcb->Log(0, "CTP_TradeSpi::OnHeartBeatWarning nTimeLapse: %d,主动重联\n", nTimeLapse);

	m_api->ctp->Init();
}

void CTP_TradeSpi::OnFrontDisconnected(int nReason)
{
	if( !m_is_connected )
	{
		if( disconnected_notify_flag )
			return ;
	}
	m_is_connected = 0;
	m_bLogin = false;
	m_try_login = false;

	disconnected_notify_flag = 1;
	tcb->OnDisConnected();

	E15_Debug::Printf(0, "%s CTP_TradeSpi::OnFrontDisconnected Reason: %d\n",m_AccountDisplay.c_str(), nReason);
	tcb->Log(0, "CTP_TradeSpi::OnFrontDisconnected Reason: %d\n", nReason);
}


void CTP_TradeSpi::OnFrontConnected()
{
	//用户登录请求
	m_is_connected = true;
	disconnected_notify_flag = 0;
	m_req_time = 0;
	m_try_time = 0;

	E15_Debug::PrintfNT(0, "%s CTP_TradeSpi::OnFrontConnected m_try_login=%d,m_bLogin = %d\n",m_AccountDisplay.c_str(),m_try_login,m_bLogin);
	tcb->Log(0, "CTP_TradeSpi::OnFrontConnected m_try_login=%d,m_bLogin = %d\n",m_try_login,m_bLogin);

	if( m_try_login )
		return ;
	if ( m_bLogin ) //已经登录过
		return;

	do
	{
		if( !m_appid )
			break;
		if( !m_authcode )
			break;

		if( m_auth_failed )
			return ;

		if( !gm_helper )
		{
			ReqAuth();
			return ;
		}
		//国密模式登陆
		ReqUserLoginSM(0);
		return ;
	}while(0);

	tcb->OnConnected();//需要请求登录
}


void CTP_TradeSpi::ReqUserLogout()
{
	if( !m_bLogin )
		return ;

	CThostFtdcUserLogoutField req;
	memset(&req, 0, sizeof(req));
	strcpy(req.BrokerID, m_Broker.c_str());
	strcpy(req.UserID, m_Account.c_str());

	int iResult = m_api->ctp->ReqUserLogout(&req, m_nRequestId++);
	if (iResult == 0)
	{
		E15_Debug::Printf(0, "%s Logout请求成功\n",m_AccountDisplay.c_str());
		tcb->Log(0, "Logout请求成功\n");
	}
	else
	{
		E15_Debug::Printf(0, "%s Logout请求发送失败\n",m_AccountDisplay.c_str());
		tcb->Log(0, "Logout请求发送失败\n");
	}

}

void CTP_TradeSpi::OnRspUserLogout(CThostFtdcUserLogoutField *pUserLogout, CThostFtdcRspInfoField *pRspInfo, int nRequestID, bool bIsLast)
{
	m_bLogin = false;
	if (!pRspInfo || (pRspInfo && pRspInfo->ErrorID == 0))
	{
		E15_Debug::Printf(0, "%s RspLogout Logout success\n",m_AccountDisplay.c_str());
		tcb->Log(0, "RspLogout Logout success\n");
	}
	else
	{
		E15_Debug::Printf(0, "%s RspLogout Logout Error\n",m_AccountDisplay.c_str());
		tcb->Log(0, "RspLogout Logout Error\n");
	}

	tcb->OnLogout();
}

void CTP_TradeSpi::ReqUserLogin(int force )
{
	if( m_bLogin )
	{
		E15_Debug::PrintfNT(0, "CTP_TradeSpi 账户 %s 登录状态正常\n",m_AccountDisplay.c_str());
		tcb->Log(0, "CTP_TradeSpi 账户 %s 登录状态正常\n",m_AccountDisplay.c_str());

		return ;
	}
	if( m_try_login )
	{
		E15_Debug::PrintfNT(0, "CTP_TradeSpi 账户(%s)登录中，请等待响应 \n",m_AccountDisplay.c_str());
		tcb->Log(0, "CTP_TradeSpi 账户(%s)登录中，请等待响应 \n",m_AccountDisplay.c_str());
		return ;
	}

	unsigned int day = 0;
	unsigned int ms = 0;
	E15_SystemApi::GetDayTime(&day,&ms);

	if( m_invalid_user == day )
	{
		E15_Debug::PrintfNT(0, "CTP_TradeSpi 登录失败，请检查账户(%s)和密码是否正确\n",m_AccountDisplay.c_str());
		tcb->Log(0, "CTP_TradeSpi 登录失败，请检查账户(%s)和密码是否正确\n",m_AccountDisplay.c_str());
		return ; //账户不合法，当日不再进行登录
	}

	if( !m_api )
	{
		do
		{
			if( force )
				break;
			if( api_mgr->IsLoginTime(day,ms) )
				break;
			E15_Debug::Printf(0, "%s CTP_TradeSpi 当前时间柜台不可登录，稍后再试\n",m_AccountDisplay.c_str());
			tcb->Log(0, "CTP_TradeSpi 当前时间柜台不可登录，稍后再试...\n");
			tcb->OnLoginFailed(m_invalid_user);
			return ;

		}while(0);
		Restart();
		return ;
	}

	if( !m_is_connected )
	{
		E15_Debug::PrintfNT(0, "%s CTP_TradeSpi 连接未建立，等待连接中...\n",m_AccountDisplay.c_str());
		tcb->Log(0, "CTP_TradeSpi 连接未建立，等待连接中...\n");

		return ;
	}

	m_try_time = ms;
	m_req_time = ms;

	E15_Debug::PrintfNT(0, "[%u] CTP_TradeSpi 账户(%s)登录中，请等待响应 \n",m_try_time,m_AccountDisplay.c_str());
	tcb->Log(0, "[%u] CTP_TradeSpi 账户(%s)登录中，请等待响应 \n",m_try_time,m_AccountDisplay.c_str());

	m_try_login = true;
	CThostFtdcReqUserLoginField req;
	memset(&req, 0, sizeof(req));

	strcpy(req.BrokerID, m_Broker.c_str());
	strcpy(req.UserID, m_Account.c_str());
	strcpy(req.Password, m_Passwd.c_str());

	strcpy(req.UserProductInfo, user_product_info.c_str());
	E15_SystemApi::gettimeofday(&tv_sec, &tv_usec);
	int iResult = m_api->ctp->ReqUserLogin(&req, m_nRequestId++);
	if (iResult != 0)
	{
		E15_Debug::Printf(0, "%s 交易服务器登录请求发送失败\n",m_AccountDisplay.c_str());
		tcb->Log(0, "交易服务器登录请求发送失败\n");

		m_try_login = false;
		tcb->OnLoginFailed(m_invalid_user);
	}
}

void CTP_TradeSpi::OnRspUserLogin(CThostFtdcRspUserLoginField *pRspUserLogin, CThostFtdcRspInfoField *pRspInfo, int nRequestID, bool bIsLast)
{
//	E15_Debug::Printf(0, "OnRspUserLogin\n");
	m_try_login = false;
	int delay = 0;
	if (!bIsLast || IsErrorRspInfo(pRspInfo))
	{
		m_bLogin = false;
		E15_String utf8;
		utf8.iconv_utf8(pRspInfo->ErrorMsg, strlen(pRspInfo->ErrorMsg));
		E15_Debug::Printf(0, "CTP_TradeSpi::User(%s) Login Failure ErrCode:%d, ErrMsg:%s \n",m_AccountDisplay.c_str(), pRspInfo->ErrorID, utf8.c_str());
		tcb->Log(0, "CTP_TradeSpi::User Login Failure ErrCode:%d, ErrMsg:%s \n", pRspInfo->ErrorID, utf8.c_str());

		switch( pRspInfo->ErrorID )
		{
		case   3: //CTP:不合法的登录
		case   9: //CTP:无此权限
		case  48: //CTP:无效的投资者或者密码
		case  60: //CTP:用户在线会话超出上限
		case  75: //CTP:连续登录失败次数超限，登录被禁止
		case 140: //CTP:首次登录必须修改密码，请修改密码后重新登录
		case 141: //CTP:您当前密码已过期，请修改后登录
		case 63:  //CTP:客户端未认证
		case 64: //CTP:客户端未认证
			E15_SystemApi::GetDayTime(&m_invalid_user,0);//账户密码错误，当日不允许再登,避免账户被锁
			break;
		case 7: //CTP:还没有初始化
		case 8: //CTP:前置不活跃
			//需要延迟登录
			delay = 10000;
			break;
		default:
			break;
		}

		tcb->OnLoginFailed(m_invalid_user);

		if( delay > 0 )
			E15_SystemApi::Sleep( delay );
		return;
	}

	m_bLogin = true;

	E15_Debug::Printf(0, "(%s) Login success,%s [%s][%s][%s][%s][%s][%s]\n",m_AccountDisplay.c_str(), pRspUserLogin->TradingDay,pRspUserLogin->LoginTime, pRspUserLogin->SHFETime, pRspUserLogin->DCETime, pRspUserLogin->CZCETime, pRspUserLogin->FFEXTime, pRspUserLogin->INETime);
	tcb->Log(0, "(%s) Login success %s [%s][%s][%s][%s][%s][%s]\n", m_AccountDisplay.c_str(),pRspUserLogin->TradingDay,pRspUserLogin->LoginTime, pRspUserLogin->SHFETime, pRspUserLogin->DCETime, pRspUserLogin->CZCETime, pRspUserLogin->FFEXTime, pRspUserLogin->INETime);

	E15_SystemApi::gettimeofday(&tv_sec2, &tv_usec2);
	double diff = E15_SystemApi::difftimeval(tv_sec2, tv_usec2, tv_sec, tv_usec) / 1000;

	unsigned int st = convert_server_time(pRspUserLogin->SHFETime);
	unsigned int st2 = convert_server_time(pRspUserLogin->LoginTime);
	if (st2 > st) //哪个大用哪个????
		st = st2;

	if( api_mgr->broker_ctrl->info->api_ver_index >= 1 )
	{
#ifdef GM_SSL	
		const char * ver = "v6.6.2_P11";
#else
		const char * ver = pRspUserLogin->SysVersion;
#endif
		int QryMarginCommissionType = 0;
		api_mgr->broker_ctrl->broker->SetSS("ver",ver);

		do
		{
			const char * pver = ver; //避免影响显示和日志
			if( pver[0] < '0' || pver[0] > '9')
				pver++;
			E15_StringArray arr;
			arr.Split(pver,'.',0);
			if( arr.Size() < 3 )
				break;

			if( arr.At(0)->ToInt() < 6)
				break;
			if( arr.At(1)->ToInt() < 7)
				break;
			if( arr.At(2)->ToInt() < 11)
				break;

			QryMarginCommissionType = 1;
		} while (0);

		api_mgr->broker_ctrl->broker->SetSI("QryMarginCommissionType",QryMarginCommissionType);
		const char * yes_no_str[] = {
			"No  ##",
			"Yes $$"
		};
	
		E15_Debug::Printf(0,"当前柜台版本(%s) 按品种查询保证金率和手续费率 = %s \n",ver,yes_no_str[QryMarginCommissionType]);
		E15_Debug::Log   (0,"当前柜台版本(%s) 按品种查询保证金率和手续费率 = %s \n",ver,yes_no_str[QryMarginCommissionType]);
	}
	else
	{
		E15_Debug::Printf(0,"当前 API 不支持按品种查询保证金率和手续费率\n");
		E15_Debug::Log(0,"当前 API 不支持按品种查询保证金率和手续费率\n");
	}

	E15_Debug::Printf(0, "%s st = %d ,server_time = %d 登录消耗时间 %f ms\n",m_AccountDisplay.c_str(), st, server_time, diff);
	tcb->Log(0, "st = %d ,server_time = %d 登录消耗时间%f ms\n", st, server_time, diff);

	//服务器时间的秒发生了切换，可以认为此时的时间为相对准确的服务器时间
	server_time = st * 1000 + unsigned(m_diff_ms); //服务器时间的毫秒数
	server_date = YYYYMMDD2Int(pRspUserLogin->TradingDay);

	tcb->OnLogin(server_date, server_time);

	E15_Debug::Printf(0, "%s ,登录成功，服务器时间为 %s:%03.0f,误差为 %f毫秒\n",m_AccountDisplay.c_str(), pRspUserLogin->SHFETime, m_diff_ms / 2, m_diff_ms);
	tcb->Log(0, "登录成功，服务器时间为 %s:%03.0f,误差为 %f毫秒\n", pRspUserLogin->SHFETime, m_diff_ms / 2, m_diff_ms);

	m_frontID = pRspUserLogin->FrontID;
	m_sessionID = pRspUserLogin->SessionID;
	m_iNextOrderRef = atoi(pRspUserLogin->MaxOrderRef);
	m_iNextOrderRef++;
	sprintf(m_orderRef, "%u", m_iNextOrderRef);
}

long CTP_TradeSpi::GetDelayBetweenReq(long sec,long usec)
{
	long ms = E15_SystemApi::difftimeval(sec,usec,req_sec,req_usec)/1000;
	if( ms < 1006 )
		return 1006 - ms;

	return 0;//可以立即发起请求
}

long CTP_TradeSpi::GetDelayBetweenReq()
{
	long sec;
	long usec;
	E15_SystemApi::gettimeofday(&sec,&usec);

	return GetDelayBetweenReq(sec,usec);
}

void CTP_TradeSpi::ReqConfirmSettlement()
{
	if( !m_api )
		return ;
	//结算单确认
	CThostFtdcSettlementInfoConfirmField filed;
	memset(&filed, 0, sizeof(CThostFtdcSettlementInfoConfirmField));
	strcpy(filed.BrokerID, m_Broker.c_str());
	strcpy(filed.InvestorID, m_Account.c_str());

	Delay1SBetweenReq();

	m_api->ctp->ReqSettlementInfoConfirm(&filed, m_nRequestId++);
}


void CTP_TradeSpi::OnRspSettlementInfoConfirm(CThostFtdcSettlementInfoConfirmField *pSettlementInfoConfirm, CThostFtdcRspInfoField *pRspInfo, int nRequestID, bool bIsLast)
{
	tcb->RtnSettlementConfirm();
}

void CTP_TradeSpi::OnRtnInstrumentStatus(CThostFtdcInstrumentStatusField *pInstrumentStatus)
{
	tcb->Log(0, "%s %s [%s:%s] Status=%c SN=%d Reason=%x\n", pInstrumentStatus->EnterTime,pInstrumentStatus->ExchangeID,
				pInstrumentStatus->InstrumentID,pInstrumentStatus->ExchangeInstID,
				pInstrumentStatus->InstrumentStatus,pInstrumentStatus->TradingSegmentSN,pInstrumentStatus->EnterReason);

	if( !icb )
		return ;
	unsigned int ti = HHMISS2time(pInstrumentStatus->EnterTime);

/*
	int status = 0;
	if( THOST_FTDC_IS_Continous == pInstrumentStatus->InstrumentStatus )
		status = pInstrumentStatus->InstrumentStatus;
*/

	if( strlen(pInstrumentStatus->InstrumentID) < 5 )
		icb->OnProductStatus(server_date,ti,pInstrumentStatus->InstrumentID, pInstrumentStatus->InstrumentStatus );
	else
		icb->OnInstrumentStatus(server_date,ti,pInstrumentStatus->InstrumentID, pInstrumentStatus->InstrumentStatus );
}


void CTP_TradeSpi::QueryTradingAccount()
{
	if( !m_bLogin )
		return ;
	CThostFtdcQryTradingAccountField filed ;

	memset(&filed, 0, sizeof(CThostFtdcQryTradingAccountField));
	strcpy(filed.BrokerID, m_Broker.c_str());
	strcpy(filed.InvestorID, m_Account.c_str());

	Delay1SBetweenReq();
	m_api->ctp->ReqQryTradingAccount(&filed,m_nRequestId++);
}

void CTP_TradeSpi::OnRspQryTradingAccount(
		CThostFtdcTradingAccountField *pTradingAccount,
		CThostFtdcRspInfoField *pRspInfo,
		int nRequestID,
		bool bIsLast)
{
	long money = 0;
	double m1 = 0;//静态权益
	double m2 = 0;//动态权益

	double Available = 0;
	double PositionProfit =0 ;
	double CloseProfit = 0;
	double charge = 0;
	int mag = 100;

	do
	{
		if( !pTradingAccount)
		{
			if( !pRspInfo )
				break ;

			E15_String utf8;
			utf8.iconv_utf8(pRspInfo->ErrorMsg, strlen(pRspInfo->ErrorMsg));
			E15_Debug::Printf(0, "%s OnRspQryTradingAccount  Error response errCode:%d, errMsg:%s \n",m_AccountDisplay.c_str(), pRspInfo->ErrorID, utf8.c_str());
			tcb->Log(0, "OnRspQryTradingAccount  Error response errCode:%d, errMsg:%s \n", pRspInfo->ErrorID, utf8.c_str());
			break;
		}

		Available = pTradingAccount->Available;
		PositionProfit = pTradingAccount->PositionProfit ;
		CloseProfit = pTradingAccount->CloseProfit;
		charge = pTradingAccount->Commission;
		//静态权益
		m1 += pTradingAccount->PreBalance; //结算准备金
		m1 -= pTradingAccount->PreCredit;  //上次信用额度
		m1 -= pTradingAccount->PreMortgage; //上次质押金额
		m1 += pTradingAccount->Mortgage;    //质押金额
		m1 -= pTradingAccount->Withdraw;	//今日出金
		m1 += pTradingAccount->Deposit;		//今日入金

		m2 = m1;  //动态权益
		m2 += pTradingAccount->CloseProfit;	//平仓盈亏
		m2 += pTradingAccount->CashIn;		//权利金
		m2 -= pTradingAccount->Commission;		//手续费

		m_money = m2;

		money = m2 * mag;
		m2 += pTradingAccount->PositionProfit;	//持仓盈亏

		FrozenMoney = pTradingAccount->FrozenMargin;
		FrozenMoney += pTradingAccount->FrozenCash;
		FrozenMoney += pTradingAccount->FrozenCommission;
		FrozenMoney += pTradingAccount->DeliveryMargin;
		FrozenMoney += pTradingAccount->ExchangeDeliveryMargin;

	}while(0);

	tcb->RtnTradingAccount(money,FrozenMoney*mag,CloseProfit*mag,charge*mag,mag);

	E15_SystemApi::gettimeofday(&req_sec,&req_usec);

	E15_Debug::PrintfNT(0, "%s 权益=%.2f/%.2f,可用资金 %.2f,浮盈=%.2f ,平盈=%.2f \n",m_AccountDisplay.c_str(),m2,m1,Available,PositionProfit ,CloseProfit );
	tcb->Log(0, "权益=%.2f/%.2f,可用资金 %.2f,浮盈=%.2f ,平盈=%.2f \n",m2,m1,Available,PositionProfit ,CloseProfit );
}

// virtual int ReqQryClassifiedInstrument(CThostFtdcQryClassifiedInstrumentField *pQryClassifiedInstrument, int nRequestID) = 0; 
/*
struct CThostFtdcQryClassifiedInstrumentField                                                                                                                                                                                           
{       
    ///合约代码
    TThostFtdcInstrumentIDType  InstrumentID;
    ///交易所代码
    TThostFtdcExchangeIDType    ExchangeID;
    ///合约在交易所的代码
    TThostFtdcExchangeInstIDType    ExchangeInstID;
    ///产品代码
    TThostFtdcInstrumentIDType  ProductID;
    ///合约交易状态
    TThostFtdcTradingTypeType   TradingType;
    ///合约分类类型
    TThostFtdcClassTypeType ClassType;
}; 
*/

int CTP_TradeSpi::ReqQryInstrument(E15_InstrumentCallback * _icb)
{
	icb = _icb;
	if( !icb )
		return 0;
	if( !m_bLogin )
	{
		icb->OnInstrumentFinish(server_date);
		return 0;
	}

	Delay1SBetweenReq();
	int nRet = 0;
	int type_cnt = 0;
	TThostFtdcClassTypeType ClassType = 0;
	if( api_mgr->broker_ctrl->info->QryClassifiedInstrument ) //CTP暂时不支持 ReqQryClassifiedInstrument,该值为0，后续支持了可以通过配置文件打开
	{
		int type_cnt_max = 0;
		const char * type_limit = api_mgr->broker_ctrl->class_type_limit_info(&type_cnt_max);
		for(int i = 0;i < type_cnt_max; i++ )
		{
			int class_type = type_limit[i];
			if( !class_type )
				continue;
			ClassType = class_type + '0';
			type_cnt ++;
		}
	}

	if( type_cnt == 1 )
	{
		//仅仅一个类型时，使用分类查询提高效率
		CThostFtdcQryClassifiedInstrumentField field;
		memset(&field, 0, sizeof(CThostFtdcQryClassifiedInstrumentField));
		field.ClassType = ClassType;
		nRet = m_api->ctp->ReqQryClassifiedInstrument(&field, m_nRequestId++); 
	}
	else
	{
		CThostFtdcQryInstrumentField filed;
		memset(&filed, 0, sizeof(CThostFtdcQryInstrumentField));
		nRet = m_api->ctp->ReqQryInstrument(&filed, m_nRequestId++);
	}

	return (nRet == 0) ;
}

void CTP_TradeSpi::CheckInstrument(CThostFtdcInstrumentField *pInstrument, CThostFtdcRspInfoField *pRspInfo, int nRequestID, bool finish)
{
	if (IsErrorRspInfo(pRspInfo))
	{
		E15_String utf8;
		utf8.iconv_utf8(pRspInfo->ErrorMsg, strlen(pRspInfo->ErrorMsg));
		E15_Debug::Printf(0, "%s OnRspQryInstrument  Error response errCode:%d, errMsg:%s \n",m_AccountDisplay.c_str(), pRspInfo->ErrorID, utf8.c_str());
		tcb->Log(0, "OnRspQryInstrument  Error response errCode:%d, errMsg:%s \n", pRspInfo->ErrorID, utf8.c_str());
		return;
	}
	if (!pInstrument)
		return;

	// if( pInstrument->MinLimitOrderVolume > 1 )
	// {
	// 	E15_Debug::Printf(0, "%s MinLimitOrderVolume = %d, VolumeMultiple=%d\n",pInstrument->InstrumentID,pInstrument->MinLimitOrderVolume , pInstrument->VolumeMultiple);
	// }

	unsigned int ExpireDate = YYYYMMDD2Int(pInstrument->ExpireDate);

	if( ExpireDate < server_date )
		return ;

	if( pInstrument->ProductClass > '9' )
		return ;
	if( pInstrument->ProductClass < '0' )
		return ;

	if( (pInstrument->ProductClass - '0' ) >= E15_InstrumentType_Max )
		return ;

	if( !api_mgr->broker_ctrl->is_class_type_enable(pInstrument->ProductClass - '0') )
		return ; //过滤掉不需要的品种

#ifdef Future_NoneCN
	int id_len = strlen(pInstrument->InstrumentID);
	if(pInstrument->InstrumentID[id_len-1] > '9' )
	{
		//最后字符为非数字
		//为期权
		pInstrument->ProductClass = '0' + E15_InstrumentType_Options;
	}
#endif

	if( !icb )
		return ;

	E15_String name;
	name.iconv_utf8(pInstrument->InstrumentName, strlen(pInstrument->InstrumentName));
#ifndef Future_NoneCN
	name.truncate_tail(3);
	if( name.tail(1)[0] >= '0' && name.tail(1)[0] <= '9' )
		name.truncate_tail(1);
#endif

	const char * product_name = api_mgr->broker_ctrl->GetName(pInstrument->ProductClass - '0' ,pInstrument->ExchangeID, pInstrument->ProductID,name.c_str(),pInstrument->InstrumentID);

	if( !product_name )
		return ;

	E15_QIF_InstrumentInfo * ins = icb->CreateInfo();
	if( !ins )
		return ;

	ins->Init(pInstrument->ExchangeID, pInstrument->ProductID, pInstrument->InstrumentID, product_name,pInstrument->UnderlyingInstrID);

	InstrumentBaseInfo * base = ins->InstrumentInfo();
	ProductBaseInfo * pro = ins->ProductInfo();

	pro->type = pInstrument->ProductClass - '0';
	pro->price_tick =  (pInstrument->PriceTick +0.00000000001) *api_mgr->broker_ctrl->info->amplification;
			//g_price_amplification;
	pro->Multiple = pInstrument->VolumeMultiple;
	pro->magnification = api_mgr->broker_ctrl->info->amplification;//g_price_amplification;
	pro->trade_time.open_time = api_mgr->broker_ctrl->get_open_time(pInstrument->ExchangeID, pInstrument->ProductID);
	pro->trade_time.close_time = api_mgr->broker_ctrl->get_close_time(pInstrument->ExchangeID, pInstrument->ProductID);
	pro->trade_time.night_close = api_mgr->broker_ctrl->get_night_time(pInstrument->ExchangeID, pInstrument->ProductID);
	pro->trade_time.moning_open = api_mgr->broker_ctrl->get_moning_time(pInstrument->ExchangeID, pInstrument->ProductID);
	pro->minutes_map = api_mgr->broker_ctrl->GetMinuteMap(pInstrument->ExchangeID, pInstrument->ProductID)->MapData();
	if( pInstrument->ProductClass == '2' )
	{
		base->rate->margin->LongMarginRatio =  0;
		base->rate->margin->ShortMarginRatio = 0;
	}
	else
	{
		base->rate->margin->LongMarginRatio =  (pInstrument->LongMarginRatio + 0.000000000001 )*1000000;
		base->rate->margin->ShortMarginRatio = (pInstrument->ShortMarginRatio + 0.000000000001 )*1000000;
	}
	base->OpenDate = YYYYMMDD2Int(pInstrument->OpenDate);
	base->ExpireDate = YYYYMMDD2Int(pInstrument->ExpireDate);
	base->StartDelivDate = YYYYMMDD2Int(pInstrument->StartDelivDate);

	base->order_limit = pInstrument->MaxLimitOrderVolume;

	tcb->Log(0, "%s %s(%s), PriceTick=%lu, 乘数=%ld ,MaxLimitOrderVolume=%u,多头保证金率=%ld,空头保证金率=%ld,到期日=%u,交割日=%u,type=%d\n",
			pInstrument->ProductID, pInstrument->InstrumentID,base->name,
			pro->price_tick, pro->Multiple,base->order_limit,
			base->rate->margin->LongMarginRatio,base->rate->margin->ShortMarginRatio,base->ExpireDate,base->StartDelivDate,pro->type);

	icb->OnInstrument(ins);
}

void CTP_TradeSpi::OnRspQryInstrument(CThostFtdcInstrumentField *pInstrument, CThostFtdcRspInfoField *pRspInfo, int nRequestID, bool bIsLast)
{
	CheckInstrument(pInstrument, pRspInfo, nRequestID, bIsLast);
	if ( !bIsLast)
		return;
	if( icb )
		icb->OnInstrumentFinish(server_date);
	E15_SystemApi::gettimeofday(&req_sec,&req_usec);

	E15_Debug::Printf(0, "%s OnRspQryInstrument  complete  \n",m_AccountDisplay.c_str());
	tcb->Log(0, "OnRspQryInstrument  complete  \n");
}

void CTP_TradeSpi::OnRspQryClassifiedInstrument(CThostFtdcInstrumentField *pInstrument, CThostFtdcRspInfoField *pRspInfo, int nRequestID, bool bIsLast)
{
	OnRspQryInstrument(pInstrument, pRspInfo, nRequestID, bIsLast);
}

bool CTP_TradeSpi::IsErrorRspInfo(CThostFtdcRspInfoField *pRspInfo)
{
	return ((pRspInfo) && (pRspInfo->ErrorID != 0));
}

void CTP_TradeSpi::Delay1SBetweenReq()
{
	long sec;
	long usec;
	E15_SystemApi::gettimeofday(&sec,&usec);

	long ms = GetDelayBetweenReq(sec,usec);
	if( ms >0 )
	{
//		E15_Debug::Printf(0,"Delay1SBetweenReq ms=%d\n", ms );
		E15_SystemApi::Sleep( ms );
		E15_SystemApi::gettimeofday(&req_sec,&req_usec);
	}
	else
	{
		req_sec = sec;
		req_usec = usec;
	}
}

int CTP_TradeSpi::ReqQryInvestorPositionDetail()
{
	if( !m_bLogin )
		return 0;

	CThostFtdcQryInvestorPositionDetailField filed;
	memset(&filed, 0, sizeof(CThostFtdcQryInvestorPositionDetailField));
	strcpy(filed.BrokerID, m_Broker.c_str());
	strcpy(filed.InvestorID, m_Account.c_str());

	Delay1SBetweenReq();

	int iResult = m_api->ctp->ReqQryInvestorPositionDetail(&filed, m_nRequestId++);

	if (iResult != 0)
	{
		E15_Debug::Printf(0, "%s ReqQryInvestorPositionDetail 请求查询持仓明细失败!  ret=%d\n",m_AccountDisplay.c_str(),iResult);
		tcb->Log(0, "ReqQryInvestorPositionDetail 请求查询持仓明细失败!,ret=%d\n",iResult);
		return 0;
	}

	return 1;

}

void CTP_TradeSpi::OnRspQryInvestorPositionDetail(CThostFtdcInvestorPositionDetailField *pPositionDetail, CThostFtdcRspInfoField *pRspInfo, int nRequestID, bool bIsLast)
{
	E15_SystemApi::gettimeofday(&req_sec,&req_usec);
	if (IsErrorRspInfo(pRspInfo))
	{
		E15_String utf8;
		utf8.iconv_utf8(pRspInfo->ErrorMsg, strlen(pRspInfo->ErrorMsg));

		tcb->RtnHistoryPositionFinish();

		E15_Debug::Printf(0, "%s OnRspQryInvestorPositionDetail  Error response errCode:%d, errMsg:%s \n",m_AccountDisplay.c_str(), pRspInfo->ErrorID, utf8.c_str());
		tcb->Log(0, "OnRspQryInvestorPositionDetail  Error response errCode:%d, errMsg:%s \n", pRspInfo->ErrorID, utf8.c_str());

		return;
	}

	do
	{
		if( !pPositionDetail )
			break;
		if( pPositionDetail->Volume <= 0 )
			break ;

		long long open_price = (pPositionDetail->OpenPrice + 0.00000000001) * api_mgr->broker_ctrl->info->amplification;//g_price_amplification;

		int dir = 1; //THOST_FTDC_D_Buy
		if( pPositionDetail->Direction == THOST_FTDC_D_Sell )
			dir = -1;
		unsigned int day = YYYYMMDD2Int(pPositionDetail->OpenDate);

		tcb->RtnHistoryPosition(pPositionDetail->InstrumentID, open_price, pPositionDetail->Volume,pPositionDetail->CloseVolume, dir, day, pPositionDetail->TradeID,bIsLast);
	}while(0);

	if( !bIsLast )
		return;
	tcb->RtnHistoryPositionFinish();
}


int CTP_TradeSpi::ReqQryInstrumentCommissionRate(const char * id,const E15_Id * qry_id)
{
	if( !m_api )
		return 0;
	if( !m_bLogin )
		return 0;

	Delay1SBetweenReq();
	CThostFtdcQryInstrumentCommissionRateField field = {0};
	strcpy(field.BrokerID, m_Broker.c_str());
	strcpy(field.InvestorID, m_Account.c_str());
	strcpy(field.InstrumentID, id);

	if( qry_id )
		m_last_query_id.id = qry_id->id;
	else
		m_last_query_id.id = 0;

	int iResult = m_api->ctp->ReqQryInstrumentCommissionRate(&field, m_nRequestId++);

	if (iResult != 0)
	{
		E15_Debug::Printf(0, "%s ReqQryComm 请求查询合约手续费率失败! iResult=%d\n",m_AccountDisplay.c_str(),iResult);
		tcb->Log(0, "ReqQryComm 请求查询合约手续费率失败!\n");
		m_last_query_id.id = 0;
		return 0;
	}

	return 1;
}

void CTP_TradeSpi::CheckCommissionRate(CThostFtdcInstrumentCommissionRateField *pInstrumentCommissionRate, CThostFtdcRspInfoField *pRspInfo, int nRequestID)
{
	memset(&charge,0,sizeof(charge));
	if (IsErrorRspInfo(pRspInfo))
	{
		E15_String utf8;
		utf8.iconv_utf8(pRspInfo->ErrorMsg, strlen(pRspInfo->ErrorMsg));

		E15_Debug::Printf(0, "%s OnRspQryInstrumentCommissionRate  Error response errCode:%d, errMsg:%s \n",m_AccountDisplay.c_str(), pRspInfo->ErrorID, utf8.c_str());
		tcb->Log(0, "OnRspQryInstrumentCommissionRate  Error response errCode:%d, errMsg:%s \n", pRspInfo->ErrorID, utf8.c_str());
		return;
	}

	if (!pInstrumentCommissionRate)
		return;

	charge.day = server_date;
	charge.fix = (pInstrumentCommissionRate->CloseRatioByVolume + pInstrumentCommissionRate->OpenRatioByVolume) * api_mgr->broker_ctrl->info->amplification;//g_price_amplification;
	charge.dyn = (pInstrumentCommissionRate->CloseRatioByMoney + pInstrumentCommissionRate->OpenRatioByMoney) * 100000000 ;

	charge.open_dyn = pInstrumentCommissionRate->OpenRatioByMoney * 100000000;
	charge.open_fix = pInstrumentCommissionRate->OpenRatioByVolume * api_mgr->broker_ctrl->info->amplification;// g_price_amplification;

	charge.close_dyn = pInstrumentCommissionRate->CloseRatioByMoney * 100000000;
	charge.close_fix = pInstrumentCommissionRate->CloseRatioByVolume * api_mgr->broker_ctrl->info->amplification ; //g_price_amplification;

	charge.close_today_dyn = pInstrumentCommissionRate->CloseTodayRatioByMoney * 100000000;
	charge.close_today_fix = pInstrumentCommissionRate->CloseTodayRatioByVolume * api_mgr->broker_ctrl->info->amplification;//g_price_amplification;
}

void CTP_TradeSpi::OnRspQryInstrumentCommissionRate(CThostFtdcInstrumentCommissionRateField *pInstrumentCommissionRate, CThostFtdcRspInfoField *pRspInfo, int nRequestID, bool bIsLast)
{
	CheckCommissionRate(pInstrumentCommissionRate, pRspInfo, nRequestID);
	E15_SystemApi::gettimeofday(&req_sec,&req_usec);
	if( !pInstrumentCommissionRate )
	{
		tcb->RtnCommissionRate(NULL, &charge,bIsLast,&m_last_query_id);
		if( bIsLast )
			m_last_query_id.id = 0;
		return;
	}
	tcb->RtnCommissionRate(pInstrumentCommissionRate->InstrumentID, &charge,bIsLast,&m_last_query_id);
	if( bIsLast )
		m_last_query_id.id = 0;
	//发送查询结果通知
}


int CTP_TradeSpi::ReqQryInstrumentMarginRate(const char * id,const E15_Id * qry_id)
{
	if( !m_bLogin )
		return 0;

	if( !m_api )
		return 0;
	Delay1SBetweenReq();

	CThostFtdcQryInstrumentMarginRateField field = {0};

	strcpy(field.BrokerID, m_Broker.c_str());
	strcpy(field.InvestorID, m_Account.c_str());
	strcpy(field.InstrumentID, id);

	field.HedgeFlag = THOST_FTDC_HF_Speculation;

	if( qry_id )
		m_last_query_id.id = qry_id->id;
	else
		m_last_query_id.id = 0;
	int iResult = m_api->ctp->ReqQryInstrumentMarginRate(&field, m_nRequestId++);

	if (iResult != 0)
	{
		E15_Debug::Printf(0, "%s ReqQryComm 请求查询合约 %s保证金率失败!iResult=%d\n",m_AccountDisplay.c_str(),id,iResult);
		tcb->Log(0, "ReqQryComm 请求查询合约 %s 保证金率失败!\n",id );
		m_last_query_id.id = 0;
		return 0;
	}

	return 1;
}


void CTP_TradeSpi::OnRspQryInstrumentMarginRate(CThostFtdcInstrumentMarginRateField *pInstrumentMarginRate, CThostFtdcRspInfoField *pRspInfo, int nRequestID, bool bIsLast)
{
	E15_SystemApi::gettimeofday(&req_sec,&req_usec);
	if (IsErrorRspInfo(pRspInfo))
	{
		E15_String utf8;
		utf8.iconv_utf8(pRspInfo->ErrorMsg, strlen(pRspInfo->ErrorMsg));

		E15_Debug::Printf(0, "%s OnRspQryInstrumentMarginRate  Error response errCode:%d, errMsg:%s \n",m_AccountDisplay.c_str(), pRspInfo->ErrorID, utf8.c_str());
		tcb->Log(0, "OnRspQryInstrumentMarginRate  Error response errCode:%d, errMsg:%s \n", pRspInfo->ErrorID, utf8.c_str());

		tcb->RtnMarginRate(NULL,0,0,0,bIsLast,&m_last_query_id);
		if( bIsLast )
			m_last_query_id.id = 0;
		return;
	}

	if (!pInstrumentMarginRate)
	{
		tcb->RtnMarginRate(NULL,0,0,0,bIsLast,&m_last_query_id);
		if( bIsLast )
			m_last_query_id.id = 0;
		return;
	}
	long long LongMargin =  (pInstrumentMarginRate->LongMarginRatioByMoney + 0.000000000001 )*1000000;
	long long ShortMargin = (pInstrumentMarginRate->ShortMarginRatioByMoney + 0.000000000001 )*1000000;

	tcb->RtnMarginRate(pInstrumentMarginRate->InstrumentID,LongMargin,ShortMargin,1,bIsLast,&m_last_query_id);
	if( !bIsLast )
		return;
	m_last_query_id.id = 0;
}


//撤单操作
int CTP_TradeSpi::ReqOrderAction(const char * exchange_id,const char* chInstrment,long 	order_id[3])
{
	if( !m_api )
		return 0;
	CThostFtdcInputOrderActionField req;
	memset(&req, 0, sizeof(req));

	req.ActionFlag = THOST_FTDC_AF_Delete;

	//经纪公司代码
	strcpy(req.BrokerID, m_Broker.c_str());
	//投资者代码
	strcpy(req.InvestorID, m_Account.c_str());

	strncpy( req.ExchangeID,exchange_id,8);

	req.FrontID = order_id[0];
	req.SessionID = order_id[1];

	snprintf(req.OrderRef, 12, "%u", (int) order_id[2]);

	tcb->Log(0, "发送撤单 %s %u:%u:%u 指令\n",chInstrment , order_id[0],order_id[1],order_id[2]);

	strcpy(req.InstrumentID, chInstrment);

	req.RequestID = m_nRequestId;

	int ret = m_api->ctp->ReqOrderAction(&req, m_nRequestId++);
	if( ret != 0 )
	{
		E15_TIF_OrderData * pOrder = tcb->CreateOrderInfo();
		if( !pOrder )
			return 0;

		pOrder->SetInstrument(chInstrment);
		pOrder->order_id[0] = order_id[0];
		pOrder->order_id[1] = order_id[1];
		pOrder->order_id[2] = order_id[2];

		pOrder->OrderRefS()->Sprintf("%ld", order_id[2] );

		pOrder->status = ret;
		pOrder->VolumeTraded = 0;
		pOrder->order_day = server_date;
		pOrder->is_cancel = 1;

		tcb->OnCancelOrderResp(pOrder,0);
		return 0;
	}
	return 1;
}


void CTP_TradeSpi::OnRspOrderAction(CThostFtdcInputOrderActionField *pInputOrderAction, CThostFtdcRspInfoField *pRspInfo, int nRequestID, bool bIsLast)
{
	int error = 0;
	if (IsErrorRspInfo(pRspInfo))
	{
		error = pRspInfo->ErrorID;
		E15_String utf8;
		utf8.iconv_utf8(pRspInfo->ErrorMsg, strlen(pRspInfo->ErrorMsg));

		E15_Debug::Printf(0, "%s OnRspOrderInsert::Error response errCode:%d, errMsg:%s, InputRequestID:%d, RequestID:%d\n",m_AccountDisplay.c_str(), pRspInfo->ErrorID, utf8.c_str(), pInputOrderAction->RequestID, nRequestID);
		tcb->Log(0, "%s OnRspOrderInsert::Error response errCode:%d, errMsg:%s, InputRequestID:%d, RequestID:%d\n",m_AccountDisplay.c_str(), pRspInfo->ErrorID, utf8.c_str(), pInputOrderAction->RequestID, nRequestID);
	}

	if (!pInputOrderAction)
		return; //没有值时无法提供有效信息

	E15_TIF_OrderData * pOrder = tcb->CreateOrderInfo();
	if( !pOrder )
		return ;

	pOrder->SetInstrument(pInputOrderAction->InstrumentID);
	pOrder->order_id[0] = pInputOrderAction->FrontID;
	pOrder->order_id[1] = pInputOrderAction->SessionID;
	pOrder->order_id[2] = atoi(pInputOrderAction->OrderRef);

	pOrder->OrderRefS()->Memcpy(pInputOrderAction->OrderRef, 13);
	pOrder->ExchangeID()->Memcpy(pInputOrderAction->ExchangeID, 9);
	pOrder->OrderSysID()->Strcpy(pInputOrderAction->OrderSysID, 21);
	pOrder->status = error;
	pOrder->VolumeTraded = pInputOrderAction->VolumeChange;
	pOrder->is_cancel = 1;
	pOrder->order_day = server_date;
	switch( error )
	{
	case 25:
	case 26:
		pOrder->is_finish = 1;
		break;
	default:
		break;
	}
	tcb->OnCancelOrderResp(pOrder,THOST_FTDC_AF_Delete == pInputOrderAction->ActionFlag);
}

int l_TimeCondition[] =
{
	THOST_FTDC_TC_IOC,
	THOST_FTDC_TC_GFD,
	THOST_FTDC_TC_GTC

};
//下单
int CTP_TradeSpi::ReqOrder(const char * exchange_id,const char* chInstrment, E15_TIF_OrderData * order)
{
	if( !m_api )
		return 0;
	if( order->amplification == 0 )
		return 0;

	order->order_id[0] = m_frontID;
	order->order_id[1] = m_sessionID;
	order->order_id[2] = m_iNextOrderRef++;

	order->order_day = server_date;

	CThostFtdcInputOrderField req;
	memset(&req, 0, sizeof(req));


	E15_String * user_id = order->UserData();
	if( user_id )
	{
		int len = sizeof(req.UserID);
		if( user_id->Length() < len )
			len = user_id->Length();
		memcpy(req.UserID,order->UserData()->c_str(), len );
	}

	//经纪公司代码
	strcpy(req.BrokerID, m_Broker.c_str());
	//投资者代码
	strcpy(req.InvestorID, m_Account.c_str());
	//合约代码
	strcpy(req.InstrumentID, chInstrment);
	strncpy(req.ExchangeID,exchange_id,8);
	snprintf(req.OrderRef, 12, "%u", (int) order->order_id[2]);
	//用户代码
	//报单价格条件: 限价
	req.OrderPriceType = THOST_FTDC_OPT_LimitPrice;
	//req.OrderPriceType = THOST_FTDC_OPT_AnyPrice;
	//买卖方向:
	if( order->Direction > 0 )
	{
		req.Direction = THOST_FTDC_D_Buy;
	}
	else
	{
		req.Direction = THOST_FTDC_D_Sell;
	}

	//组合开平标志: 开仓 or 平仓
	if( order->open_close == 1 ) //开仓
		req.CombOffsetFlag[0] = THOST_FTDC_OF_Open;
	else
	{
		if( order->close_today )
			req.CombOffsetFlag[0] = THOST_FTDC_OF_CloseToday;
		else
			req.CombOffsetFlag[0] = THOST_FTDC_OF_Close;
	}

	//组合投机套保标志
	req.CombHedgeFlag[0] = THOST_FTDC_HF_Speculation;
	//价格
	double price = order->price ;
	price /= order->amplification;
	req.LimitPrice = price;
	//数量: 1
	req.VolumeTotalOriginal = order->VolumeTotalOriginal;
	//有效期类型: 当日有效

	req.TimeCondition = l_TimeCondition[order->OrderMode & 0x3 ] ;	//THOST_FTDC_TC_GFD;
	req.VolumeCondition = THOST_FTDC_VC_AV;
	//最小成交量: 1
	req.MinVolume = 1;
	//触发条件: 立即
	req.ContingentCondition = THOST_FTDC_CC_Immediately;
	//止损价
	//	TThostFtdcPriceType	StopPrice;
	//强平原因: 非强平
	req.ForceCloseReason = THOST_FTDC_FCC_NotForceClose;
	//自动挂起标志: 否
	req.IsAutoSuspend = 0;
	//业务单元
	//	TThostFtdcBusinessUnitType	BusinessUnit;
	//请求编号
	//	TThostFtdcRequestIDType	RequestID;
	//用户强评标志: 否
	req.UserForceClose = 0;

	req.RequestID = m_nRequestId;
	int nRet = m_api->ctp->ReqOrderInsert(&req, m_nRequestId++);
	tcb->Log(0, "%s CTP_TradeSpi::ReqOrder(%s) ret=%d\n" ,m_AccountDisplay.c_str(), chInstrment,nRet );
	if( 0 != nRet )
	{
		E15_Debug::Printf(0, "%s CTP_TradeSpi::ReqOrder(%s) ret=%d\n" ,m_AccountDisplay.c_str(), chInstrment,nRet );
		tcb->OnReqOrderFailed(order);
	}
	return nRet;
}


void CTP_TradeSpi::OnRspOrderInsert(CThostFtdcInputOrderField *pInputOrder, CThostFtdcRspInfoField *pRspInfo, int nRequestID, bool bIsLast)
{
	if (!pInputOrder)
		return;

	E15_TIF_OrderData * pOrder = tcb->CreateOrderInfo();
	if( !pOrder )
		return ;

	pOrder->SetInstrument(pInputOrder->InstrumentID);

	if ( IsErrorRspInfo(pRspInfo) )
	{
		pOrder->status = pRspInfo->ErrorID;
		if( pRspInfo->ErrorID == 50 )
			pOrder->is_pos_over = 1;
	}

	pOrder->order_id[0] = m_frontID;
	pOrder->order_id[1] = m_sessionID;
	pOrder->order_id[2] = atoi(pInputOrder->OrderRef);

	pOrder->open_close = (pInputOrder->CombOffsetFlag[0] == THOST_FTDC_OF_Open );

	pOrder->Msg()->iconv_utf8(pRspInfo->ErrorMsg, strlen(pRspInfo->ErrorMsg));
	pOrder->UserData()->Memcpy(pInputOrder->UserID,sizeof(pInputOrder->UserID));
	pOrder->OrderRefS()->Memcpy(pInputOrder->OrderRef, 13);
//	pOrder->ExchangeID()->Memcpy(pInputOrder->ExchangeID, 9);
//	pOrder->OrderSysID()->Memcpy( pInputOrder->OrderSysID, 21);

	E15_SystemApi::GetDayTime(&pOrder->order_day, &pOrder->order_time);
	pOrder->order_day = server_date;
	tcb->OnReqOrderFailed(pOrder);

}

void order_ctp2e15(CThostFtdcOrderField *ctp,E15_TIF_OrderData * pOrder,unsigned long am)
{
	int is_cancel = 0;
	do
	{
		if( ctp->OrderStatus != THOST_FTDC_OST_Canceled )
			break;
		if( ctp->TimeCondition == THOST_FTDC_TC_IOC )
			break;

		//当前为撤单
		is_cancel = 1;
		//当前操作为撤单，统计撤单次数，避免撤单次数超过交易所限制
	}while(0);

	switch(ctp->OrderStatus) //交易已经完结
	{//如果是
	case THOST_FTDC_OST_PartTradedNotQueueing:
	case THOST_FTDC_OST_Canceled:
	case THOST_FTDC_OST_NoTradeNotQueueing:
	case THOST_FTDC_OST_AllTraded:
		pOrder->is_finish = 1;
	default:
		break;
	}

	if( THOST_FTDC_OSS_InsertRejected == ctp->OrderSubmitStatus )
		pOrder->is_reject = 1;


	pOrder->is_cancel = is_cancel;
	pOrder->SetInstrument(ctp->InstrumentID);
	pOrder->order_id[0] = ctp->FrontID;
	pOrder->order_id[1] = ctp->SessionID;
	pOrder->order_id[2] = atoi(ctp->OrderRef);

	pOrder->OrderSysID()->Strcpy(ctp->OrderSysID, 21);
	pOrder->VolumeTraded = ctp->VolumeTraded;

	if( THOST_FTDC_TC_IOC == ctp->TimeCondition )
		pOrder->OrderMode = 0;//不成即撤
	else
		pOrder->OrderMode = 1;

	pOrder->status = ctp->OrderStatus;
	pOrder->VolumeTotalOriginal = ctp->VolumeTotalOriginal;
	pOrder->VolumeTraded = ctp->VolumeTraded;

	pOrder->price = (ctp->LimitPrice + 0.00000000001) *am;//g_price_amplification;
	pOrder->amplification = am;

	pOrder->open_close = (ctp->CombOffsetFlag[0] == THOST_FTDC_OF_Open );

	if( ctp->Direction == THOST_FTDC_D_Buy )
		pOrder->Direction = 1;
	else
		pOrder->Direction = -1;

	pOrder->OrderSysID()->Strcpy(ctp->OrderSysID, 21);
	pOrder->UserData()->Memcpy(ctp->UserID,sizeof(ctp->UserID));
	pOrder->Msg()->iconv_utf8(ctp->StatusMsg, strlen(ctp->StatusMsg));
	pOrder->OrderRefS()->Memcpy(ctp->OrderRef, 13);
	pOrder->ExchangeID()->Memcpy(ctp->ExchangeID, 9);
	if( !pOrder->is_reject )
	{
		unsigned long offset = 0;
		if( pOrder->Msg()->Find(&offset,"被拒绝",0) )
			pOrder->is_reject = 1;
	}
	pOrder->submit_status = ctp->OrderSubmitStatus;

	//E15_SystemApi::GetDayTime(&pOrder->order_day, &pOrder->order_time);
	pOrder->order_day = YYYYMMDD2Int(ctp->InsertDate);
	pOrder->order_time = HHMISS2time(ctp->InsertTime);


}

void CTP_TradeSpi::ReqQryOrder()
{
	if( !m_api )
		return ;
    CThostFtdcQryOrderField filed;
    memset(&filed,0,sizeof( filed));
    strcpy(filed.BrokerID, m_Broker.c_str());
    strcpy(filed.InvestorID, m_Account.c_str());
    Delay1SBetweenReq();

   m_api->ctp->ReqQryOrder(&filed,m_nRequestId++);

}

void CTP_TradeSpi::OnRspQryOrder(CThostFtdcOrderField *ctp, CThostFtdcRspInfoField *pRspInfo, int nRequestID, bool bIsLast)
{
	if( ctp )
	{
		E15_TIF_OrderData * pOrder = tcb->CreateOrderInfo();
		if( pOrder )
		{
			order_ctp2e15(ctp,pOrder,api_mgr->broker_ctrl->info->amplification);
			pOrder->is_query = 1;	//查询的响应
			tcb->OnRtnOrder(pOrder);
		}
	}

	if( !bIsLast )
		return ;

	tcb->OnOrderQueryFinish();

	E15_SystemApi::gettimeofday(&req_sec,&req_usec);

}

void CTP_TradeSpi::OnRtnOrder(CThostFtdcOrderField *pOrder)
{
	if( !pOrder )
		return ;
	E15_TIF_OrderData * e = tcb->CreateOrderInfo();
	if( !e )
		return ;

	order_ctp2e15(pOrder,e,api_mgr->broker_ctrl->info->amplification);
	tcb->OnRtnOrder(e);

	msg.Reset();
	msg.iconv_utf8(pOrder->StatusMsg, strlen(pOrder->StatusMsg));

	tcb->Log(0, "\nOnRtnOrder:: ['%c'] ['%c'] %s\n"
		"[%s][%s][%s]\n"
		"[%s][%u][%u][%s] - [%s][%s]  [%d][%d]\n"
		"['%c']['%c'][%s][%s][%.8f][%d]\n"
		"['%c'][%s]['%c'][%d]['%c'][%.8f]\n"
		"['%c']['%d'][%s]\n"
		"[%d][%s][%s][%s]\n"
		"[%s][%s][%d][%d]\n"
		"[%s][%d]['%c']['%c']\n"
		"[%s][%s][%s][%s][%s][%s]\n"
		"[%s][%s][%d][%s]\n"
		"[%d][%s][%d][%s]\n",
		pOrder->OrderSubmitStatus, pOrder->OrderStatus, msg.c_str(),
		pOrder->BrokerID, pOrder->InvestorID, pOrder->UserID,
		pOrder->InstrumentID, pOrder->FrontID, pOrder->SessionID, pOrder->OrderRef,
		pOrder->ExchangeID, pOrder->OrderSysID,
		pOrder->VolumeTraded, pOrder->VolumeTotal,
		pOrder->OrderPriceType, pOrder->Direction, pOrder->CombOffsetFlag, pOrder->CombHedgeFlag,
		pOrder->LimitPrice, pOrder->VolumeTotalOriginal, pOrder->TimeCondition,
		pOrder->GTDDate, pOrder->VolumeCondition, pOrder->MinVolume, pOrder->ContingentCondition,
		pOrder->StopPrice, pOrder->ForceCloseReason, pOrder->IsAutoSuspend, pOrder->BusinessUnit,
		pOrder->RequestID, pOrder->OrderLocalID, pOrder->ParticipantID, pOrder->ClientID,
		pOrder->ExchangeInstID, pOrder->TraderID, pOrder->InstallID, pOrder->NotifySequence,
		pOrder->TradingDay, pOrder->SettlementID, pOrder->OrderSource, pOrder->OrderType,
		pOrder->InsertDate, pOrder->InsertTime, pOrder->ActiveTime, pOrder->SuspendTime, pOrder->UpdateTime,
		pOrder->CancelTime, pOrder->ActiveTraderID, pOrder->ClearingPartID, pOrder->SequenceNo,
		pOrder->UserProductInfo, pOrder->UserForceClose, pOrder->ActiveUserID, pOrder->BrokerOrderSeq,
		pOrder->RelativeOrderSysID);

}

extern unsigned long HHMISS2time(const char * timestr);//时分秒

void CTP_TradeSpi::OnRtnTrade(CThostFtdcTradeField *pTrade)
{
	E15_TIF_TradeData * e = tcb->CreateTradeInfo();

	if( !e )
		return ;

	e->SetInstrument(pTrade->InstrumentID);
	e->price = (pTrade->Price + 0.00000000001) * api_mgr->broker_ctrl->info->amplification;//g_price_amplification;
	e->amplification = api_mgr->broker_ctrl->info->amplification;//g_price_amplification;

	e->volume = pTrade->Volume;
	e->open_close = (pTrade->OffsetFlag == THOST_FTDC_OF_Open );
	e->close_today = (pTrade->OffsetFlag == THOST_FTDC_OF_CloseToday );//平今

	if( pTrade->Direction == THOST_FTDC_D_Buy )
		e->Direction = 1;
	else
		e->Direction = -1;

	//使用交易日而非自然日
	e->date = YYYYMMDD2Int(pTrade->TradingDay);
	e->time = HHMISS2time(pTrade->TradeTime)*1000; //精确到ms

	e->sid[0] = m_frontID;
	e->sid[1] = m_sessionID;
	e->sid[2] = atoi(pTrade->OrderRef);

	e->ExchangeID()->Memcpy(pTrade->ExchangeID, 9);
	e->OrderRefS()->Memcpy(pTrade->OrderRef, 13);
	e->OrderSysID()->Strcpy( pTrade->OrderSysID, 21);
	e->TradeID()->Memcpy( pTrade->TradeID, 21);
	e->UserData()->Memcpy( pTrade->UserID, sizeof(pTrade->UserID) );

	tcb->OnRtnTrade(e);

//	memcpy(e->ExchangeID, pTrade->ExchangeID, 9);
	tcb->Log(0, "OnRtnTrade::%s %s %s\n"
		"%s %s %s %s %s\n"
		"%s %s %c %c %.8f %d [%c][%c]\n"
		"%s %u %u %u [%s] [%c]\n",
		pTrade->BrokerID, pTrade->InvestorID, pTrade->UserID,
		pTrade->InstrumentID, pTrade->OrderRef, pTrade->ExchangeID, pTrade->OrderSysID, pTrade->TradeID,
		pTrade->TradeDate, pTrade->TradeTime, pTrade->OffsetFlag, pTrade->HedgeFlag, pTrade->Price, pTrade->Volume, pTrade->TradeType, pTrade->Direction,
		pTrade->TradingDay, pTrade->SequenceNo, pTrade->BrokerOrderSeq, pTrade->SettlementID, pTrade->OrderLocalID, pTrade->PriceSource);
}

int CTP_TradeSpi::Bank2Future(long money)
{
	CThostFtdcReqTransferField a = { 0 };
	strcpy(a.TradeCode, "202001");///业务功能码

	//itoa(0, a.BankID, 10);

	strcpy(a.BankBranchID, "0000");///期商代码
	strcpy(a.BrokerID, m_Broker.c_str() );

//	itoa(server_date,a.TradeDate, 10);///交易日期

	strcpy(a.TradeTime, "09:00:00");
	strcpy(a.BankSerial, "6889");///银行流水号
	strcpy(a.TradingDay, "20170829");///交易系统日期

	a.PlateSerial = 5;///银期平台消息流水号
	a.LastFragment = THOST_FTDC_LF_Yes;///最后分片标志 '0'=是最后分片
	a.SessionID = m_sessionID;
	//strcpy(a.CustomerName, "");///客户姓名
	a.IdCardType = THOST_FTDC_ICT_IDCard;///证件类型
	a.CustType = THOST_FTDC_CUSTT_Person;///客户类型
	//strcpy(a.IdentifiedCardNo, "310115198706241914");///证件号码
	/*strcpy(a.BankAccount, "123456789");
	strcpy(a.BankPassWord, "123456");///银行密码*/
	strcpy(a.BankAccount, "621485212110187");
	//strcpy(a.BankPassWord, "092812");///银行密码--不需要银行卡密码
	strcpy(a.AccountID, m_Account.c_str() );///投资者帐号
	//strcpy(a.Password, "092812");///期货密码--资金密码
	strcpy(a.Password, m_Passwd.c_str() );///期货密码--资金密码
	a.InstallID = 1;///安装编号
	a.FutureSerial = 0;///期货公司流水号
	a.VerifyCertNoFlag = THOST_FTDC_YNI_No;///验证客户证件号码标志
	strcpy(a.CurrencyID, "CNY");///币种代码
	a.TradeAmount = money;///转帐金额
	a.FutureFetchAmount = 0;///期货可取金额
	a.CustFee = 0;///应收客户费用
	a.BrokerFee = 0;///应收期货公司费用
	a.SecuPwdFlag = THOST_FTDC_BPWDF_BlankCheck;///期货资金密码核对标志
	a.RequestID = m_nRequestId++;///请求编号
	a.TID = 0;///交易ID
	int b = m_api->ctp->ReqFromBankToFutureByFuture(&a, 1);
	return b == 0;
}

int CTP_TradeSpi::Future2Bank(long money)
{
	CThostFtdcReqTransferField a = { 0 };
	strcpy(a.TradeCode, "202002");///业务功能码

//	itoa(bankid, a.BankID, 10);

	strcpy(a.BankBranchID, "0000");///期商代码
	strcpy(a.BrokerID, m_Broker.c_str() );

	//strcpy(a.BankBranchID, "0000");///银行分支机构代码
	//strcpy(a.TradeDate, "20170829");///交易日期
	//strcpy(a.TradeTime, "09:00:00");
	//strcpy(a.BankSerial, "");///银行流水号
	//strcpy(a.TradingDay, "20170829");///交易系统日期
	//a.PlateSerial= 0;///银期平台消息流水号

	a.LastFragment = THOST_FTDC_LF_Yes;///最后分片标志 '0'=是最后分片
	a.SessionID = m_sessionID;
	//strcpy(a.CustomerName, "");///客户姓名
	a.IdCardType = THOST_FTDC_ICT_IDCard;///证件类型
	strcpy(a.IdentifiedCardNo, "310115198706241914");///证件号码
	strcpy(a.BankAccount, "123456789");///银行帐号
	//strcpy(a.BankPassWord, "123456");///银行密码
	strcpy(a.AccountID, m_Account.c_str() );///投资者帐号
	strcpy(a.Password, m_Passwd.c_str() );///期货密码
	a.InstallID = 1;///安装编号
	a.CustType = THOST_FTDC_CUSTT_Person;
	//a.FutureSerial = 0;///期货公司流水号
	a.VerifyCertNoFlag = THOST_FTDC_YNI_No;///验证客户证件号码标志
	strcpy(a.CurrencyID, "CNY");///币种代码
	a.TradeAmount = money ;///转帐金额
	a.FutureFetchAmount = 0;///期货可取金额
	a.CustFee = 0;///应收客户费用
	a.BrokerFee = 0;///应收期货公司费用
	//a.SecuPwdFlag = THOST_FTDC_BPWDF_BlankCheck;///期货资金密码核对标志
	a.RequestID = m_nRequestId++;///请求编号
	a.TID = 0;///交易ID
	int b = m_api->ctp->ReqFromFutureToBankByFuture(&a, 1);
	return b == 0;
}


const char * check_broker_addr(const char * addr ,long len,long *port_out,const char ** ip_out,int *ip_len);

#ifdef GM_LoginSMField
///国密用户登录请求
struct CThostFtdcReqUserLoginSMField
{
	///交易日
	TThostFtdcDateType	TradingDay;
	///经纪公司代码
	TThostFtdcBrokerIDType	BrokerID;
	///用户代码
	TThostFtdcUserIDType	UserID;
	///密码
	TThostFtdcPasswordType	Password;
	///用户端产品信息
	TThostFtdcProductInfoType	UserProductInfo;
	///接口端产品信息
	TThostFtdcProductInfoType	InterfaceProductInfo;
	///协议信息
	TThostFtdcProtocolInfoType	ProtocolInfo;
	///Mac地址
	TThostFtdcMacAddressType	MacAddress;
	///动态密码
	TThostFtdcPasswordType	OneTimePassword;
	///保留的无效字段
	TThostFtdcOldIPAddressType	reserve1;
	///登录备注
	TThostFtdcLoginRemarkType	LoginRemark;
	///终端IP端口
	TThostFtdcIPPortType	ClientIPPort;
	///终端IP地址
	TThostFtdcIPAddressType	ClientIPAddress;
	///经纪公司名称
	TThostFtdcBrokerNameType	BrokerName;
	///认证码
	TThostFtdcAuthCodeType	AuthCode;
	///App代码
	TThostFtdcAppIDType	AppID;
	///PIN码
	TThostFtdcPasswordType	PIN;
};
#endif


void CTP_TradeSpi::ReqUserLoginSM(int force)
{
#ifndef GM_SSL
	ReqUserLogin(force);
	return;
#else	
	if( m_bLogin )
	{
		E15_Debug::PrintfNT(0, "CTP_TradeSpi 账户 %s 登录状态正常\n",m_AccountDisplay.c_str());
		tcb->Log(0, "CTP_TradeSpi 账户 %s 登录状态正常\n",m_AccountDisplay.c_str());

		return ;
	}
	if( m_try_login )
	{
		E15_Debug::PrintfNT(0, "CTP_TradeSpi 账户(%s)登录中，请等待响应 \n",m_AccountDisplay.c_str());
		tcb->Log(0, "CTP_TradeSpi 账户(%s)登录中，请等待响应 \n",m_AccountDisplay.c_str());
		return ;
	}

	if( m_addr_list.Size() < 1 )
	{
		E15_Debug::PrintfNT(0, "CTP_TradeSpi 账户(%s) 未指定有效地址 \n",m_AccountDisplay.c_str());
		tcb->Log(0, "CTP_TradeSpi 账户(%s) 未指定有效地址 \n",m_AccountDisplay.c_str());		
		return ;
	}

	unsigned int day = 0;
	unsigned int ms = 0;
	E15_SystemApi::GetDayTime(&day,&ms);

	if( m_invalid_user == day )
	{
		E15_Debug::PrintfNT(0, "CTP_TradeSpi 登录失败，请检查账户(%s)和密码是否正确\n",m_AccountDisplay.c_str());
		tcb->Log(0, "CTP_TradeSpi 登录失败，请检查账户(%s)和密码是否正确\n",m_AccountDisplay.c_str());
		return ; //账户不合法，当日不再进行登录
	}

	if( !m_api )
	{
		do
		{
			if( force )
				break;
			if( api_mgr->IsLoginTime(day,ms) )
				break;
			E15_Debug::Printf(0, "%s CTP_TradeSpi 当前时间柜台不可登录，稍后再试\n",m_AccountDisplay.c_str());
			tcb->Log(0, "CTP_TradeSpi 当前时间柜台不可登录，稍后再试...\n");
			tcb->OnLoginFailed(m_invalid_user);
			return ;

		}while(0);
		Restart();
		return ;
	}

	if( !m_is_connected )
	{
		E15_Debug::PrintfNT(0, "%s CTP_TradeSpi 连接未建立，等待连接中...\n",m_AccountDisplay.c_str());
		tcb->Log(0, "CTP_TradeSpi 连接未建立，等待连接中...\n");

		return ;
	}

	m_try_time = ms;
	m_req_time = ms;

	E15_Debug::PrintfNT(0, "LoginSM [%u] CTP_TradeSpi 账户(%s)登录中，请等待响应 \n",m_try_time,m_AccountDisplay.c_str());
	tcb->Log(0, "LoginSM [%u] CTP_TradeSpi 账户(%s)登录中，请等待响应 \n",m_try_time,m_AccountDisplay.c_str());

	E15_SystemApi::gettimeofday(&tv_sec, &tv_usec);
	m_try_login = true;
	CThostFtdcReqUserLoginSMField req;
	memset(&req, 0, sizeof(req));

	E15_STRNCPY(req.BrokerID, m_Broker.c_str());
	E15_STRNCPY(req.UserID, m_Account.c_str());
	E15_STRNCPY(req.Password, m_Passwd.c_str());

	E15_STRNCPY(req.AppID,m_appid);
	E15_STRNCPY(req.AuthCode,m_authcode);
	E15_STRNCPY(req.PIN,m_pin_code);

	E15_STRNCPY(req.UserProductInfo, user_product_info.c_str());
	//E15_SNPRINTF(req.BrokerName, "_%s",req.BrokerID);

	//m_TradeLock.Lock();
	long port = 0;
	const char * ip = 0;
	int ip_len = 0;

	const char * broker_addr = m_addr_list.At(0)->c_str();
	check_broker_addr(broker_addr,-1,&port,&ip,&ip_len);
//	Addr_2_ip_port(broker_addr,&ip,&port);
	char ip_buff[128] = {0};
	if( ip_len > 120 )
		ip_len = 120;
	strncpy(ip_buff,ip,ip_len);
	
	int nRet = 0;
	E15_Debug::Printf(0,"Cert %s:%ld\n",ip_buff,port);
	gm_helper->Init(req.BrokerID,req.UserID,req.Password,req.PIN,ip_buff,port);
	int index = 0;
	do
	{
		int nFinish = 1;
		const char * cert_id = 0;
		cert_id = gm_helper->CertQuery();
		if( !cert_id )
			gm_helper->CertEnroll();
// #ifdef GM_SSL
		nRet = m_api->ctp->ReqUserLoginSM(&req, m_nRequestId++);
		E15_Debug::Printf(0,"ReqUserLoginSM  ret = %d\n",nRet);
// #else
// 		nRet = -5;
// 		E15_Debug::Printf(0,"ReqUserLoginSM  ret = %d\n",nRet);
// #endif
		if( nRet == -5 )
		{
			//非国密柜台，走普通模式
			tcb->Log(0, "ReqUserLoginSM 非国密柜台，使用非商密模式登陆");
			ReqAuth();
			return ;
		}
		//
		switch( nRet )
		{
		case 0:
			gm_helper->CertQueryRevoke();
			break;
			// cert_id = gm_helper->CertQuery();
			// if( cert_id )
			// {
			// 	gm_helper->CertRevoke(cert_id);
			// 	E15_Debug::Printf(0,"CertQuery ret = %s\n",cert_id);
			// }
			break;
		case 4108:
			gm_helper->CertDelay();
			//证书延期
			nFinish = 0;
			break;
		case 4102:
		case 4107:
			//证书无效，重新申请证书
			gm_helper->CertEnroll();
			nFinish = 0;
			break;
		case 4109:
			//PIN码错误
			break;
		case 4110:
			//PIN码错误次数超限被锁定，需要重置
			//ResetPin
			break;
		default:
			tcb->Log(0, "Request send failed, nRet = %d", nRet);
			break;
		}
		if( nFinish )
			break;
	}while(1);	
#endif	
}

