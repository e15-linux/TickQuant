#include <string.h>

#include "E15_system.h"
#include "E15_debug.h"

#include "trade_task.h"
#include "order_item.h"
#include "trade_instrument.h"

#include "user_data.h"

#include "arbitrage.h"

Trader_UserTask::Trader_UserTask()
{
	user = "";
	bundle = 0;
	TradingDay = 0;
	Reset_TradeTaskRequest2(&req);
	memset(&pos,0,sizeof(pos) );
	memset(&callback.uuid,0,sizeof(callback) - sizeof(callback.id) );

	callback.uuid = &req.uuid;
	callback.pos = &pos;
	callback.uuid_fmt = uuid_fmt.c_str();

	open_order = 0;

	order_list = new E15_Queue(0,0);
	position = new E15_Queue(0,0);
	delay_order = new E15_Queue(0,0);

	reopen_cnt = 0;
	arbitrage = 0;
	ar_trade = 0;
	ar_ref = 0;
	user_temp = 0;
}

Trader_UserTask::~Trader_UserTask()
{
	bundle->trade_obj->hash_user->Remove3(req.uuid.strategy_user,req.uuid.day_time,req.uuid.trade);

	delete open_order;

	delete order_list;
	delete position;
	delete delay_order;
	delete ar_trade;
}

int Trader_UserTask::is_open_finish()
{
	//开仓未delay && 开仓完成
	return pos.open_complete;
}

int Trader_UserTask::is_close_finish()
{
	// is_close_finish() && 平仓量 == 开仓量
	return pos.close_complete;
}

int Trader_UserTask::close_volume_available()
{
	if(pos.Volume_Opened < (pos.Volume_Closed + pos.Volume_Closing) )
		return 0;

	return pos.Volume_Opened - (pos.Volume_Closed + pos.Volume_Closing);
}

void Trader_UserTask::RemoveHash(const char * sys_id)
{
	bundle->trade_obj->hash_ctp->RemoveSI(sys_id,bundle->ins->info->product->exchange_id);
}
