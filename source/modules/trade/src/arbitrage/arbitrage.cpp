#include "E15_debug.h"
#include "E15_system.h"
#include "arbitrage.h"
#include "user_data.h"
#include "trade_instrument.h"

#include "order_item.h"

E15_ArbitrageTrade::E15_ArbitrageTrade()
{
	task1 = 0;
	task2 = 0;
	state = 0;

	ref1 = 0;
	ref2 = 0;

	close_req = 0;
	order.open = 0;
	order.close = 0;

	item_a = 0;
	item_b = 0;
}

E15_ArbitrageTrade::~E15_ArbitrageTrade()
{
	if( order.open )
	{
			//平仓完成
		user->module->triger->OnOrderFinish(user, bundle->ins->user_obj->app_ins, order.open->order.order);

		E15_String key;
		key.Strcpy(bundle->ins->nick_id);
		key.Addch('@', 1);
		key.Memcat(order.open->order.order->OrderSysID()->c_str(),order.open->order.order->OrderSysID()->Length() );

		user->trade->m_order_hash->RemoveSI(key.c_str(),bundle->ins->info->product->exchange_id);

		delete order.open;
		order.open = 0;
	}
	if( order.close )
	{
		//平仓完成
		user->module->triger->OnOrderFinish(user, bundle->ins->user_obj->app_ins, order.close->order.order);
		E15_String key;
		key.Strcpy(bundle->ins->nick_id);
		key.Addch('@', 1);
		key.Memcat(order.close->order.order->OrderSysID()->c_str(),order.close->order.order->OrderSysID()->Length() );

		user->trade->m_order_hash->RemoveSI(key.c_str(),bundle->ins->info->product->exchange_id);

		delete order.close;
		order.close = 0;
	}

	ar_task->ar_trade = 0;
	task1->ar_trade = 0;
	task2->ar_trade = 0;

	delete task1;
	delete task2;

	delete ref1;
	delete ref2;

	delete order.open;
	delete order.close;
}

Trader_UserTask * E15_ArbitrageTrade::BuildReq(InstrumentUserDataBundle * item,int direct,int volume,int level,unsigned int seq)
{
	Trader_UserTask * ptask = new Trader_UserTask;
	ptask->ar_ref = this;
	ptask->arbitrage = level;
	ptask->callback.obj = this;
	ptask->user = user->base.username;
	ptask->bundle = item;
	ptask->req.Direct = direct;
	ptask->req.uuid.date = item->ins->depth->base.nTradeDay;
	ptask->req.uuid.time = item->ins->depth->base.nTime;
	ptask->req.uuid.level = level;
	ptask->req.uuid.seq = seq;
	FormatTradeUUID2(&ptask->req.uuid,&ptask->uuid_fmt);
	ptask->callback.uuid = &ptask->req.uuid;
	ptask->req.volume = volume;
	ptask->TradingDay = user->base.tradingDay;
	ptask->pos.Task_Volume = volume;
	ptask->pos.Direct = direct;
	ptask->callback.id.h = level;
	ptask->req.req_task_id.h = level;

	user->trade->m_tasks->PutTail(ptask);
//	item->trade_obj->hash_user->SetAt3(task,req->uuid.strategy_user,req->uuid.day_time,req->uuid.trade);

	ptask->open_order = tm->order_mgr.AllocOrder(ptask,user->data->log,&user->id);

	ptask->open_order->Remove();

	return ptask;
}

void E15_ArbitrageTrade::Init(E15_TradeUserHelper * user,Trade_Mgr * tm,InstrumentUserDataBundle * bundle,Trader_UserTask * task) //vol1和vol2指定单腿的交易量，默认为1:1
{
	this->user = user;
	this->tm = tm;
	this->bundle = bundle;
	this->ar_task = task;
	ar = bundle->ins->ar_info;

	item_a = user->FindBundle(ar->a->nick_id) ;
	item_b = user->FindBundle(ar->b->nick_id) ;
}

