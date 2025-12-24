#include <getopt.h>
#include <stdlib.h>

#include "E15_socket.h"
#include "E15_ini.h"
#include "main.h"
#include "data_server.h"
#include "E15_system.h"

#include "http_plugin.h"

int g_force_realtime = 0;

E15_HttpEmbed * g_http = 0;
E15_Socket *    g_sock = 0;

E15_App::E15_App()
{
	m_server = 0;
	m_socket = 0;
	http_plugin = 0;
	http = 0;	
}

void MainLog(int level,const char * fmt,va_list ap)
{
    E15_Log * log = (E15_Log*)E15_Debug::GetLogObj();
    log->PrintfV(level, fmt, ap);
}

static struct option long_options[] =
{
	{"engine",  required_argument,NULL, 0},
	{"store", optional_argument, NULL, 1},
	{"thread",  optional_argument,NULL, 2},
	{"dia",  optional_argument,NULL, 3},
	{"force",  optional_argument,NULL, 4},
	{"http",  optional_argument,NULL, 5},
	{0, 0, 0, 0}
};


int E15_App::OnInit(int argc,char * argv[])
{
	m_log.Init("dia_server",100);
	E15_Debug::SetLogObj(&m_log);
	E15_Debug::SetLog( MainLog );

	m_socket = new E15_Socket;
	m_socket->Start();

	g_sock = m_socket;
	m_server = new Data_Server;
	g_server = m_server;

	int option_index = 0;
	int thread_cnt = 8;
	int store_flag = 1;
	const char * dia_ini = 0;
	const char * engine = "../ini/store_engine.ini";

	do
	{
		int c = getopt_long(argc, argv, "", long_options, &option_index);
		if( c < 0 )
			break;

		if( c >= (sizeof(long_options)/sizeof(option)) )
			continue;

		switch( c )
		{
		case 0:
			if( !optarg )
				break;
			engine = optarg;
			break;
		case 1:
			if( !optarg )
				break;
			store_flag = atoi(optarg);
			break;
		case 2:
			if( !optarg )
				break;
			thread_cnt = atoi(optarg);
			break;
		case 3:
			dia_ini = optarg;
			break;
		case 4:
			g_force_realtime = 1;
			break;
		case 5:
			http_plugin = new E15_HttpPlugin;
			http_plugin->Init("E15_http_embed.dll");
			http = http_plugin->CreateEmbed();
			g_http = http;
			http->Start(g_sock,"../ini/http.ini");
			break;
		default:
			break;
		}
	}while(1);

	m_server->Start(m_socket,engine,store_flag,thread_cnt,dia_ini);

	return 1;
}


void E15_App::OnDestroy()
{
	if( http )
		http->Stop();

    m_server->Stop();
    m_socket->Stop();

    delete m_server;
    delete m_socket;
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



