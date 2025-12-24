#include <string.h>

#include "E15_debug.h"
#include "E15_dispatch.h"

#include "order_item.h"
#include "trade_task.h"
#include "trade_instrument.h"

#include "order_data.h"
#include "instrument_mgr.h"

#include "broker_msg.h"
#include "user_data.h"


Trader_Order::Trader_Order()
{
	log = 0;
	direct = 0; 		//订单方向，1：多单，-1:空单
	Order_Volume = 0;		//订单数量(原始下单量)
	Trade_Volume = 0;	//RtnTrade返回的已成交数量
	Finish_Volume = -1;	//定单结束时已应该已成交的数量，此时可能RtnTrade还未返回，需要等待 （trade_volume == VolumeTraded）

	over = 0;
	exchange_sys = 0;
	change_price = 0;
	rounded = 0;
	OffsetFlag = 0;

	order = new E15_OrderDataObj;
}

Trader_Order::~Trader_Order()
{
	delete order;
}

int Trader_Order::is_finish()
{
	return over;
}

void Trader_Order::Reset()
{
	direct = 0; 		//订单方向，1：多单，-1:空单
	Order_Volume = 0;		//订单数量(原始下单量)
	Trade_Volume = 0;	//RtnTrade返回的已成交数量
	Finish_Volume = -1;	//定单结束时已应该已成交的数量，此时可能RtnTrade还未返回，需要等待 （trade_volume == VolumeTraded）

	over = 0;
	exchange_sys = 0;
	change_price = 0;

}

void Trader_Order::DoReset(E15_FsmMsg * msg,E15_FsmState * pre,E15_FsmState *current,E15_FsmState*next)
{
	item->OnFinish();
	Reset();
}

void Trader_Order::DoOpen(E15_FsmMsg * msg,E15_FsmState * pre,E15_FsmState *current,E15_FsmState*next)
{
	item->in_cancel = 0;
	FmsDriver_Params * driver = (FmsDriver_Params*)msg->params;
	Order_Volume = msg->status;
	Finish_Volume = -1;
	Trade_Volume = 0;
	over = 0;
	exchange_sys = 0;
	direct = driver->dir;
	Order_Volume =driver->volume;

	OffsetFlag = 1;

	order->Direction = direct;
	order->open_close = 1;
	order->OrderMode = msg->status;
	order->VolumeTotalOriginal = Order_Volume;

	//下单
	order->magnification = driver->ins->info->product->magnification;
	order->price = driver->price;
	change_price = order->price ;
	order->ins = driver->ins->info->base->id;
	order->ExchangeID()->Strcpy(driver->ins->info->product->exchange);
	order->sdk_exchange_id = driver->ins->info->product->sdk_exchange_id;

	driver->api->ReqOrder(order);
	item->SetHash();

	E15_String price_str;
	price_str.FormatPrice(order->price, driver->ins->info->product->magnification, driver->ins->info->product->rounded);

	E15_Debug::Printf(0,"%s 开仓任务ID = %s:%s,price/volume=%s/%d front_session_ref = %u:%u:%u\n",
			item->task->user,
			driver->ins->nick_id,
			item->task->uuid_fmt.c_str(),
			price_str.c_str(),order->VolumeTotalOriginal,
			order->order_id[0], order->order_id[1], order->order_id[2]);

	if ( log )
	log->Printf(0,"开仓任务ID = %s:%s,price/volume=%s/%d front_session_ref = %u:%u:%u\n",
			driver->ins->nick_id,
			item->task->uuid_fmt.c_str(),
			price_str.c_str(),order->VolumeTotalOriginal,
			order->order_id[0], order->order_id[1], order->order_id[2]);

}

void Trader_Order::DoClose(E15_FsmMsg * msg,E15_FsmState * pre,E15_FsmState *current,E15_FsmState*next)
{
	FmsDriver_Params * driver = (FmsDriver_Params*)msg->params;

	item->in_cancel = 0;
	direct = driver->dir;
	Order_Volume =driver->volume;

	OffsetFlag = 2;

	order->open_close = 0; //平仓
	order->Direction = driver->dir;
	order->close_today = driver->close_today;
	order->OrderMode = msg->status;

	order->VolumeTotalOriginal = Order_Volume;

	//下单
	item->task->pos.Volume_Closing += Order_Volume;

	order->magnification = driver->ins->info->product->magnification;
	order->price = driver->price;
	change_price = order->price ;
	order->ins = driver->ins->info->base->id;
	order->ExchangeID()->Strcpy(driver->ins->info->product->exchange);
	order->sdk_exchange_id = driver->ins->info->product->sdk_exchange_id;

	driver->api->ReqOrder(order);
}

