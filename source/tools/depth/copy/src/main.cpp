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


E15_Server * g_server;

int fix_depth = 0; //是否转换元数据中的成交额与均价的标志
int force_re_zip = 0;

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
   {"fix", optional_argument, NULL, 0},
   {"rezip", optional_argument, NULL, 1},
   {0, 0, 0, 0}
};

int E15_App::OnInit(int argc,char * argv[])
{
	int option_index = 0;

	do
	{
		int c = getopt_long(argc, argv, "", long_options, &option_index);
		if( c < 0 )
			break;
		switch( c )
		{
		case 0:
			fix_depth = 1;
			break;
		case 1:
			force_re_zip = 1;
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

	m_server = new Depth_Copy();
	m_server->Start(m_socket,"../ini/server.ini");

	E15_Debug::Printf(0, "fix_depth = %d\n",fix_depth);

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
	//g_server->Notify(0,0,&cmd,"",0,1);
	g_server->SelfCall(0, &cmd, (E15_Object * )0, 0);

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

	E15_ServerCmd cmd ;;
	cmd.cmd = DepthLoaderMsg_SetRange;
	cmd.receiver.l  = start_day;
	cmd.receiver.h  = end_day;

	g_server->SelfCall(0, &cmd, (E15_Object * )0, 0);
//	g_server->Notify(0,0,&cmd,"",0,1);
}

void push_tick(const char * data)
{
	E15_StringArray sa;

	E15_ServerCmd cmd ;
	sa.Split(data,',',1);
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

	cmd.cmd = DepthLoaderMsg_AddInsTask;

	//g_server->Notify(0,0,&cmd,id_list,sa.At(0)->Length(),1);
	g_server->SelfCall(0, &cmd, id_list, sa.At(0)->Length());
}

void push_product(const char * data)
{
	E15_StringArray sa;

	E15_ServerCmd cmd ;
	sa.Split(data,' ',1);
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

	cmd.cmd = DepthLoaderMsg_AddProductTask;
	//g_server->Notify(0,0,&cmd,id_list,sa.At(0)->Length(),1);
	g_server->SelfCall(0, &cmd, id_list, sa.At(0)->Length());
	//g_server->SelfCall(0, &cmd, (E15_Object * )0, 0);
}

void push_dominant(const char * data)
{
	E15_StringArray sa;

	E15_ServerCmd cmd ;
	sa.Split(data,' ',1);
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

	cmd.cmd = DepthLoaderMsg_AddProductDominant;
	//g_server->Notify(0,0,&cmd,id_list,sa.At(0)->Length(),1);
	g_server->SelfCall(0, &cmd, id_list, sa.At(0)->Length());
	//g_server->SelfCall(0, &cmd, (E15_Object * )0, 0);
}

void push_all(const char * data)
{
	E15_StringArray sa;

	E15_ServerCmd cmd ;
	sa.Split(data,' ',1);

	if( sa.Size() > 1 )
	{
		cmd.receiver.l = sa.At(1)->ToInt();
		cmd.receiver.h = sa.At(2)->ToInt();

		if( cmd.receiver.h < cmd.receiver.l )
			return ;

		cmd.status = 1;
	}

	cmd.cmd = DepthLoaderMsg_AddTaskAll;

	//g_server->Notify(0,0,&cmd,0,0,1);
	//g_server->SelfCall(0, &cmd, id_list, sa.At(0)->Length());
	g_server->SelfCall(0, &cmd, (E15_Object * )0, 0);
}

void set_parallelism(const char * data)
{
	E15_ServerCmd cmd ;
	cmd.cmd = DepthLoaderMsg_SetParallelism;
	cmd.status = atol(data);
	//g_server->Notify(0,0,&cmd,"",0,1);
	//g_server->SelfCall(0, &cmd, id_list, sa.At(0)->Length());
	g_server->SelfCall(0, &cmd, (E15_Object * )0, 0);
}

void update_dominant(const char * data)
{
	E15_ServerCmd cmd ;
	cmd.cmd = DepthLoaderMsg_UpdateDominant;
	cmd.status = atol(data);
	g_server->SelfCall(0, &cmd, (E15_Object * )0, 0);
}

int main(int argc,char * argv[])
{
	E15_App app;

	app.AddCmd("set_speed","ss",set_speed,"设置行情速度(tick/秒)  ss <speed>");
	app.AddCmd("set_range","sr",set_range,"设置行情时间范围(tick/秒)  sr <start_date end_date>");
	app.AddCmd("push_tick","pt",push_tick,"加载指定合约的tick数据 pt  id_list <start_date end_date >");
	app.AddCmd("push_product","pp",push_product,"加载指定产品的tick数据 pp  pid_list <start_date end_date >");
	app.AddCmd("push_dominant" , "pd",push_dominant,"加载指定产品的主连tick数据 pp  pid_list <start_date end_date >");
	app.AddCmd("push_all" , "pa",push_all,"加载所有合约的tick数据 pa   <start_date end_date >");
	app.AddCmd("update_dominant" , "ud",update_dominant,"更新主力合约信息");
	app.AddCmd("set_parallelism" , "sp",set_parallelism,"设置并行处理合约的数量,0全并行,其他,并行数量");
	

	app.Run(argc,argv);
	return 0;
}




