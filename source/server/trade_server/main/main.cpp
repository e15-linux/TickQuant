#include <stdio.h>
#include <unistd.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <getopt.h>

#include "E15_console.h"
#include "E15_value.h"

#include "E15_debug.h"
#include "E15_log.h"
#include "E15_system.h"

#include "E15_socket.h"
#include "main.h"
#include "admin_inf.h"

#include "trade_inf.h"
#include "trade_plugin.h"

#include "strategy_inf.h"
#include "trade_server.h"
#include "dia_inf.h"

#include "http_plugin.h"
#include "E15_script_glue.h"

const char * g_appid = "RFFT";
const char * g_follow_user = 0;
int g_follow_multi = 1;

E15_HttpEmbed * g_http = 0;

E15_Service * g_server;

E15_App::E15_App()
{
	m_server = 0;
	m_socket = 0;
	bundle.app = this;
	http = 0;
	http_plugin = 0;
}

void MainLog(void * log,int level,const char * fmt,va_list ap)
{
   ((E15_Log *) log)->PrintfV(level, fmt, ap);
}

static struct option long_options[] =
{
   {"strategy",  required_argument,	NULL, 0},
   {"thread",  optional_argument,	NULL, 1},
   {"user",  optional_argument,	NULL, 2},
   {"group", optional_argument,	NULL, 3},
   {"appid", optional_argument,	NULL, 4},
   {"dia", optional_argument,	NULL, 5},//图表的配置类型
   {"follow_user", required_argument,	NULL, 6},//跟单用户
   {"follow_multi", required_argument,	NULL, 7},//跟单倍数，默认为1
   {"def_quote",required_argument,NULL,8},	//默认行情地址支持
   {"http", optional_argument,	NULL, 9},
   {0, 0, 0, 0}
};

int E15_App::OnInit(int argc,char * argv[])
{
	m_log.Init("E15_trade",100);
	E15_Debug::SetLogObj(&m_log);
	E15_Debug::SetLog(&m_log, MainLog );

	m_socket = new E15_Socket;
	m_socket->Start();

	long strategy_id = -1;
	const char * user = "";
	const char * group = "default";
	const char * dia_ini = 0;
	const char * def_quote = 0;
	m_inf.Read("../ini/interface.ini");
	m_inf.SetSection("role");

	int option_index = 0;
	int handler_cnt = 4;
	do
	{
		int c = getopt_long(argc, argv, "", long_options, &option_index);
		if( c < 0 )
			break;

		switch( c )
		{
		case 0:
			if( optarg )
				strategy_id = atol(optarg);
			break;
		case 1:
		{
			if( !optarg )
				break;
			handler_cnt = atoi( optarg );
		}
		break;
		case 2:
			if( !optarg )
				break;
			user = optarg;
			break;
		case 3:
		{
			if( !optarg )
				break;
			group = optarg ;
		}
		break;
		case 4:
		{
			if( !optarg )
				break;
			g_appid = optarg;
		}
		break;
		case 5:
			dia_ini = optarg;
			break;
		case 6:
			g_follow_user = optarg;
			break;//被跟单用户
		case 7:
			if( !optarg )
				break;
			g_follow_multi = atoi(optarg);
			if( g_follow_multi < 0 )
				g_follow_multi = 0;
			break;//跟单倍数
		case 8:
			def_quote = optarg;
			break;
		case 9:
			http_plugin = new E15_HttpPlugin;
			http_plugin->Init("E15_http_embed.dll");
			http = http_plugin->CreateEmbed();
			g_http = http;
			g_http->Start(m_socket,"../ini/http.ini");
			break;		
		default:
			break;
		}
	}while(1);

	m_server = new E15_TradeServer(&m_inf);
	g_server = m_server;
	m_server->m_modules = &bundle;
	bundle.server = m_server;
//	bundle.plugin = 0;

	bundle.trade = Create_E15_TradeModule();

	if( strategy_id > 0 )
	{
		bundle.strategy_id = strategy_id;
		bundle.trade_triger = new E15_TradeTrigerPlugin(&bundle);
		bundle.strategy = Create_E15_StrategyModule(  );
		E15_String plugin_path;

		plugin_path.Sprintf("../strategy/%d/",strategy_id);
		bundle.strategy->Init(handler_cnt, strategy_id, plugin_path.c_str() );

		bundle.driver = bundle.strategy->TypeInfo();

		bundle.strategy->Start();

		if( bundle.driver->CountAll() > 0 )
		{
			bundle.dia_triger = new StrategyDiaTriger(&bundle);
			bundle.dia = CreateDiaModule();
			handler_cnt = bundle.dia->Init(handler_cnt,nullptr,dia_ini);
			bundle.dia->MapDriver(bundle.driver);

			bundle.dia->Start();
		}
	}
	else
		bundle.trade_triger = new E15_TradeTrigerHelper(&bundle);

	m_server->Start(m_socket,"../ini/server.ini");

	bundle.trade->Init(bundle.trade_triger, 0, "../ini/arbitrage.ini", def_quote);
	bundle.trade->Start(user, group);

	return 1;
}


void E15_App::OnDestroy()
{
	if( http )
		http->Stop();	

	m_server->Stop();

	if( bundle.dia )
		bundle.dia->Stop();
	if( bundle.strategy )
		bundle.strategy->Stop(0);
	if( bundle.trade )
		bundle.trade->Stop();

    m_socket->Stop();

    delete bundle.strategy;

    delete bundle.dia;
    delete bundle.dia_triger;
    delete bundle.trade;
    delete bundle.trade_triger;

    delete m_server;
    delete m_socket;
	delete http;
	delete http_plugin;
	
    E15_Debug::SetLog( 0 );
}

void InitCmd(E15_ConsoleApp * app,E15_StockModuleBundle * tm);

int main(int argc,char * argv[])
{
	E15_App app;

	InitCmd(&app,&app.bundle);

	app.Run(argc,argv);
	return 0;
}
