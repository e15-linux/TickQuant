#include <string.h>
#include <getopt.h>
#include "http_plugin.h"

#include "admin_gw.h"

E15_Service * l_server = 0;
E15_ServiceCmd   l_cmd ;
E15_HttpEmbed * g_http = 0;
E15_Socket * g_socket = 0;

TradeAdmin_Gw::TradeAdmin_Gw()
{
	// TODO 自动生成的构造函数存根
	server = 0;
	m_socket = 0;
}

TradeAdmin_Gw::~TradeAdmin_Gw()
{
	// TODO 自动生成的析构函数存根
}

static struct option long_options[] =
{
   {"http",optional_argument,	NULL, 0},
   {0, 0, 0, 0}
};


int TradeAdmin_Gw::OnInit(int argc,char * argv[])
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
			g_http = http;
			break;
		default:
			break;
		}
	}while(1);

	m_socket = new E15_Socket;
	m_socket->Start();
	g_socket = m_socket;
	if( http )
		http->Start(g_socket,"../ini/http.ini");

	server = new TradeAdminServer();
	server->Start(m_socket,"../ini/server.ini");

	l_server = server;
	return 1;//配置成功，0 失败
}

void TradeAdmin_Gw::OnDestroy()
{
	if( http )
		http->Stop();

	if (server)
		server->Stop();

	if (m_socket)
		m_socket->Stop();

	delete server ;       //释放内存
	server = 0;
	
	delete http;
	delete http_plugin;	

	delete m_socket;
	m_socket = 0;
}


void PrintfServer(const char * cmd)
{
	l_cmd.cmd = 1;
	l_server->SelfCall(0, &l_cmd, 0);
}

void RemoveServer(const char * cmd)
{
	l_cmd.cmd = 2;
	l_server->SelfCall(0, &l_cmd, cmd, strlen(cmd));
}
