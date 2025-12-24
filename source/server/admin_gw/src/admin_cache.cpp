#include "E15_debug.h"
#include "admin_server.h"


unsigned int g_dia_day = 0;

void TradeAdminServer::InitDB(E15_Service  * service)
{
	db_module = Create_E15_DB_Module();
	E15_Ini ini;
	ini.Read("../ini/db.ini");
	ini.SetSection("db_info");
	E15_DB_Module_InitInfo db_info ;

	const char * plugin_so = 0;
	const char * template_ini = 0;
	const char * addr = 0;
	long port;
	const char * user = 0;
	const char * pwd = 0;
	const char * dbname = 0;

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

		db_module->Init( &db_cb,&db_info);
	}while(0);

	db_cb.server = service;
	db_module->Start(addr, user, pwd, port);

	E15_DB_Module_ReqBase dbreq;
	memset(&dbreq,0,sizeof(dbreq));

	dbreq.templateid = 1; //初始化dia表
	db_module->Request(0,&dbreq,0,0,0);

	dbreq.templateid = 2; //初始化交易信号表
	db_module->Request(0,&dbreq,0,0,0);

	dbreq.templateid = 4; //初始化资金信息表
	db_module->Request(0,&dbreq,0,0,0);

	dbreq.templateid = 5; //初始化标记信息表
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

	E15_Debug::Printf(0,"数据最新日期：%u\n",g_dia_day);    
}