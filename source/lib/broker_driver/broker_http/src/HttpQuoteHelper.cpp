#include <E15_system.h>
#include <E15_debug.h>

#include "E15_file.h"
#include "E15_dispatch.h"

#include "HttpQuoteSpi.h"
#include "HttpQuoteHelper.h"


HttpQuoteHelper::HttpQuoteHelper()
{
    broker_ctrl = 0;
    spi = 0;//
    dp = 0;
}

HttpQuoteHelper::~HttpQuoteHelper()
{
    delete spi;
    delete dp;
    
}

int http_IsLoginTime(unsigned int day,unsigned int t )
{
    int week_index = E15_SystemApi::GetDayWeek(day);
    if( week_index >= 6 )
        return 0; //周六，日都无交易

    unsigned mmdd = day % 10000;

    //提前15分钟进入可登录状态

    if( t <  92500000 )	//预留20分钟查询保证金手续费
        return 0;
    //中午11:30:00::000 ~ 13:00:00:000 无交易 （各调整5分钟）
    if( t < 113500000 )
        return 1;
    if(  t < 125500000 )
        return 0; //用来计算主力和次主力
    if( t <= 150500000 ) //15:15:00::000 +5分钟
        return 1;
    return 0;
}

int HttpQuoteHelper::IsLoginTime(unsigned int day,unsigned int t)
{
    return http_IsLoginTime(day,t);
}

void HttpQuoteHelper::Init(const char * broker_id,const char * user,const char * pwd ,const char * addr)
{
    broker.id.Strcpy(broker_id);
    broker.user.Strcpy(user);
    broker.pwd.Strcpy(pwd);
    broker.addr.Strcpy(addr);
    broker.lua_file.Sprintf("./lua/depth_%s.lua",broker_id);

    init_info.broker_id = broker.id.c_str();
    init_info.user = broker.user.c_str();
    init_info.pwd = broker.pwd.c_str();
    init_info.addr = broker.addr.c_str();
    init_info.lua_file = broker.lua_file.c_str();
}

void HttpQuoteHelper::Start(E15_QuoteCallback * callback)
{
    dp = new E15_Dispatch;
    spi = new HttpQuoteSpi(dp,callback);
    dp->Start(spi,"depth(%s)","lua_http");
    dp->PushFirst(0,0,0,0,(E15_Object*)&init_info,0);
    init_info.init_evt.Wait();
    //请求登录
    dp->Push(0,0,2,0,(E15_Object*)&init_info,0);

    dp->SetTimer(spi,0,0,0,0,3000,0,&timer_id,0,0);
}

void HttpQuoteHelper::Stop()
{
    dp->ClearTimer(&timer_id);
    dp->Stop();
}

void HttpQuoteHelper::ReLogin(int)
{
    dp->Push(0,0,2,0,(E15_Object*)0,0);
}

int HttpQuoteHelper::QueryInstrument(E15_InstrumentCallback * cb) //查询合约列表，返回0表示不支持,此时只能从交易插件获取合约列表(CTP恶心设计)
{
    return dp->Send(0,0,1,0,(E15_Object*)cb,0);
}

int HttpQuoteHelper::SubscribeMarketData(const char * pInstrumentID,const ExchangeBaseInfo * exchange)	//订阅行情
{
    return 1;
}

int HttpQuoteHelper::UnSubscribeMarketData(const char *pInstrumentID,const ExchangeBaseInfo * exchange)	//取消订阅
{
    return 1;
}


int HttpQuoteHelper::SubscribeMarketData(const char **  ins_list,int cnt,const ExchangeBaseInfo * exchange )	//订阅行情
{
    dp->Send(0,0,3,cnt,(E15_Object*)ins_list,0);
    return 0;
}

int HttpQuoteHelper::UnSubscribeMarketData(const char **  ins_list,int cnt,const ExchangeBaseInfo * exchange) //取消订阅
{
    dp->Send(0,0,4,cnt,(E15_Object*)ins_list,0);
    return 0;
}

E15_BrokerCtrl * HttpQuoteHelper::GetControl()
{
	return broker_ctrl;
}

#include "broker_ctrl.h"

QuoteApiMgr::QuoteApiMgr()
{
    broker_ctrl = CreateBrokerControl();
}

QuoteApiMgr::~QuoteApiMgr()
{
    delete broker_ctrl;
}

int QuoteApiMgr::IsSupportQueryInstrument()
{
    return 1;
}

int QuoteApiMgr::Init(const char * api_path,const char * auth ){
    E15_Debug::Printf(0,"%s \n",__FUNCTION__);

	E15_String tc_ini;
	tc_ini.Sprintf("%s/%s/control.ini",api_path,auth);
	if( !E15_FileApi::Exist(tc_ini.c_str()) )
	{
		tc_ini.Sprintf("%s/control.ini",api_path);
	}
	E15_String p_ini;
	p_ini.Sprintf("%s/%s/product.ini",api_path,auth);
	if( !E15_FileApi::Exist(p_ini.c_str()) )
	{
		p_ini.Sprintf("%s/product.ini",api_path);
	}

	broker_ctrl->Init(tc_ini.c_str() ,p_ini.c_str());

    return 0;
}
E15_QuoteApi * QuoteApiMgr::CreateApi(const char * data_path){

    E15_Debug::Printf(0,"%s \n",__FUNCTION__);

    HttpQuoteHelper * ret = new HttpQuoteHelper();
    ret->broker_ctrl = broker_ctrl;
    return ret;
}

int QuoteApiMgr::BatchSubscribeList()
{
	return 512;
}

int QuoteApiMgr::IsLoginTime(unsigned int day, unsigned int t) 
{
    return 1;
}

E15_QuoteInterface_API E15_QuoteApiMgr * Create_E15_QuoteApiMgr()
{
    return new QuoteApiMgr;
}


