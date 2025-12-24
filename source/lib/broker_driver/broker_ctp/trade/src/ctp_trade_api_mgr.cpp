#include <unistd.h>

#include "E15_debug.h"
#include "E15_system.h"
#include "E15_file.h"

#include "ctp_trade_api_mgr.h"

#include "ctp_trade_helper.h"

TradeApiMgr::TradeApiMgr()
{
	sdk_dll = 0;
	create_func.func = 0;
	api_func_ver = 0;
	api_list = new E15_Queue(1,0);
	broker_ctrl = CreateBrokerControl();
}

TradeApiMgr::~TradeApiMgr()
{
	delete api_list;
	create_func.func = 0;
	if( sdk_dll )
		E15_SystemApi::UnloadDll(sdk_dll);
	sdk_dll = 0;

	delete broker_ctrl;
}

#ifdef WIN32
const char * create_trade_func_name[2] =
{
	"?CreateFtdcTraderApi@CThostFtdcTraderApi@@SAPEAV1@PEBD@Z",
	"?CreateFtdcTraderApi@CThostFtdcTraderApi@@SAPEAV1@PEBD_N@Z"
} ;
#else
const char * create_trade_func_name[2] =
{
	"_ZN19CThostFtdcTraderApi19CreateFtdcTraderApiEPKc",
	"_ZN19CThostFtdcTraderApi19CreateFtdcTraderApiEPKcb"
} ;
#endif

typedef const char * (*trade_GetApiVersion)();

void TradeApiMgr::load_api_so()
{
	if( create_func.func )
		return ;
	if( !sdk_dll )
	{
		E15_String cur_path;
		E15_SystemApi::CurrentDir(&cur_path);

		chdir( dll_path.c_str() );
		sdk_dll = E15_SystemApi::LoadDll( "./trade_sdk.dll");// sdk_dll_file.c_str() );
		chdir( cur_path.c_str() );
	}
	if (!sdk_dll)
	{
		E15_Debug::Printf(0,"无法加载%s/trade_sdk.dll\n",dll_path.c_str());
		E15_Debug::Log(0,"无法加载%s/trade_sdk.dll\n",dll_path.c_str());
		return ;
	}


	trade_GetApiVersion get_api_ver = 0;
	const char * api_ver_s = "_unknown_";

#ifdef WIN32
	//?CreateFtdcMdApi@CThostFtdcMdApi@@SAPEAV1@PEBD_N1@Z
	get_api_ver = (trade_GetApiVersion)E15_SystemApi::Function(sdk_dll, "?GetApiVersion@CThostFtdcTraderApi@@SAPEBDXZ");
#else
	get_api_ver = (trade_GetApiVersion)E15_SystemApi::Function(sdk_dll, "_ZN19CThostFtdcTraderApi13GetApiVersionEv");
#endif
	do
	{
		if( !get_api_ver )
			break;
		api_ver_s = get_api_ver();
		if( api_ver_s )
			break;
		api_ver_s = "_unknown_";
	} while (0);

	
	for( api_func_ver =1; api_func_ver >= 0; api_func_ver --)
	{
		create_func.func = E15_SystemApi::Function(sdk_dll, create_trade_func_name[api_func_ver]);
		if( create_func.func )
		{
			//
			break;
		}
	}
	broker_ctrl->SetApiVer(api_func_ver);

	E15_Debug::Printf(0,"[%s/trade_sdk.dll] version=%s,func =%s\n",dll_path.c_str() ,api_ver_s, create_trade_func_name[api_func_ver]);
	E15_Debug::Log   (0,"[%s/trade_sdk.dll] version=%s,func =%s\n",dll_path.c_str() ,api_ver_s, create_trade_func_name[api_func_ver]);
	if (create_func.func)
		return ;

	E15_Debug::Printf(0,"%s/trade_sdk.dll 无CreateFtdcTraderApi函数\n",dll_path.c_str());
	E15_Debug::Log(0,"无法加载%s/trade_sdk.dll 无CreateFtdcTraderApi函数\n",dll_path.c_str());
}

int TradeApiMgr::Init(const char *_api_path,const char * version )
{
	if( !version )
		version = "api";
	E15_String tc_ini;
	tc_ini.Sprintf("%s/%s/control.ini",_api_path,version);
	if( !E15_FileApi::Exist(tc_ini.c_str()) )
	{
		tc_ini.Sprintf("%s/control.ini",_api_path);
	}

	E15_String product_ini;
	product_ini.Sprintf("%s/%s/product.ini",_api_path,version);
	if( !E15_FileApi::Exist(product_ini.c_str()) )
	{
		product_ini.Sprintf("%s/product.ini",_api_path);
	}


	broker_ctrl->Init(tc_ini.c_str(),product_ini.c_str() );

	if( create_func.func )
		return 1;
	api_path.Sprintf("%s/%s",_api_path,version);
	dll_path.Sprintf("%s/%s",_api_path,version);

	load_api_so();

	if (!create_func.func)
		return 0;
	return 1;
}

E15_TradeApi * TradeApiMgr::CreateApi(const char * data_path)
{
	if( !create_func.func )
		return 0;

	TradeHelperCtp * api = new TradeHelperCtp;
	api->broker_ctrl = broker_ctrl;
	api->InitSdk(this,api_path.c_str(),data_path);

	return api;
};


TradeApiItem * TradeApiMgr::CreateCtpApi(const char * path)
{
	load_api_so();
	if( !create_func.func )
		return 0;

	if( !path )
		path = "./tmp";
	if( path[0] == 0 )
		path = "./tmp";

	CThostFtdcTraderApi * api = 0;
	if( api_func_ver == 0 )
		api = create_func.v1( path);
	else
		api = create_func.v2( path,true);

	if( !api )
		return 0;
	TradeApiItem * ret = new  TradeApiItem;
	ret->ctp = api;
	api_list->PutTail(ret);
	return ret;
}

void TradeApiMgr::ReleaseCtpApi(TradeApiItem *& pi_release)
{
	if( !pi_release )
		return ;
	TradeApiItem * pi = pi_release;
	pi_release = 0;
	do
	{
		if( !sdk_dll )
			break;
		if( !pi->ctp )
			break;
		pi->ctp->RegisterSpi(0);
		E15_SystemApi::Sleep(50);
		pi->ctp->Release();
	}while(0);

	pi->ctp = 0;
	delete pi;
	pi = 0;

	if( api_list->Count() > 0 )
		return ;
	//释放dll(避免ctp资源累积)
	create_func.func = 0;
	if( sdk_dll )
		E15_SystemApi::UnloadDll(sdk_dll);
	sdk_dll = 0;
}


extern long g_price_amplification;

int TradeApiMgr::IsSupportBullAndBearPos()
{
	return broker_ctrl->info->BullAndBearPos;
}

long  TradeApiMgr::GetMagnification()
{
	return broker_ctrl->info->amplification;
}


int TradeApiMgr::IsLoginTime(unsigned int day,unsigned int t)
{
	//return Is_Login_Time(day,t);
	return broker_ctrl->is_login_time(day, t);
}

int TradeApiMgr::NeedAuthen()
{
	return broker_ctrl->info->need_auth;
}

extern "C"
{
E15_TradeInterface_API E15_TradeApiMgr * Create_E15_TradeApiMgr()
{
	return new TradeApiMgr;
}
};

