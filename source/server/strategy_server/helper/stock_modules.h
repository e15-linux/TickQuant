#ifndef __Modules_H
#define __Modules_H

#include "E15_strategy_module.h"
#include "E15_trade.h"
#include "E15_console.h"

class HistoryModule;

class E15_TradeModule;
class E15_Log;
class E15_ConsoleApp;
class E15_Service;

class E15_StockModuleBundle
{
public:
	E15_ConsoleApp * 		app;
	E15_Service 			*server;//与策率服务器，管理服务器，行情服务器交互

	E15_Queue				*objs; //用于管理生成(与合约一一对应）的对象资源，
	E15_InstrumentCache		*cache;	//合约管理
	HistoryModule			*history; //历史行情(tick/1 min bar)加载模块

	//数据处理
	DiaModule 				*dia;		//技术数据处理模块
	DiaTriger				*dia_triger;
	const char 				*dia_ini;

	//策略
	unsigned int 			strategy_id;
	DiaTypeMap			    *driver;	//策略需要的数据类型
	E15_StrategyModule 		*strategy;	//策略执行模块

	//主要信息
	unsigned int 			trading_day;
	int 					print_flag;


	E15_StrategyTriger		*order;		//策略信号响应,下单/显示
	//交易

	E15_StrategyPluginObj   * plugin;	//策略的插件
	E15_Log					* log;		//策略日志，多用户情况下，每用户写自己的日志，方便查日志
	E15_Value				strategy_info_v;	//策略描述和级别信息，方便开仓管理
	E15_String				strategy_info_s;
	StrategyPluginCreateInfo  plugin_info;

	int handler_cnt ;

	DiaTypeMap 				*dia_types; //自身图表或者图表服务器的数据

public:
	E15_StockModuleBundle()
	{
		objs = new E15_Queue(0,0);
		cache = Create_E15_InstrumentCache();
		driver = 0;

		plugin = 0;
		history = 0;
		dia = 0;
		dia_triger = 0;

		strategy = 0;
		order = 0;
		log = 0;

		handler_cnt = 4;
		strategy_id = 0;

		dia_ini = 0;
		dia_types = new DiaTypeMap;
		plugin_info.NotifyJson = 0;
		plugin_info.script_glue_by_suffix = 0;
		plugin_info.strategy_info = &strategy_info_v;
		plugin_info.triger = order;
		plugin_info.CreateDB = 0;
		plugin_info.ReleaseDB = 0;

	}
	~E15_StockModuleBundle()
	{
		delete objs;
		delete cache;
		delete log;
		delete dia_types;
	}
};

extern E15_StockModuleBundle * g_module;

#endif
