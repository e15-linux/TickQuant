#include <stdlib.h>

#include "E15_debug.h"
#include "E15_system.h"
#include "E15_file.h"
#include "E15_ini.h"

#include "broker_engine.h"
#include "trade_safe.h"


E15_BrokerEngine::E15_BrokerEngine()
{
	m_quote_handler = 0;
	m_trade_handler = 0;

	quote_mgr = 0;
	trade_mgr = 0;

	m_init = 0;
	api_name = "unknown";
	api_path = "unknown";
}

E15_BrokerEngine::~E15_BrokerEngine()
{
	delete quote_mgr;
	delete trade_mgr;

	if( m_quote_handler )
		E15_SystemApi::UnloadDll(m_quote_handler);
	if( m_trade_handler )
		E15_SystemApi::UnloadDll(m_trade_handler);
}

int E15_BrokerEngine::isInitOk()
{
	return m_init;
}


#ifdef DEBUG
	const char * run_type_dir = "debug";
#else
	const char * run_type_dir = "release";
#endif


E15_InstrumentCallback * CreateInstrumentCallback(E15_Dispatch * dispatch,E15_Id * engine_id );
E15_QuoteCallback * CreateQuoteCallback(E15_Dispatch * dispatch,E15_Id * engine_id );

int  E15_BrokerEngine::Init(const char * api,const char * trade_so,const char * quote_so,const char * version)
{
	//m_api.Strcpy(api);
	m_api.Sprintf("%s/%s",api,version);
	const char * module_path = getenv("E15_Stock_Modules_Path");
	if( !module_path )	
		module_path = "../modules";
	m_path.Sprintf("%s/broker/drivers/%s/",module_path,api);

	api_name = m_api.c_str();
	api_path = m_path.c_str();

	E15_String quote_path;
	E15_String trade_path;


	quote_path.Sprintf("%s/%s/%s/%s",m_path.c_str(),version,run_type_dir,quote_so);
	if( trade_so )
		trade_path.Sprintf("%s/%s/%s/%s",m_path.c_str(),version,run_type_dir,trade_so );

	E15_QuoteApiMgr * (*pCreate_QuoteApiMgr)() = 0;
	E15_TradeApiMgr * (*pCreate_TradeApiMgr)() = 0;

	m_init = -1;

	int init_status = 0;

	do
	{
		//行情插件
		m_quote_handler = E15_SystemApi::LoadDll(quote_path.c_str());
		if( !m_quote_handler )
		{
			E15_Debug::Printf(0,"无法加载行情插件 %s \n",quote_path.c_str());
			E15_Debug::Log(0,"无法加载行情插件 %s \n",quote_path.c_str());
			break;
		}

		pCreate_QuoteApiMgr = (E15_QuoteApiMgr * (*)())E15_SystemApi::Function(m_quote_handler, "Create_E15_QuoteApiMgr");
		if( pCreate_QuoteApiMgr )
		{
			init_status |= 1;
			quote_mgr = pCreate_QuoteApiMgr();
			if( quote_mgr )
				quote_mgr->Init(m_path.c_str(),version);
			break;
		}
		E15_SystemApi::UnloadDll(m_quote_handler);
		m_quote_handler = 0;

		E15_Debug::PrintfNT(0,"行情插件%s错误：Create_E15_QuoteApiMgr 函数不存在 \n",quote_path.c_str());
		E15_Debug::Log(0,"行情插件%s错误：Create_E15_QuoteApiMgr 函数不存在 \n",quote_path.c_str());
	}while(0);

	do
	{
		//交易插件
		if( !trade_so )
			break;
		m_trade_handler = E15_SystemApi::LoadDll(trade_path.c_str());
		if( !m_trade_handler )
		{
			E15_Debug::Printf(0,"无法加载交易插件 %s \n",trade_path.c_str());
			E15_Debug::Log(0,"无法加载交易插件 %s \n",trade_path.c_str());
			break;
		}

		pCreate_TradeApiMgr = (E15_TradeApiMgr * (*)())E15_SystemApi::Function(m_trade_handler, "Create_E15_TradeApiMgr");
		if( pCreate_TradeApiMgr )
		{
			m_init |= 2;
			trade_mgr = pCreate_TradeApiMgr();
			do
			{

				if( !trade_mgr )
					break;
				trade_mgr->Init(m_path.c_str() , version );

			}while(0);

			break;
		}
		E15_SystemApi::UnloadDll(m_trade_handler);
		m_trade_handler = 0;

		E15_Debug::Printf(0,"交易插件%s错误：Create_E15_TradeApiMgr 函数不存在 \n",trade_path.c_str());
		E15_Debug::Log(0,"交易插件%s错误：Create_E15_TradeApiMgr 函数不存在 \n",trade_path.c_str());
	}while(0);

	if( 0 == init_status )
		m_init = -1;
	else
		m_init = init_status;

	return m_init;
}

E15_TradeApi * E15_BrokerEngine::CreateTrade(const char * data_path)
{
	if( !trade_mgr )
		return 0;

	return trade_mgr->CreateApi(data_path);
}

E15_QuoteApi * E15_BrokerEngine::CreateQuote(const char * data_path)
{
	if( !quote_mgr )
		return 0;

	return quote_mgr->CreateApi(data_path);
}

int E15_BrokerEngine::AdjustDepth(E15_ContractInfo * ins,MarketDepthData2 * depth,const MarketDepthData2 * pre_tick)
{
	if( !quote_mgr )
		return 0;

	return quote_mgr->AdjustDepth(ins,depth,pre_tick);
}
