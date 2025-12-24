#ifndef __Modules_H
#define __Modules_H

#include "E15_strategy_module.h"
#include "E15_trade.h"
#include "E15_console.h"
#include "E15_service.h"
class HistoryModule;


class E15_StockModuleBundle
{
public:
	E15_ConsoleApp * 		app;
	E15_Service 				*server;//与策率服务器，管理服务器，行情服务器交互

	E15_Queue				*objs; //用于管理生成(与合约一一对应）的对象资源，
	E15_InstrumentCache		*cache;	//合约管理
	HistoryModule			*history; //历史行情(tick/1 min bar)加载模块

	DiaModule 				*dia;			//技术数据处理模块
	DiaTriger				*dia_triger;	//

	//策略
	unsigned int 			strategy_id;
	DiaTypeMap 				*driver;
	E15_StrategyModule 		*strategy;	//策略执行模块

	//交易
	E15_TradeModule			*trade;		//柜台交易模块
	E15_TradeTriger			*trade_triger;//

	//用户管理
	E15_Queue				* users;
	E15_TradeUser			*current;

	//主要信息
	unsigned int 			trading_day;
	int 					print_flag;
public:
	E15_StockModuleBundle()
	{
		objs = new E15_Queue(0,0);
		cache = Create_E15_InstrumentCache();

		users = new E15_Queue(0,0);

		current = 0;

		history = 0;
		dia = 0;
		dia_triger = 0;

		print_flag = 1;
		trade = 0;
		strategy = 0;
		driver = 0;
		trading_day = 0;
		strategy_id = 0;
	}
	~E15_StockModuleBundle()
	{
		delete objs;
		delete cache;
		delete users;
	}
};

#endif
