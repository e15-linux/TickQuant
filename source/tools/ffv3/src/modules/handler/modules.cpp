#include <string.h>
#include <stdarg.h>

#include "E15_value.h"
#include "E15_file.h"
#include "E15_debug.h"

#include "modules.h"

#include "data_triger.h"
#include "draw_callback.h"
#include "strategy_inf.h"

#include "modules_handler.h"
#include "callback_obj.h"

#include "strategy_db.h"

E15_StockModuleBundle g_modules;

//,void * p_obj,int dense

void Init_Dia_Config();

E15_Object * create_pos_item(void * p);


E15_TreeItem * Create_Script_Api_Item()
{
	return new ScriptSupportItemTi;
}

void do_Modules_Init(E15_StockModuleBundle * modules)
{
	//modules->handler = new
	modules->ini.Read("../ini/backtest.ini");
//	ini.SetSection(0); //default root
	modules->path.depth = modules->ini.ReadString("depth","");
	modules->path.strategy = modules->ini.ReadString("strategy","");

	modules->backtest.ins = modules->ini.ReadString("ins","");
	modules->backtest.day_begin = 0;
	modules->backtest.day_end = 0;
	modules->backtest.state = 0;
	modules->backtest.dia_data = new E15_Queue(0,0);
	modules->backtest.dia_tag = new E15_Queue(0,0);
	modules->cache = 0;//Create_E15_InstrumentCache();
	modules->backtest.pos_res = new E15_Pool(create_pos_item);
	modules->backtest.pos = new E15_Queue(1,0);

	modules->ini.Read("day_start",modules->backtest.day_begin);
	modules->ini.Read("day_end",modules->backtest.day_end);

	modules->backtest.speed = -1;
	modules->ini.Read("speed",modules->backtest.speed);

	E15_FileApi::Load("../ini/dia.json",&modules->backtest.dia_json);
	modules->backtest.dia.Json_decode(modules->backtest.dia_json.c_str(),modules->backtest.dia_json.Length());

	Init_Dia_Config();

	modules->ui_draw = new E15_Queue(1,0);
	modules->ui_loop = new E15_Dispatch;
	modules->dispatch = new E15_Dispatch;

	modules->handler = new AppModulesHandler(modules);
	modules->dispatch->Start( modules->handler, "BacktestHandler");

	modules->plugin = 0;
	modules->strategy = 0;
	modules->order = 0;
	modules->objs = new E15_Queue(1,0);

	modules->draw = CreateDrawDiaModule();
	modules->draw_callback = new DrawCallbackHelper();
	modules->draw->Init(modules->draw_callback, "../ini/draw.ini", 1);
	modules->GrpInfo = 0;

	modules->dia = 0;//CreateDiaModule();

	modules->dia_triger = (DiaTriger**)new DiagramDataTriger*[4];
	for( int i=0; i< 4; i++)
	{
		modules->dia_triger[i] = new DiagramDataTriger(i);
	}

	ScriptSupportItemTi * si = (ScriptSupportItemTi *)modules->script_map.GetItem(0,"lua",Create_Script_Api_Item);
	si->script->Init("E15_glue.lua.dll",0);

	si = (ScriptSupportItemTi *)modules->script_map.GetItem(0,"py",Create_Script_Api_Item);
	si->script->Init("E15_glue.python.dll",0);

	modules->db_info = new StrategyDB_Info;

	modules->db_info->Init("E15_db_sqlite.dll","../run_data/strategy.db",0,"","");
}

void do_Modules_Start1(E15_StockModuleBundle * modules)
{
	modules->draw->Start();
}


void do_Modules_Stop(E15_StockModuleBundle * modules)
{
	if( modules->dia )
		modules->dia->Stop();
	if( modules->strategy )
		modules->strategy->Stop(modules->plugin);

	modules->draw->Stop();
	modules->dispatch->Stop();
	modules->ui_loop->Stop();
}

void do_Modules_UnInit(E15_StockModuleBundle * modules)
{
	delete modules->dia;
	modules->dia = 0;
	for( int i=0; i< 4; i++)
	{
		delete modules->dia_triger[i];
	}

    E15_Debug::SetPrint(0);
    E15_Debug::SetPrintObj(0);

	delete modules->backtest.dia_data;
	delete modules->backtest.dia_tag;
	delete modules->draw;
	delete modules->draw_callback;

	delete modules->objs;
//	delete modules->cache;

	delete modules->handler;
	delete modules->dispatch;

	delete modules->ui_loop;
	delete modules->ui_draw;
	delete modules->order;
	delete modules->strategy;
	modules->ui_loop = 0;

	delete modules->backtest.pos_res;
	delete modules->backtest.pos;

	delete modules->db_info;

}

