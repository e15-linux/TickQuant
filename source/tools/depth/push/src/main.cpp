#include "main.h"

#include <stdio.h>
#include <unistd.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <getopt.h>

#include "task.h"

#include "E15_system.h"

#include "E15_console.h"
#include "E15_debug.h"
#include "E15_log.h"
#include "E15_string_array.h"


int Max_Load_Threads = 8;
int Load_Threads_Mask = 0x7;

E15_Server * g_server;

E15_App::E15_App()
{
	m_socket = 0;

	m_server = 0;
}


void MainLog(int level,const char * fmt,va_list ap)
{
	E15_Log * log = (E15_Log*)E15_Debug::GetLogObj();
	log->PrintfV(level, fmt, ap);
}

static struct option long_options[] =
{
   {"threads", optional_argument,	NULL, 0},//图表的配置类型
   {0, 0, 0, 0}
};

int E15_App::OnInit(int argc,char * argv[])
{
	int i = 0;
	int option_index = 0;
	int real_cnt = 1;
	do
	{
		int c = getopt_long(argc, argv, "", long_options, &option_index);
		if( c < 0 )
			break;

		switch( c )
		{
		case 0:
			if( !optarg)
				break;
			Max_Load_Threads = atoi(optarg);
			if( Max_Load_Threads < 1 )
				Max_Load_Threads = 1;
			if( Max_Load_Threads > 32 )
				Max_Load_Threads = 32;

			for( i=0; i < 6; i++)
			{
				real_cnt = 1 << i;
				if( real_cnt > Max_Load_Threads )
					break;
			} 
		
			Load_Threads_Mask = real_cnt -1;
			break;
		default:
			break;
		}
	}while(1);

	m_log.Init("ctp_trader",100);
	E15_Debug::SetLogObj(&m_log);
	E15_Debug::SetLog( MainLog );

	m_socket = new E15_Socket;
	m_socket->Start();


	m_server = new Push_Server();
	m_server->Start(m_socket,"../ini/server.ini");

	g_server = m_server;
	return 1;
}


void E15_App::OnDestroy()
{
	if( m_server )
		m_server->Stop();
	if (m_socket)
		m_socket->Stop();

	delete m_server;
  delete m_socket;

	E15_Debug::SetLog( 0 );
}


void set_speed(const char * data)
{
	E15_ServerCmd cmd ;
	cmd.cmd = DepthLoaderMsg_SetSpeed;
	cmd.status = atol(data);
	g_server->SelfCall(0,&cmd,"",0);

}

void set_range(const char * data)
{
	E15_StringArray sa;

	sa.Split(data,' ',1);
	if( sa.Size() < 2 )
		return ;

	unsigned int start_day = sa.At(0)->ToInt();
	unsigned int end_day = sa.At(1)->ToInt();

	if( end_day < start_day )
		return ;

	E15_ServerCmd cmd ;
	cmd.cmd = DepthLoaderMsg_SetRange;
	cmd.receiver.l  = start_day;
	cmd.receiver.h  = end_day;

	g_server->SelfCall(0,&cmd,"",0);
}

void do_push_tick(const char * data,int is_csv)
{
	E15_StringArray sa;

	E15_ServerCmd cmd ;
	sa.Split(data,';',1);
	if( sa.Size() == 0 )
		return ;

	if( sa.Size() > 2 )
	{
		cmd.receiver.l = sa.At(1)->ToInt();
		cmd.receiver.h = sa.At(2)->ToInt();

		if( cmd.receiver.h < cmd.receiver.l )
			return ;

		cmd.status = 1;
	}

	const char * id_list = sa.At(0)->c_str();

	cmd.cmd = DepthLoaderMsg_AddTask;
	cmd.encryptType = is_csv;

	g_server->SelfCall(0,&cmd,id_list,sa.At(0)->Length());
}


void push_tick(const char * data)
{
	do_push_tick(data,0);
}

void tick_csv(const char * data)
{
	do_push_tick(data,1);
}

void push_all(const char * data)
{
	E15_StringArray sa;

	E15_ServerCmd cmd ;
	sa.Split(data,';',1);

	if( sa.Size() > 1 )
	{
		cmd.receiver.l = sa.At(1)->ToInt();
		cmd.receiver.h = sa.At(2)->ToInt();

		if( cmd.receiver.h < cmd.receiver.l )
			return ;

		cmd.status = 1;
	}

	cmd.cmd = DepthLoaderMsg_AddTaskAll;

	g_server->SelfCall(0,&cmd,(E15_Object *)0,0);
}


void push_main(const char * data)
{
	E15_StringArray sa;

	E15_ServerCmd cmd ;
	sa.Split(data,';',1);

	if( sa.Size() > 1 )
	{
		cmd.receiver.l = sa.At(1)->ToInt();
		cmd.receiver.h = sa.At(2)->ToInt();

		if( cmd.receiver.h < cmd.receiver.l )
			return ;

		cmd.status = 1;
	}

	cmd.cmd = DepthLoaderMsg_AddTaskMain;

	g_server->SelfCall(0,&cmd,(E15_Object *)0,0);
}

void push_main2(const char * data)
{
	E15_StringArray sa;

	E15_ServerCmd cmd ;
	sa.Split(data,';',1);

	if( sa.Size() > 1 )
	{
		cmd.receiver.l = sa.At(1)->ToInt();
		cmd.receiver.h = sa.At(2)->ToInt();

		if( cmd.receiver.h < cmd.receiver.l )
			return ;

		cmd.status = 1;
	}

	cmd.cmd = DepthLoaderMsg_AddTaskMain2;

	g_server->SelfCall(0,&cmd,(E15_Object *)0,0);
}

void print_instrument(const char * data)
{
	E15_ServerCmd cmd ;
	cmd.cmd = DepthLoaderMsg_PrintInstrument;

	g_server->SelfCall(0,&cmd,data,strlen(data));
}


int main(int argc,char * argv[])
{
	E15_App app;

	app.AddCmd("set_speed","ss",set_speed,"设置行情速度(tick/秒)  ss <speed>");
	app.AddCmd("set_range","sr",set_range,"设置行情时间范围(起止日期)  sr <start_date end_date>");
	app.AddCmd("push_tick","pt",push_tick,"加载指定合约的tick数据 pt  id_list <start_date end_date >");
	app.AddCmd("push_all" , "pa",push_all,"加载所有合约的tick数据 pa   <start_date end_date >");
	app.AddCmd("push_main" , "pm",push_main,"加载所有主力合约的tick数据 pm   <start_date end_date >");
	app.AddCmd("push_main2" , "pm2",push_main2,"加载所有主力和次主力合约的tick数据 pm2   <start_date end_date >");

	app.AddCmd("info_ins" , "ii",print_instrument,"显示合约信息  <filter date>");

	app.AddCmd("csv","csv",tick_csv,"加载指定合约的tick数据并写入csv文件 csv  id_list <start_date end_date >");

	app.Run(argc,argv);
	return 0;
}