void Trader_Order::DoCancel(E15_FsmMsg * msg,E15_FsmState * pre,E15_FsmState *current,E15_FsmState*next)
{
	FmsDriver_Params * driver = (FmsDriver_Params*)msg->params;
	if( msg->status == 1 )
	{
		//定时器触发的重新撤单
		cancel_redo_timer.id = 0;
	}
	else
	{
		if( cancel_redo_timer.id )
			return;//还在等定时器
	}
	item->in_cancel = 1;
	order->ins = driver->ins->info->base->id;
	driver->api->CancelOrder(order);
}

//E15_DispatchHandler * handler_obj,E15_Id * sender,E15_Id * receiver,unsigned long msgid,long sub_msgid,
//unsigned long ms,unsigned long repeat_cnt ,E15_Id * id ,
//E15_Object * params ,int del_params 

void Trader_Order::DelayCheckCancel(E15_FsmMsg * msg,E15_FsmState * pre,E15_FsmState *current,E15_FsmState*next)
{
	if( cancel_redo_timer.id != 0 )
		return;
	FmsDriver_Params * driver = (FmsDriver_Params*)msg->params;
	Order_TimerInfo * oi = new Order_TimerInfo;
	oi->ins = driver->ins;
	oi->sid[0] = order->sid[0];
	oi->sid[1] = order->sid[1];
	oi->sid[2] = order->sid[2];

	driver->dp->SetTimer(0,driver->evt_id,&user_id,E15_Broker_Trade_Msg_Timer_RedoCancel,0,3000,1,&cancel_redo_timer,oi,1);
}

void Trader_Order::ClearRedoCancelTimer(E15_FsmMsg * msg,E15_FsmState * pre,E15_FsmState *current,E15_FsmState*next)
{
	if( cancel_redo_timer.id == 0 )
		return;
	FmsDriver_Params * driver = (FmsDriver_Params*)msg->params;
	driver->dp->ClearTimer(&cancel_redo_timer);
	cancel_redo_timer.id = 0;
}

void Trader_Order::DoChangePrice(E15_FsmMsg * msg,E15_FsmState * pre,E15_FsmState *current,E15_FsmState*next)
{
	FmsDriver_Params * driver = (FmsDriver_Params*)msg->params;
	change_price = driver->price;
	item->in_cancel = 1;

	order->ins = driver->ins->info->base->id;
	driver->api->CancelOrder(order);
}

void Trader_Order::UpdateOrderPrice(E15_FsmMsg * msg,E15_FsmState * pre,E15_FsmState *current,E15_FsmState*next)
{
	FmsDriver_Params * driver = (FmsDriver_Params*)msg->params;
	change_price = driver->price;
}

void Trader_Order::ReOrder(E15_FsmMsg * msg,E15_FsmState * pre,E15_FsmState *current,E15_FsmState*next)
{
	//清理原来的hash映射
	item->in_cancel = 0;
	item->RemoveHash();

	exchange_sys = 0;
	order->OrderSysID()->Reset();

	FmsDriver_Params * driver = (FmsDriver_Params*)msg->params;
	Order_Volume = msg->status;		//订单数量(原始下单量)
	Trade_Volume = 0;	//RtnTrade返回的已成交数量
	Finish_Volume = -1;	//定单结束时已应该已成交的数量，此时可能RtnTrade还未返回，需要等待 （trade_volume == VolumeTraded）

	order->VolumeTotalOriginal = Order_Volume;

	order->magnification = driver->ins->info->product->magnification;
	order->price = change_price;
	order->ins = driver->ins->info->base->id;
	order->close_today = driver->close_today;

	driver->api->ReqOrder(order);

	item->SetHash();

}


