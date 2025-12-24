#include "E15_queue.h"
#include "strategy_ins.h"
#include "E15_strategy_module.h"

InstrumentStrategyInfo::InstrumentStrategyInfo(E15_QIF_Instrument * ins)
{
	init_ok = 0;
	pos_list = new E15_Queue(1,0);

	is_need = 0;

	check_day = 0;
	is_disable = 0;

	app_bundle = 0;
	scb.si = this;
	bundle = Create_E15_StrategyBundle(0,ins);

	total_profit = 0;

}

InstrumentStrategyInfo::~InstrumentStrategyInfo()
{
	//pos_list
	// E15_QueueItem * qi = pos_list->RemoveHead(0);
	// while( qi )
	// {
	// 	qi = pos_list->RemoveHead(0);
	// }
	delete pos_list;
	if( bundle )
	{
		bundle->info = 0;
		delete bundle;
	}
}



