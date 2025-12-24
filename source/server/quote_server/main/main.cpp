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

#include "E15_timer.h"
#include "E15_socket.h"
#include "E15_ini.h"

#include "quote_server_msg.h"
#include "quote_server_data.h"

#include "trade_inf.h"

#include "main.h"

#include "http_plugin.h"

#include "E15_script_glue.h"

const char * g_appid = "RFFT";
E15_ServiceCmd console_cmd;

E15_Socket * g_sock = 0;
extern Depth_Notify_Params g_dnp;

E15_script_share g_script_share ;

E15_App::E15_App()
{
	m_server = 0;
	m_socket = 0;
	http_plugin = 0;
	http = 0;
}

void MainLog(E15_Log * log,int level,const char * fmt,va_list ap)
{
	log->PrintfV(level, fmt, ap);
}

Quote_Server * g_server = 0;

static struct option long_options[] =
{
   {"safe", required_argument, NULL, 0},
   {"user",  optional_argument,	NULL, 1},
   {"appid",  optional_argument,	NULL, 2},
   {"broker",optional_argument,	NULL, 3},
   {"http",optional_argument,	NULL, 4},
   {0, 0, 0, 0}
};


int E15_App::OnInit(int argc,char * argv[])
{
	console_cmd.sender.id = 0;
	console_cmd.receiver.id = 0;
	m_log.Init("E15_quote",100);
	E15_Debug::SetLog(&m_log, (void (*)(void * obj,int ,const char * ,va_list) )MainLog );

	m_socket = new E15_Socket;
	m_socket->Start();

	g_sock = m_socket;

	const char * user = 0;
	const char * group = "default";
	const char * broker = 0;

	int option_index = 0;

	do
	{
		int c = getopt_long(argc, argv, "", long_options, &option_index);
		if( c < 0 )
			break;

		if( c > 4 )
			continue;

		switch( c )
		{
		case 0:
			break;
		case 1:
			user = optarg;
			break;
		case 2:
			g_appid = optarg;
			break;
		case 3:
			broker = optarg;
			break;
		case 4:
		{
			http_plugin = new E15_HttpPlugin;
			http_plugin->Init("E15_http_embed.dll");
			http = http_plugin->CreateEmbed();
			http->Start(g_sock,"../ini/http.ini");
		}
			break;
		default:
			break;
		}
	}while(1);

	m_server = new Quote_Server;
	g_server = m_server;

	g_script_share.sock = (struct E15_socket_    **)m_socket->cObj;
	g_script_share.service = (struct E15_service_   **)m_server->cObj;

	RegisterPtr("script_share",&g_script_share);

	m_server->http = http;
	g_dnp.http = http;

	trade_triger = new E15_TradeTrigerHelper(m_server);
	trade = Create_E15_TradeModule();

	m_server->trade = trade;

	trade->Init(trade_triger, 1, "../ini/arbitrage.ini", broker);
	if( user )
	{
		E15_Debug::Printf(0,"user=%s\n",user);
		E15_Debug::Log(0,"user=%s\n",user);
	}
	else
	{
		E15_Debug::Printf(0,"未指定用户\n");
		E15_Debug::Log(0,"未指定用户\n");
	}
	trade->Start(user,group);
	m_server->Start(m_socket);

	return 1;
}


void E15_App::OnDestroy()
{
    //退出前把缓存数据全部写入文件
	trade->Stop();

	if( http )
		http->Stop();
    m_server->Stop();
    m_socket->Stop();

    delete trade;
    delete trade_triger;

    delete m_server;
    delete m_socket;
	delete http;
	delete http_plugin;

    E15_Debug::SetLog( 0 );
}

void PrintProduct(const char * cmd)
{
	console_cmd.cmd = QuoteServerMsg_PrintProduct;
	console_cmd.status = 1;
	g_server->SelfCall(0,&console_cmd,cmd,strlen(cmd));

}

void PrintInstrument(const char * cmd)
{
	console_cmd.cmd = QuoteServerMsg_PrintInstrument;
	console_cmd.status = 1;
	g_server->SelfCall(0,&console_cmd,cmd,strlen(cmd));

}

void PrintDepth(const char * cmd)
{
	console_cmd.cmd = QuoteServerMsg_PrintDepth;
	console_cmd.status = 1;
	g_server->SelfCall(0,&console_cmd,cmd,strlen(cmd));

}

void SwitchPrintDepth(const char * cmd)
{
	console_cmd.cmd = QuoteServerMsg_SwitchPrintDepth;
	console_cmd.status = 0;
	g_server->SelfCall(0,&console_cmd,cmd,strlen(cmd));

}

void PrintLatest(const char * cmd)
{
	console_cmd.cmd = QuoteServerMsg_QryFutLatestPrice;
	console_cmd.status = 0;
	g_server->SelfCall(0,&console_cmd,cmd,strlen(cmd));
}

void UpdateDominant(const char * cmd)
{
	console_cmd.cmd = QuoteServerMsg_UpdateDominant;
	g_server->SelfCall(0,&console_cmd,cmd,strlen(cmd));
}

void LoadHistory(const char * cmd)
{
	console_cmd.cmd = QuoteServerMsg_LoadHistory;
	g_server->SelfCall(0,&console_cmd,cmd,strlen(cmd));
}

int main(int argc,char * argv[])
{
	E15_App app;

	app.AddCmd("print_product","pp",PrintProduct,"显示当前产品信息");
	app.AddCmd("print_instrument","pi",PrintInstrument,"显示合约列表");
	app.AddCmd("print_depth","pd",PrintDepth,"显示/关闭指定合约当前行情信息");
	app.AddCmd("print_switch","ps",SwitchPrintDepth,"(打开/关闭)行情显示");
	app.AddCmd("print_latest","pl",PrintLatest,"显示所有合约最新价");
	app.AddCmd("update_dominant","ud",UpdateDominant,"显示所有合约最新价");
	app.AddCmd("load_history","ld",LoadHistory,"加载历史数据，用于最新行情");


	app.Run(argc,argv);
	return 0;
}
