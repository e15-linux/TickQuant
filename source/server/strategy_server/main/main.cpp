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
#include "dia_inf.h"
#include "strategy_triger.h"

#include "strategy_server.h"
#include "stock_msg.h"

#include "http_plugin.h"
#include "E15_script_glue.h"

E15_Service * g_server = 0;
E15_Socket * g_sock = 0;
E15_HttpEmbed * g_http = 0;
E15_StockModuleBundle * g_module = 0;

E15_script_share g_script_share ;

E15_App::E15_App()
{
	m_server = 0;
	m_socket = 0;
	http_plugin = 0;
	http = 0;
}

unsigned int zip_history_flag = 0xffffffff;

void MainLog(int level,const char * fmt,va_list ap)
{
    E15_Log * log = (E15_Log*)E15_Debug::GetLogObj();
    log->PrintfV(level, fmt, ap);
}

static struct option long_options[] =
{
   {"strategy",  optional_argument,	NULL, 0},
   {"thread",  optional_argument,	NULL, 1},
   {"dia", optional_argument,	NULL, 2},
   {"test", optional_argument,	NULL, 3},
   {"http", optional_argument,	NULL, 4},
   {0, 0, 0, 0}
};

int E15_App::OnInit(int argc,char * argv[])
{
	g_module = &bundle;
	m_log.Init("E15_strategy",100);
	E15_Debug::SetLogObj(&m_log);
	E15_Debug::SetLog( MainLog );

	m_inf.Read("../ini/interface.ini");

	m_inf.SetSection("role");
	int option_index = 0;
	do
	{
		int c = getopt_long(argc, argv, "", long_options, &option_index);
		if( c < 0 )
			break;

		switch( c )
		{
		case 0:
			if( optarg )
				bundle.strategy_id = atol(optarg);
			break;
		case 1:
		{
			if( !optarg )
				break;
			bundle.handler_cnt = atoi( optarg );
		}
		break;
		case 2:
			bundle.dia_ini = optarg;
			break;
		case 3:
			//表示回测模式，需要逐一回调
			zip_history_flag = 0;
			break;
		case 4:
			http_plugin = new E15_HttpPlugin;
			http_plugin->Init("E15_http_embed.dll");
			http = http_plugin->CreateEmbed();
			g_http = http;
			g_http->Start(g_sock,"../ini/http.ini");
			break;			
		default:
			break;
		}
	}while(1);

	if( !bundle.strategy_id )
	{
		E15_Debug::Printf(0,"未指定策略ID\n");
		return 0;
	}
	bundle.log = new E15_Log;
	
	bundle.log->MainDir("%s/strategy/%u/",E15_ConsoleApp::GetDefaultLogDir(), bundle.strategy_id);
	bundle.log->Init("strategy", 100);

	m_socket = new E15_Socket;
	m_socket->Start();

	m_server = new E15_StrategyServer(&m_inf);
	g_server = m_server;
	m_server->m_modules = &bundle;
	m_server->strategy_id = bundle.strategy_id;

	g_script_share.sock = (struct E15_socket_    **)m_socket->cObj;
	g_script_share.service = (struct E15_service_   **)m_server->cObj;
	RegisterPtr("script_share",&g_script_share);


	E15_String plugin_path;

	plugin_path.Sprintf("../strategy/%d/",bundle.strategy_id);

	bundle.order = new E15_StrategyOrderHelper(m_server);
	bundle.strategy = Create_E15_StrategyModule(  );
	bundle.strategy->Init(bundle.handler_cnt, bundle.strategy_id, plugin_path.c_str() );

	m_server->Start(m_socket,"../ini/server.ini");

	return 1;
}


void E15_App::OnDestroy()
{
    //退出前把缓存数据全部写入文件
	if( http )
		http->Stop();	
	if( m_server )
		m_server->Stop();
	if( bundle.dia )
		bundle.dia->Stop();
	if( bundle.strategy )
		bundle.strategy->Stop(bundle.plugin);


	if( m_socket )
		m_socket->Stop();

    delete bundle.strategy;
    delete bundle.order;
    delete bundle.dia;
    delete bundle.dia_triger;

    delete m_server;
    delete m_socket;
	delete http;
	delete http_plugin;
    E15_Debug::SetLog( 0 );
}

void TradeInfo(const char * cmd)
{
	E15_ServiceCmd msg;
	msg.cmd = StrategyServerMsg_List;
	g_server->SelfCall(0,&msg,cmd,strlen(cmd));
}

void CloseTrade(const char * cmd)
{
	E15_ServiceCmd msg;
	msg.cmd = StrategyServerMsg_UserClose;

	g_server->SelfCall(0,&msg,cmd,strlen(cmd));
}