int E15_ArbitrageTrade::Build_Task(int direct,int volume,long long order_price ,int mode)
{
	task1 = BuildReq(item_a,direct,volume * ar->vol_a,1,user->arbitrage_seq++);
	if( !task1 )
		return 0;

	task2 = BuildReq(item_b,-direct,volume * ar->vol_b,2,user->arbitrage_seq++);
	if( !task2 )
		return 0;

	ref1 = new E15_ArbitrageTradeRef;
	ref2 = new E15_ArbitrageTradeRef;
	ref1->trade = this;
	ref2->trade = this;

	if( !task1->bundle->trade_obj->arbitrage )
		task1->bundle->trade_obj->arbitrage = new E15_Queue(0,0);
	task1->bundle->trade_obj->arbitrage->PutTail(ref1);

	if( !task2->bundle->trade_obj->arbitrage )
		task2->bundle->trade_obj->arbitrage = new E15_Queue(0,0);
	task2->bundle->trade_obj->arbitrage->PutTail(ref2);

	return 1;
}

int E15_ArbitrageTrade::UserClose(int direct,int volume,long long order_price ,int mode )
{
	order_vol = volume;
	order_direct = direct;
	order_mode = mode;

	state = 1;

	close_req = 1;

	order_close_price = order_price;

	if( !Build_Task(direct,volume,order_price,mode) )
		return 0;

	task1->pos.Volume_Opened = volume * ar->vol_a;
	task2->pos.Volume_Opened = volume * ar->vol_b;

	task1->pos.open_complete = 1;
	task2->pos.open_complete = 1;

	if( mode == 2 ) //立即对价平仓
	{
		state = 2;

		tm->doClose(task1->bundle,task1,0,0);
		tm->doClose(task2->bundle,task2,0,0);
		return 1;
	}

	CheckClose();
	return 1;
}

int E15_ArbitrageTrade::OpenTask(int direct,int volume,long long open_price ,int mode)
{
	order_open_price = open_price;
	order_vol = volume;
	order_direct = direct;
	order_mode = mode;

	if( !order_direct )
		return 0;

	if( !Build_Task(direct,volume,open_price,mode) )
		return 0;

	if( mode == 2 )
	{
		//直接对价成交
		state = 1;
		tm->RecordTask(task1);
		tm->RecordTask(task2);
		tm->doOpen(task1->bundle,task1);
		tm->doOpen(task2->bundle,task2);
		return 1;
	}

	CheckOpen();
	if( state == 0 )
	{
		if( !order.open )
		{
			order.open = new Trader_OrderInfo(bundle->ins->info, &user->id);

			order.open->ar_ref = this;
			order.open->nick_id = bundle->ins->nick_id;
			user->trade->m_orders->PutTail(order.open);

			order.open->order.order->InstrumentID = bundle->ins->info->base->id;
			order.open->order.order->direct = order_direct;
			order.open->order.order->price = order_open_price;
			order.open->order.order->amplification = bundle->ins->info->product->magnification;
			order.open->order.Order_Volume = order_vol;

			order.open->order.order->VolumeTotalOriginal = order_vol;

			order.open->order.order->sid[0] = bundle->ins->depth->base.nTradeDay;
			order.open->order.order->sid[1] = bundle->ins->depth->base.nTime;
			order.open->order.order->sid[2] = user->arbitrage_seq++;

			order.open->order.order->order_day = bundle->ins->depth->base.nTradeDay;
			order.open->order.order->order_time = bundle->ins->depth->base.nTime;
			order.open->order.order->open_close = 1;


			order.open->order.Trade_Volume = 0;
			order.open->order.order->VolumeTraded = 0;

			order.open->order.order->OrderSysID()->Sprintf("%u%ld",bundle->ins->depth->base.nTradeDay,order.open->order.order->sid[2]);
			E15_String key;
			key.Strcpy(bundle->ins->nick_id);
			key.Addch('@', 1);
			key.Memcat(order.open->order.order->OrderSysID()->c_str(),order.open->order.order->OrderSysID()->Length() );

			user->trade->m_order_hash->SetAtSI(order.open,key.c_str(),bundle->ins->info->product->exchange_id);

			order.open->order.order->callback = user->module->triger->OnOrderBegin(user, bundle->ins->user_obj->app_ins, order.open->order.order,0);
		}
		E15_Debug::Printf(0,"%s 挂开仓单 %lld ,方向 %d\n",ar->ins->nick_id,order_open_price,order_direct);
	}
	return 1;
}

