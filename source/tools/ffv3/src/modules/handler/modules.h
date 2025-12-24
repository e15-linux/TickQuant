#ifndef __Modules_H
#define __Modules_H

#include "E15_console.h"
#include "E15_ini.h"
#include "dia_base.h"
#include "E15_trade.h"
#include "dia_draw.h"
#include "E15_strategy.h"
#include "E15_dispatch.h"

#include "E15_pool.h"

#include "E15_strategy_module.h"

#include "callback_obj.h"

class DiaConfig_Item : public E15_QueueItem
{
public:
	struct dia_class_info * info;
	struct dia_class_info * parent;
	E15_String name;
	long param;
};


class StrategyDB_Info;

struct E15_StockModuleBundle
{
	E15_Queue				*objs; //用于管理生成(与合约一一对应）的对象资源，
	E15_InstrumentCache		*cache;	//合约管理
	//策略所需要的图表数据定义
	DiaTypeMap				dia_conf;
	DiaTypeMap 				*driver;
//图表加工	
	DiaModule 				*dia;			//技术数据处理模块
	DiaTriger				**dia_triger;	//
	int is_dia_modify;
//图表绘制
	DiaGroupInfo 			*GrpInfo;
	DrawDiaModule * 		draw;
	DrawDiaCallback * 		draw_callback;
//策略执行	
	E15_StrategyPluginObj   *plugin;
	E15_StrategyModule 		*strategy;	//策略执行模块
	E15_StrategyTriger		*order;

//主处理部分，包括数据加载，
	E15_Dispatch			* dispatch;
	E15_DispatchHandler		* handler;
//界面处理接口，K线绘制等
	E15_Dispatch 			* ui_loop ;
	E15_Queue				* ui_draw;

//测试数据配置
	E15_Ini ini;
	struct
	{
		E15_String 			depth;
		E15_String 			strategy;
	}path;
	struct
	{
		E15_String			ins;
		E15_Value			dia;
		E15_String			dia_json;
		unsigned int 		day_begin;
		unsigned int 		day_end;
		long		speed;
		int         state; //0：停止，1：测试中,2暂停
		E15_Queue * dia_data;
		E15_Queue * dia_tag;
		E15_Queue * pos;
		E15_Pool  * pos_res;
		E15_Tree    ins_list;
	}backtest;
	StrategyPluginCreateInfo  plugin_info;
	E15_Tree        script_map;
	StrategyDB_Info * db_info;
};

#include "script_support.h"

class ScriptSupportItemTi : public E15_TreeItem
{
public:
	ScriptSupportItem * script;
public:
	ScriptSupportItemTi()
	{
		script = new ScriptSupportItem;
	}
	~ScriptSupportItemTi()
	{
		delete script;
	}
};

void do_Modules_Init(E15_StockModuleBundle * modules);
void do_Modules_Start1(E15_StockModuleBundle * modules);
void do_Modules_Stop(E15_StockModuleBundle * modules);
void do_Modules_UnInit(E15_StockModuleBundle * modules);

extern E15_StockModuleBundle g_modules;

#endif
