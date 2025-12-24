#include <getopt.h>

#include "E15_socket.h"
#include "main.h"
#include "client_mgr.h"

#include "http_plugin.h"

unsigned int g_dia_day = 0;

E15_Socket * g_socket = 0;

E15_App::E15_App()
{
	m_server = 0;
	m_socket = 0;
}

void MainLog(int level,const char * fmt,va_list ap)
{
    E15_Log * log = (E15_Log*)E15_Debug::GetLogObj();
    log->PrintfV(level, fmt, ap);
}

static struct option long_options[] =
{
   {"http",optional_argument,	NULL, 0},
   {0, 0, 0, 0}
};


int E15_App::OnInit(int argc,char * argv[])
{
	http_plugin = 0;
	http = 0;
	int option_index = 0;
	do
	{
		int c = getopt_long(argc, argv, "", long_options, &option_index);
		if( c < 0 )
			break;

		switch( c )
		{
		case 0:
			http_plugin = new E15_HttpPlugin;
			http_plugin->Init("E15_http_embed.dll");
			http = http_plugin->CreateEmbed();
			break;
		default:
			break;
		}
	}while(1);

	m_log.Init("client_mgr",100);
	E15_Debug::SetLogObj(&m_log);
	E15_Debug::SetLog( MainLog );

	db_module = Create_E15_DB_Module();
	E15_Ini ini;
	ini.Read("../ini/db.ini");
	ini.SetSection("db_info");
	E15_DB_Module_InitInfo db_info ;

	const char * plugin_so ;
	const char * template_ini;
	const char * addr;
	long port;
	const char * user;
	const char * pwd;
	const char * dbname;

	int max_conn;
	do
	{
		/* code */
		db_info.db_plugin = ini.ReadString("plugin", 0);
		if( !db_info.db_plugin )
			break;
		addr = ini.ReadString("url", 0);
		if( !addr )
			break;
		port = 0;
		ini.Read("port",port);

		db_info.template_ini = ini.ReadString("template", 0);
		user = ini.ReadString("user", 0);
		pwd = ini.ReadString("passwd", 0);
		db_info.dbname = ini.ReadString("database", 0);

		db_info.max_connect = 5;

		ini.Read("max_conn",db_info.max_connect);
		db_info.charset = ini.ReadString("charset",0);

		if( db_info.max_connect < 1 )
			db_info.max_connect = 1;
		if( db_info.max_connect > 256 )
			db_info.max_connect = 256;

		db_info.module_name = "dia_history";

		db_module->Init( &m_cb,&db_info);
	}while(0);


	m_socket = new E15_Socket;
	m_socket->Start();
	g_socket = m_socket;

	if( http )
		http->Start(g_socket,"../ini/http.ini");

	m_server = new Client_Mgr(db_module);
	g_server = m_server;
	m_server->http = http;

	m_cb.server = m_server;
	db_module->Start(addr, user, pwd, port);

	E15_DB_Module_ReqBase dbreq;
	memset(&dbreq,0,sizeof(dbreq));

	dbreq.templateid = 1; //初始化dia表
	db_module->Request(0,&dbreq,0,0,0);

	dbreq.templateid = 2; //初始化交易信号表
	db_module->Request(0,&dbreq,0,0,0);

	dbreq.templateid = 4; //初始化资金信息表
	db_module->Request(0,&dbreq,0,0,0);

	//获取最新数据日期
	E15_Value rows;
	E15_DB_Module_Datas dbdata;
	dbdata.fields = 0;
	dbdata.params = 0;
	dbdata.records = &rows;
	dbreq.templateid = 3; //初始化交易信号表
	db_module->Request(0,&dbreq,0,0,&dbdata);

	E15_Value *v = rows.At(0,0);
	if( v )
	{
		g_dia_day = v->At(0,0)->GetLong();
	}

	E15_Debug::Printf(0,"数据最新日期：%lu\n",g_dia_day);

	m_server->Start(m_socket,"../ini/server.ini");

	return 1;
}


void E15_App::OnDestroy()
{
	if( http )
		http->Stop();	
    m_server->Stop();
	db_module->Stop();
    m_socket->Stop();

    delete m_server;
    delete m_socket;

	delete db_module;
	delete http;
	delete http_plugin;
    E15_Debug::SetLog( 0 );
}


int main(int argc,char * argv[])
{
	E15_App app;

	app.Run(argc,argv);
	return 0;
}



