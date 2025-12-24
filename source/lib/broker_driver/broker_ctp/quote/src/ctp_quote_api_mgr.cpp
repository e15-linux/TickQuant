#include <unistd.h>

#include "E15_debug.h"
#include "E15_system.h"
#include "E15_file.h"

#include "ctp_quote_api_mgr.h"

#include "ctp_quote_helper.h"


QuoteApiMgr::QuoteApiMgr()
{
	sdk_dll = 0;
	create_func.func = 0;
	api_func_ver = 0;

	api_list = new E15_Queue(1,0);
	broker_ctrl = CreateBrokerControl();
}

QuoteApiMgr::~QuoteApiMgr()
{
	delete api_list;
	create_func.func = 0;
	api_func_ver = 0;
	if( sdk_dll )
		E15_SystemApi::UnloadDll(sdk_dll);
	sdk_dll = 0;
	delete broker_ctrl;
}

typedef const char * (*quote_GetApiVersion)();

#ifdef WIN32
const char * create_md_func_name[2] =
{
	"?CreateFtdcMdApi@CThostFtdcMdApi@@SAPEAV1@PEBD_N1@Z",
	"?CreateFtdcMdApi@CThostFtdcMdApi@@SAPEAV1@PEBD_N1_N@Z"
} ;
#else
const char * create_md_func_name[2] =
{
	"_ZN15CThostFtdcMdApi15CreateFtdcMdApiEPKcbb",
	"_ZN15CThostFtdcMdApi15CreateFtdcMdApiEPKcbbb"
} ;
#endif

void QuoteApiMgr::load_api_so()
{
	if( create_func.func )
		return ;
	const char * dll_path = sdk_dll_path.c_str();
	if( !sdk_dll )
	{
		E15_String cur_path;
		E15_SystemApi::CurrentDir(&cur_path);

		chdir( dll_path );
		sdk_dll = E15_SystemApi::LoadDll( "./quote_sdk.dll"); //sdk_dll_file.c_str() );//
		chdir( cur_path.c_str() );
	}
	if (!sdk_dll)
	{
		E15_Debug::Printf(0,"无法加载%s/quote_sdk.dll\n",dll_path );
		E15_Debug::Log(0,"无法加载%s/%s/quote_sdk.dll\n",dll_path);
		return;
	}
	quote_GetApiVersion get_api_ver = 0;
	const char * api_ver_s = "_unknown_";
	api_func_ver = 1;

#ifdef WIN32
	//?CreateFtdcMdApi@CThostFtdcMdApi@@SAPEAV1@PEBD_N1@Z
	get_api_ver = (quote_GetApiVersion)E15_SystemApi::Function(sdk_dll, "?GetApiVersion@CThostFtdcMdApi@@SAPEBDXZ");
#else
	get_api_ver = (quote_GetApiVersion)E15_SystemApi::Function(sdk_dll, "_ZN15CThostFtdcMdApi13GetApiVersionEv");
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

	for( api_func_ver = 1;  api_func_ver >= 0; api_func_ver --)
	{
		create_func.func = E15_SystemApi::Function(sdk_dll, create_md_func_name[api_func_ver]);
		if( create_func.func )
		{
			break;
		}
	}

	broker_ctrl->SetApiVer(api_func_ver);
	E15_Debug::Printf(0,"[%s/quote_sdk.dll] version=%s,func_name =%s\n",dll_path ,api_ver_s, create_md_func_name[api_func_ver]);
	E15_Debug::Log   (0,"[%s/quote_sdk.dll] version=%s,func_name =%s\n",dll_path ,api_ver_s, create_md_func_name[api_func_ver]);

	if( create_func.func )
		return ;

	E15_Debug::Printf(0,"未找到CreateFtdcMdApi [%s/quote_sdk.dll]\n",dll_path );
	E15_Debug::Log   (0,"未找到CreateFtdcMdApi [%s/quote_sdk.dll]\n",dll_path );
	return ;
}

int QuoteApiMgr::Init(const char *_api_path,const char * version)
{
	if (!version)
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
	broker_ctrl->Init(tc_ini.c_str() ,product_ini.c_str() );

	if( create_func.func )
		return 1;
	api_path.Sprintf("%s/%s",_api_path,version);
	sdk_dll_path.Sprintf("%s/%s/",_api_path,version);
	load_api_so();

	if( !create_func.func )
		return 0;

	return 1;
}


MdApiItem *  QuoteApiMgr::CreateCtpApi(const char * path)
{
	load_api_so();
	if( !create_func.func )
		return 0;

	if( !path )
		path = "./tmp";
	if( path[0] == 0 )
		path = "./tmp";


	CThostFtdcMdApi * api = 0;
	if( api_func_ver == 0 )
		api = create_func.v1( path,false,false);
	else
		api = create_func.v2( path,false,false,true);
	if( !api )
		return 0;

	MdApiItem * ret = new  MdApiItem;
	ret->ctp = api;

	api_list->PutTail(ret);
	return ret;
}