void CloseRange(const char * cmd)
{
	E15_StringArray sa;
	sa.Split(cmd, ':', 1);

	if( sa.Size() != 2 )
	{
		E15_Debug::Printf(0, "请输入正确的仓位范围 close_range(cr) 开始序号:结束序号\n");
		return ;
	}
	int start = sa.At(0)->ToInt();
	int end = sa.At(1)->ToInt();

	if( start < 0 )
		start = 0;

	if( end < start )
		end = start;

	E15_ServiceCmd msg;
	msg.cmd = StrategyServerMsg_UserCloseRange;
	msg.receiver.h = end;
	msg.receiver.l = start;

	g_server->SelfCall(0,&msg,(const char *)0,0);
}


void add_mode(const char * cmd)
{
	E15_ServiceCmd msg;
	msg.cmd = StrategyServerMsg_SetOverweight;
	msg.status = atoi(cmd);
	g_server->SelfCall(0,&msg,(const char *)0,0);
}

void DropInctrument(const char * cmd)
{
	E15_ServiceCmd msg;
	msg.cmd = StrategyServerMsg_StrategyDrop;
	g_server->SelfCall(0,&msg,cmd,strlen(cmd));
}

void set_plugin(const char * cmd)
{
	E15_ServiceCmd msg;
	msg.cmd = StrategyServerMsg_SetPlugin;
	g_server->SelfCall(0,&msg,cmd,strlen(cmd));
}

void print_product(const char * cmd)
{
	E15_ServiceCmd msg;
	msg.cmd = StrategyServerMsg_PrintProduct;
	g_server->SelfCall(0,&msg,(const char *)0,0);
}

void set_filter(const char * cmd)
{
	E15_ServiceCmd msg;
	msg.cmd = StrategyServerMsg_FilterChange;
	msg.status = atoi(cmd);
	g_server->SelfCall(0,&msg,(const char *)0,0);
}

void ReOpen(const char * cmd)
{
	E15_ServiceCmd msg;
	msg.cmd = StrategyServerMsg_ReOpen;

	msg.status = atoi(cmd);
	g_server->SelfCall(0,&msg,(const char *)0,0);
}

void ReOpenAll(const char * cmd)
{
	E15_ServiceCmd msg;
	msg.cmd = StrategyServerMsg_BatchReOrder;
	msg.status = 1;
	g_server->SelfCall(0,&msg,(const char *)0,0);
}

void ReOpenProduct(const char * cmd)
{
	E15_ServiceCmd msg;
	msg.cmd = StrategyServerMsg_BatchReOrder;
	msg.status = 2;

	g_server->SelfCall(0,&msg,cmd,strlen(cmd));
}

void ReOpenInstrument(const char * cmd)
{
	E15_ServiceCmd msg;
	msg.cmd = StrategyServerMsg_BatchReOrder;
	msg.status = 3;

	g_server->SelfCall(0,&msg,cmd,strlen(cmd));
}

void UpdateDominant(const char * cmd)
{
	E15_ServiceCmd msg;
	msg.cmd = StrategyServerMsg_UpdateDominant;

	g_server->SelfCall(0,&msg,cmd,strlen(cmd));
}


int main(int argc,char * argv[])
{
	E15_App app;
	app.AddCmd("list_open","lo",TradeInfo,"当前开仓状态查询 list_open(lo) ");
	app.AddCmd("close","c",CloseTrade,"平仓 close(c) <序号列表，逗号分割>");
	app.AddCmd("close_range","cr",CloseRange,"平指定范围内的仓位 close_range(cr) <开始序号：结束序号>");
	app.AddCmd("reopen","ro",ReOpen,"补仓措施，在某些交易服务器未成功开仓情况下重新开仓 reopen(ro) <仓位序号>");
	app.AddCmd("drop","drop",DropInctrument,"drop <instrument_id>手动清理过期的合约,避免占用内存");
	app.AddCmd("set_plugin","sp",set_plugin,"set_plugin 向插件传递命令");
	app.AddCmd("print_product","pp",print_product,"显示当前产品信息(主力/次主力)");
	app.AddCmd("reopen_all","roa",ReOpenAll,"补仓所有仓位，在某些交易服务器未成功开仓情况下重新开仓 reopen_all(roa)");
	app.AddCmd("reopen_product","rop",ReOpenProduct,"补仓指定品种，在某些交易服务器未成功开仓情况下重新开仓 reopen_batch(rop) <product_list>");
	app.AddCmd("reopen_ins","rop",ReOpenInstrument,"补仓指定合约，在某些交易服务器未成功开仓情况下重新开仓 reopen_ins(rop) <product_list>");
//	app.AddCmd("admin_gw","agw",ReOpenInstrument,"强制连接管理网关(避免因为之前配置错误而不能自动重联的问题)");
	app.AddCmd("update_dominant","ud",UpdateDominant,"重新计算主力(当前主力不正确？)");

	app.Run(argc,argv);
	return 0;
}