void E15_ArbitrageTrade::CheckOpen()
{
	if( state )
		return ;

	long diff = E15_SystemApi::DiffTime(ar->a->depth->base.nTime,ar->b->depth->base.nTime);
	if( diff < 0 )
		diff = -diff;
	do
	{
		if( diff < 300 )
			break;
		if( diff > 1200 && diff < 60000*10)
			break;//10分钟以内认为有效//避免间歇收盘后的价格不同步
		return ;
	}while(0);

	if( order_direct > 0 )
	{	//B0S1
		if( (ar->a->depth->base.bid_ask.Ask - ar->b->depth->base.bid_ask.Bid ) >= order_open_price )
			return ;
	}
	else
	{	//S0B1
		if( (ar->a->depth->base.bid_ask.Bid - ar->b->depth->base.bid_ask.Ask ) <= order_open_price )
			return ;
	}

	state = 1;
	tm->RecordTask(task1);
	tm->RecordTask(task2);

	tm->doOpen(task1->bundle,task1);
	tm->doOpen(task2->bundle,task2);
}

void E15_ArbitrageTrade::CheckClose()
{
	if( !close_req )
		return ;

	if( state != 1 )
		return ;

	long diff = E15_SystemApi::DiffTime(ar->a->depth->base.nTime,ar->b->depth->base.nTime);
	if( diff < 0 )
		diff = -diff;
	do
	{
		if( diff < 300 )
			break;
		if( diff > 1200 && diff < 60000*10)
			break;//10分钟以内认为有效//避免间歇收盘后的价格不同步
		return ;
	}while(0);

	if( order_direct > 0 )
	{	//B0S1
		if( (ar->a->depth->base.bid_ask.Bid - ar->b->depth->base.bid_ask.Ask ) <= order_close_price )
			return ;
	}
	else
	{	//S0B1
		if( (ar->a->depth->base.bid_ask.Ask - ar->b->depth->base.bid_ask.Bid ) >= order_close_price )
			return ;
	}
	state = 2;

	tm->doClose(task1->bundle,task1,0,0);
	tm->doClose(task2->bundle,task2,0,0);
}


void E15_ArbitrageTrade::CloseTask(long long close_price ,int mode) //整个任务平仓
{
	if ( !task1 )
		return ;
	if ( !task2 )
		return ;
	if( state == 0 )
	{
		//还没有下单，直接返回
		state = 2;
		user->module->triger->OnTaskFinish( user,bundle->ins->user_obj->app_ins,&ar_task->callback );
		delete ar_task;
		return ;
	}

	close_req = 1;
	order_close_price = close_price;
	if( state == 2 )
		return ;

	if( mode == 2 )
	{
		state = 2;
		tm->doClose(task1->bundle,task1,0,0);
		tm->doClose(task2->bundle,task2,0,0);
		return ;
	}

	CheckClose();

	if( state != 1 )
		return ;

	if( !order.close )
	{
		order.close = new Trader_OrderInfo(bundle->ins->info,&user->id);
		
		order.close->ar_ref = this;
		order.close->nick_id = bundle->ins->nick_id;
		user->trade->m_orders->PutTail(order.close);

		order.close->order.order->InstrumentID = bundle->ins->info->base->id;
		order.close->order.order->direct = order_direct;
		order.close->order.order->price = order_close_price;
		order.close->order.order->amplification = bundle->ins->info->product->magnification;
		order.close->order.Order_Volume = order_vol;

		order.close->order.order->VolumeTotalOriginal = order_vol;

		order.close->order.order->sid[0] = bundle->ins->depth->base.nTradeDay;
		order.close->order.order->sid[1] = bundle->ins->depth->base.nTime;
		order.close->order.order->sid[2] = user->arbitrage_seq++;

		order.close->order.order->order_day = bundle->ins->depth->base.nTradeDay;
		order.close->order.order->order_time = bundle->ins->depth->base.nTime;
		order.close->order.order->open_close = 0;

		order.close->order.order->OrderSysID()->Sprintf("%u%ld",bundle->ins->depth->base.nTradeDay,order.close->order.order->sid[2]);
		E15_String key;
		key.Strcpy(bundle->ins->nick_id);
		key.Addch('@', 1);
		key.Memcat(order.close->order.order->OrderSysID()->c_str(),order.close->order.order->OrderSysID()->Length() );

		user->trade->m_order_hash->SetAtSI(order.close,key.c_str(),bundle->ins->info->product->exchange_id);
		order.close->order.Trade_Volume = 0;
		order.close->order.order->VolumeTraded = 0;
		order.close->order.order->callback = user->module->triger->OnOrderBegin(user, bundle->ins->user_obj->app_ins, order.close->order.order,0);
	}
	E15_Debug::Printf(0,"%s 挂平仓单 %lld ,方向 %d\n",ar->ins->nick_id,order_open_price,order_direct);
}