void Trader_Order::OnTrade(E15_FsmMsg * msg,E15_FsmState * pre,E15_FsmState *current,E15_FsmState*next)
{
	FmsDriver_Params * driver = (FmsDriver_Params*)msg->params;
	//if( THOST_FTDC_OF_Open == ctp.OffsetFlag  )
	if( OffsetFlag == 1 )
	{
		double pv = item->task->pos.task_open_price * item->task->pos.Volume_Opened + driver->price * driver->volume;
		item->task->pos.task_open_price = pv / (item->task->pos.Volume_Opened + driver->volume);
		item->task->pos.Volume_Opened += driver->volume; //已成交
	}
	else //THOST_FTDC_OF_CloseToday ||  THOST_FTDC_OF_Close
	{
		item->task->pos.Volume_Closing -= driver->volume;

		double pv = item->task->pos.task_close_price * item->task->pos.Volume_Closed + driver->price * driver->volume;
		item->task->pos.task_close_price = pv / (item->task->pos.Volume_Closed + driver->volume);
		item->task->pos.Volume_Closed += driver->volume; //已成交
	}

	Trade_Volume += driver->volume;

	if( Trade_Volume != Finish_Volume )
		return ;

	msg->fsm->HandleIntMsg(this, OrderMsg_CheckReOrder, Order_Volume - Finish_Volume, msg->params);
}

void Trader_Order::CheckExit(E15_FsmMsg * msg,E15_FsmState * pre,E15_FsmState *current,E15_FsmState*next)
{
	if( Trade_Volume < Finish_Volume )
		return;
	msg->fsm->HandleIntMsg(this, OrderMsg_Exit, 1, msg->params);
}

void Trader_Order::OnOrderFinish(E15_FsmMsg * msg,E15_FsmState * pre,E15_FsmState *current,E15_FsmState*next)
{
	item->in_cancel = 0;
	FmsDriver_Params * driver = (FmsDriver_Params*)msg->params;
	Finish_Volume = driver->volume;

	if( Trade_Volume != Finish_Volume )
		return ;

	msg->fsm->HandleIntMsg(this, OrderMsg_CheckReOrder, Order_Volume - Finish_Volume, msg->params);
}

Trader_OrderItem::Trader_OrderItem(E15_Intmap	* _hash,E15_Log * log)
{
	in_cancel = 0;
	order.item = this;
	hash = _hash;

	cancel_flag = 0;
}

Trader_OrderItem::~Trader_OrderItem()
{
	RemoveHash();
}

void Trader_OrderItem::OnFinish()
{
	if( !hash )
		return ;
	hash->Remove3(order.order->order_id[0],order.order->order_id[1],order.order->order_id[2]);
}

void Trader_OrderItem::Reset()
{
	task = 0;
}

void Trader_OrderItem::ReqCancel(E15_TradeApi * api,const char * id)
{
	order.order->ins = id;
	api->CancelOrder(order.order);
}

void Trader_OrderItem::RemoveHash()
{
	if( hash )
		hash->Remove3(order.order->order_id[0],order.order->order_id[1],order.order->order_id[2]);
	if( !task )
		return;
	if( order.order->OrderSysID()->Length() == 0  )
		return ;

	/*
		E15_String key;
		key.Sprintf("%s-%s",task->item->ins->info->exchange,order.order->OrderSysID()->c_str() );
		task->item->trade_obj->hash_ctp->RemoveSI(key.c_str(),0);
	*/
	task->RemoveHash(order.order->OrderSysID()->c_str());
}

void Trader_OrderItem::SetHash()
{
	if( !hash )
		return ;
	hash->SetAt3(this,order.order->order_id[0],order.order->order_id[1],order.order->order_id[2]);
}

void Trader_Order::OnExit(E15_FsmMsg * msg,E15_FsmState * pre,E15_FsmState *current,E15_FsmState*next)
{
	over = 1;
	item->in_cancel = 0;
	//if (THOST_FTDC_OF_Open == ctp.OffsetFlag )
	if( OffsetFlag == 1 ) //开仓
	{	//开仓
		item->task->pos.open_complete = 1;
	}
	else //if( THOST_FTDC_OF_Close == ctp.OffsetFlag || THOST_FTDC_OF_CloseToday == ctp.OffsetFlag )
	{ //平仓
		item->task->pos.Volume_Closing -= ( Order_Volume - Finish_Volume);
	}
	item->OnFinish();

}


DelayOrder::DelayOrder()
{

}

DelayOrder::~DelayOrder()
{

}



Trader_OrderInfo::Trader_OrderInfo(E15_ContractInfo	* i,const E15_Id * user_id)
{
	info = i;
	ar_ref = 0;
	order.user_id.id = user_id->id;
}

Trader_OrderInfo::~Trader_OrderInfo()
{
}