void QuoteApiMgr::ReleaseCtpApi(MdApiItem *& pi)
{
	if( !pi )
		return ;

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

E15_QuoteApi * QuoteApiMgr::CreateApi(const char * data_path)
{
	if( !create_func.func )
		return 0;

	QuoteHelperCtp * api = new QuoteHelperCtp;
	api->broker_ctrl = broker_ctrl;
	api->InitSdk(this,api_path.c_str(),data_path);
	return api;
};

int QuoteApiMgr::IsSupportQueryInstrument()
{
	return 0;
}
//根据合约信息再次调整或者过滤部分数据(主要是针对部分交易所成交量和成交额)，当返回 -1，表示该数据被放弃（由于行情中无交易所字段，所以通过回调的方式来处理）
int QuoteApiMgr::AdjustDepth(E15_ContractInfo * ins,MarketDepthData2 * depth,const MarketDepthData2 * pre)
{
	int ret = doAdjust(ins,depth,pre);
	if( ret < 0 )
		return ret;

	if(pre->base.nTradeDay == 0 )
		return ret;
	if(depth->base.nTradeDay != pre->base.nTradeDay )
		return ret; //交易日改变
	//同一交易日，计算相对成交量
	if( pre->base.iVolume != 0 )
	{
		if( depth->base.iVolume > pre->base.iVolume)
			depth->base.tick_volume = depth->base.iVolume - pre->base.iVolume;
	}

	if( depth->base.tick_volume == 0 )
		return ret;
		//计算tick内的平均成交价格
	depth->base.AveragePrice = (depth->base.iTurnover - pre->base.iTurnover) / (depth->base.tick_volume*ins->product->Multiple);
	return ret;
}

int QuoteApiMgr::doAdjust(E15_ContractInfo * ins,MarketDepthData2 * depth,const MarketDepthData2 * pre_tick)
{
	//检查时间是否在有效范围内
	if (Exchange_UNKNOWN == ins->product->exchange_type )
		return 0;
	if( ins->product->exchange_type >= STOCK_CN_FURURE_Max)
		return 0;

	if( depth->base.iVolume > 0 )
	{
		if( depth->base.iTurnover <= 0 )
			return -1;
		if( depth->base.OpenInterest == 0 )
			return -2;
	}
	switch( ins->product->exchange_type)
	{
	case FUTURE_CN_CFFEX:
		depth->base.dyn.AveragePrice /= ins->product->Multiple;
		break;
	case FUTURE_CN_SHFE:
	case FUTURE_CN_DCE:
		depth->base.dyn.AveragePrice /= ins->product->Multiple;
		break;
	case FUTURE_CN_CZCE:
		depth->base.iTurnover *= ins->product->Multiple;
		break;
	case FUTURE_CN_INE:
		depth->base.dyn.AveragePrice /= ins->product->Multiple;
		break;
	default:
		break;
	}

	do
	{
		if( !pre_tick )
			break;

		if( broker_ctrl->info->depth_reversible )
			break;
		if( depth->base.nTradeDay == pre_tick->base.nTradeDay )
		{
			//同一个交易日内，成交量和成交额递增。
			if( depth->base.iVolume < pre_tick->base.iVolume )
				return -1;
			if( depth->base.iTurnover < pre_tick->base.iTurnover )
				return -1;
		}
		if( depth->base.uuid > pre_tick->base.uuid )
			break;
		if( depth->base.uuid < pre_tick->base.uuid )
			return -1;

		if( ins->product->exchange_type != FUTURE_CN_CZCE)
			return -1;//别的交易所，不应该相等

		//郑州的行情时间只到秒级别,同一秒第2笔行情需要进行调整
		if( (depth->base.nTime % 1000 ) > 750 )
			return -1;
		depth->base.nTime += 250;
	}while(0);

	if( !broker_ctrl->is_trade_time(ins->product->exchange, ins->product->id, depth->base.nActionDay, depth->base.nTime) )
	{
		return -9999;
	}
	return 1;
}


int QuoteApiMgr::IsLoginTime(unsigned int day,unsigned int t)
{
	//return Is_Login_Time(day,t);
	return broker_ctrl->is_login_time(day, t);
}

int QuoteApiMgr::BatchSubscribeList()
{
	return broker_ctrl->info->batch_subscribe_limit;
}

extern "C"
{
E15_QuoteInterface_API E15_QuoteApiMgr * Create_E15_QuoteApiMgr()
{
	return new QuoteApiMgr;
}
};