void E15_ArbitrageTrade::ChangeOpen(long long price )
{
	order_open_price = price;
	if( !order.open )
		return ;
	order.open->order.order->price = order_open_price;
	user->module->triger->OnOrderStatus(user, bundle->ins->user_obj->app_ins, order.open->order.order);
	CheckOpen();
}

void E15_ArbitrageTrade::ChangeClose(long long price )
{
	order_close_price = price;
	if( !order.close )
		return ;
	order.close->order.order->price = order_close_price;
	user->module->triger->OnOrderStatus(user, bundle->ins->user_obj->app_ins, order.close->order.order);
	CheckClose();
}

void E15_ArbitrageTrade::OnOpenFailed(E15_QIF_Instrument * ins,TradeTaskCallback * cb)
{
	//只要有失败的情况，就直接平仓
	tm->doClose(task1->bundle,task1,0,0);
	tm->doClose(task2->bundle,task2,0,0);

	//
}

void E15_ArbitrageTrade::OnCloseFailed(E15_QIF_Instrument * ins,TradeTaskCallback * cb)
{
	//需要单独处理
}

//由交易系统回调(成交回报)
void E15_ArbitrageTrade::OnOpenTrade(E15_QIF_Instrument * ins,long long price,int Trade_Volume,TradeTaskCallback * cb)
{
	int vol1 = task1->pos.Volume_Opened / ar->vol_a;
	int vol2 = task2->pos.Volume_Opened / ar->vol_b;
	int vol = vol1 < vol2 ? vol1 : vol2;
	if( vol <= ar_task->callback.pos->Volume_Opened )
		return ;
	int trade_vol = vol - ar_task->callback.pos->Volume_Opened;
	ar_task->pos.Volume_Opened = vol;
	long long ar_price = task1->callback.pos->task_open_price - task2->callback.pos->task_open_price;
	ar_task->pos.task_open_price = ar_price;

	bundle->trade_obj->doUpdateArbitrageOpen(user,bundle,this,trade_vol,ar_price);
	user->module->triger->OnOpenTrade( user,bundle->ins->user_obj->app_ins,&bundle->trade_obj->position,order_direct,ar_price, trade_vol,&ar_task->callback);
	tm->UpdateTaskOpen(ar_task);

	E15_Debug::Printf(0, "%s Open vol=%d, req_vol = %d\n",bundle->ins->nick_id,vol,order_vol);
	if( order.open )
		order.open->order.Trade_Volume = ar_task->pos.Volume_Opened;
	if( vol == order_vol )
	{
		if( order.open )
		{
			order.open->order.Finish_Volume = vol;
			user->module->triger->OnOrderFinish(user, bundle->ins->user_obj->app_ins, order.open->order.order);

			E15_String key;
			key.Strcpy(bundle->ins->nick_id);
			key.Addch('@', 1);
			key.Memcat(order.open->order.order->OrderSysID()->c_str(),order.open->order.order->OrderSysID()->Length() );

			user->trade->m_order_hash->RemoveSI(key.c_str(),bundle->ins->info->product->exchange_id);
			delete order.open;
			order.open = 0;

		}

		return ;
	}
	if( !order.open )
		return ;
	user->module->triger->OnOrderStatus(user, bundle->ins->user_obj->app_ins, order.open->order.order);
}

void E15_ArbitrageTrade::OnOpenFinish(E15_QIF_Instrument * ins, TradeTaskCallback * cb)
{
	if( !task1->pos.open_complete )
		return ;
	if( !task2->pos.open_complete )
		return ;
	ar_task->pos.open_complete = 1;
	ar_task->pos.open_complete = 1;
	user->module->triger->OnOpenFinish(user, bundle->ins->user_obj->app_ins, &ar_task->callback);

	if( ar_task->user_temp )
		delete ar_task;

}

void E15_ArbitrageTrade::OnCloseTrade(E15_QIF_Instrument * ins,long long price,int Trade_Volume,TradeTaskCallback * cb)
{
	int vol1 = task1->pos.Volume_Closed / ar->vol_a;
	int vol2 = task2->pos.Volume_Closed / ar->vol_b;
	int vol = vol1 < vol2 ? vol1 : vol2;
	if( vol <= ar_task->callback.pos->Volume_Closed )
		return ;
	int trade_vol = vol - ar_task->callback.pos->Volume_Closed;
	ar_task->pos.Volume_Closed = vol;
	long long ar_price = task1->callback.pos->task_close_price - task2->callback.pos->task_close_price;
	ar_task->pos.task_close_price = ar_price;


	if( order.close )
	{
		order.close->order.Trade_Volume = ar_task->pos.Volume_Closed;
		order.close->order.Finish_Volume = ar_task->pos.Volume_Closed;
		if( order.close->order.Trade_Volume == order.close->order.Order_Volume )
		{
			//平仓完成
			user->module->triger->OnOrderFinish(user, bundle->ins->user_obj->app_ins, order.close->order.order);

			E15_String key;
			key.Strcpy(bundle->ins->nick_id);
			key.Addch('@', 1);
			key.Memcat(order.close->order.order->OrderSysID()->c_str(),order.close->order.order->OrderSysID()->Length() );

			user->trade->m_order_hash->RemoveSI(key.c_str(),bundle->ins->info->product->exchange_id);

			delete order.close;
			order.close = 0;
		}
		else
		{
			user->module->triger->OnOrderStatus(user, bundle->ins->user_obj->app_ins, order.close->order.order);
		}
	}

	bundle->trade_obj->doUpdateArbitrageClose(user,bundle,this,trade_vol,ar_price);
	user->module->triger->OnCloseTrade( user,bundle->ins->user_obj->app_ins,&bundle->trade_obj->position,-order_direct,ar_price, trade_vol,&ar_task->callback);
	tm->UpdateTaskClose(ar_task,ar->a->depth->base.nTradeDay,ar->a->depth->base.nTime);
}

void E15_ArbitrageTrade::OnTaskFinish(E15_QIF_Instrument * ins, TradeTaskCallback * cb)
{
	if( !task1->callback.pos->close_complete )
		return ;
	if( !task2->callback.pos->close_complete )
		return ;

	if( order.open )
	{
			//平仓完成
		user->module->triger->OnOrderFinish(user, bundle->ins->user_obj->app_ins, order.open->order.order);

		E15_String key;
		key.Strcpy(bundle->ins->nick_id);
		key.Addch('@', 1);
		key.Memcat(order.open->order.order->OrderSysID()->c_str(),order.open->order.order->OrderSysID()->Length() );

		user->trade->m_order_hash->RemoveSI(key.c_str(),bundle->ins->info->product->exchange_id);

		delete order.open;
		order.open = 0;
	}
	if( order.close )
	{
		//平仓完成
		user->module->triger->OnOrderFinish(user, bundle->ins->user_obj->app_ins, order.close->order.order);
		E15_String key;
		key.Strcpy(bundle->ins->nick_id);
		key.Addch('@', 1);
		key.Memcat(order.close->order.order->OrderSysID()->c_str(),order.close->order.order->OrderSysID()->Length() );

		user->trade->m_order_hash->RemoveSI(key.c_str(),bundle->ins->info->product->exchange_id);

		delete order.close;
		order.close = 0;
	}
	//两腿都平仓完毕
	user->module->triger->OnTaskFinish( user,bundle->ins->user_obj->app_ins,&ar_task->callback );
	delete ar_task;
}

void E15_ArbitrageTrade::OnDepth(E15_QIF_Instrument * ins)
{
	//根据状态来处理
	if( state == 2 )
		return ;
	if( state == 0 )
		CheckOpen();
	else
		CheckClose();
}

#include "position_instrument.h"


int InstrumentTradeInfo::doUpdateArbitrageOpen(E15_TradeUserHelper * user,InstrumentUserDataBundle * item,E15_ArbitrageTrade * ar,int vol,long long ar_price)
{
	if (!history )
	{
		history = new Trader_History(&position);

		history->ref = new HistoryPosRef;
		history->ref->history = history;
		history->ref->item = item;

		user->trade->position->PutTail(item->trade_obj->history->ref);
	}

	double price = 0;

	if(ar->order_direct > 0 )
	{
//		item->trade_obj->history->PutBuyToday(pos);
		item->trade_obj->history->pos->volume.buy += vol;
		price = item->trade_obj->history->pos->today.buy_price *item->trade_obj->history->pos->today.volume_buy +  vol * ar_price;
		item->trade_obj->history->pos->today.volume_buy += vol ;

		item->trade_obj->history->pos->today.buy_price = price / history->pos->today.volume_buy;
	}
	else
	{
//		history->PutSellToday(pos);
		item->trade_obj->history->pos->volume.sell += vol;
		price = history->pos->today.sell_price *history->pos->today.volume_sell + vol * ar_price;
		history->pos->today.volume_sell += vol ;

		history->pos->today.sell_price = price / history->pos->today.volume_sell;
	}

	item->trade_obj->position.callback = user->module->triger->OnPositionChange(user,item->ins->user_obj->app_ins,&item->trade_obj->position);
	return 1;
}

int InstrumentTradeInfo::doUpdateArbitrageClose(E15_TradeUserHelper * user,InstrumentUserDataBundle * item,E15_ArbitrageTrade * ar,int vol,long long ar_price)
{
	if( !item->trade_obj->history)
		return 1;

	double price = 0;
	if(ar->order_direct > 0 )
	{
		//平多仓
		item->trade_obj->history->pos->volume.buy -= vol;
		price = item->trade_obj->history->pos->today.buy_price *item->trade_obj->history->pos->today.volume_buy -  vol * ar_price;
		item->trade_obj->history->pos->today.volume_buy -= vol ;

		if( item->trade_obj->history->pos->today.volume_buy > 0 )
			item->trade_obj->history->pos->today.buy_price = price / history->pos->today.volume_buy;
	}
	else //平空仓
	{
		item->trade_obj->history->pos->volume.sell -= vol;
		price = item->trade_obj->history->pos->today.sell_price *item->trade_obj->history->pos->today.volume_sell -  vol * ar_price;
		item->trade_obj->history->pos->today.volume_sell -= vol ;

		if( item->trade_obj->history->pos->today.volume_sell > 0 )
			item->trade_obj->history->pos->today.sell_price = price / history->pos->today.volume_sell;
	}

	do
	{
		if( item->trade_obj->history->pos->pre.volume_buy != 0)
			break;
		if( item->trade_obj->history->pos->pre.volume_sell != 0)
			break;
		if(item->trade_obj->history->pos->today.volume_buy != 0 )
			break;
		if(item->trade_obj->history->pos->today.volume_sell != 0 )
			break;


		delete item->trade_obj->history;
		item->trade_obj->history = 0;
	}while(0);

	item->trade_obj->position.callback = user->module->triger->OnPositionChange(user,item->ins->user_obj->app_ins,&item->trade_obj->position);
	return 1;
}


