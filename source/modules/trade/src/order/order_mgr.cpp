#include "E15_pool.h"
#include "E15_fsm.h"
#include "E15_map.h"

#include "instrument_mgr.h"

#include "stock_data.h"

#include "order_mgr.h"

#include "trade_task.h"
#include "order_item.h"
#include "order_data.h"

#include "trade_instrument.h"

E15_OrderMgr::E15_OrderMgr()
{
	m_hash =  new E15_Intmap();
	m_fsm = new E15_Fsm;
	m_orders = new E15_Queue(0,0);
	driver = new FmsDriver_Params;
	driver->dp = 0;

	E15_FsmState * pState = m_fsm->GetState(0);
		pState->SetIntMsgHandleDefault(OrderMsg_Open,(E15_FsmHandler)&Trader_Order::DoOpen ,"下单中");
		pState->SetIntMsgHandleDefault(OrderMsg_Close,(E15_FsmHandler)&Trader_Order::DoClose ,"下单中");

	pState = m_fsm->AddState("下单中");
		pState->SetIntMsgHandleDefault(OrderMsg_Trade,(E15_FsmHandler)&Trader_Order::OnTrade,E15_fsm_stateSelfState);
		pState->SetIntMsgHandleDefault(OrderMsg_OrderFinish,(E15_FsmHandler)&Trader_Order::OnOrderFinish,"订单结束"); //对于挂平仓单，需要检查异常平仓重挂
		pState->SetIntMsgHandleDefault(OrderMsg_Cancel,(E15_FsmHandler)&Trader_Order::DoCancel,"取消订单");
		pState->SetIntMsgHandleDefault(OrderMsg_ChangePrice,(E15_FsmHandler)&Trader_Order::DoChangePrice,"改价撤单中");
		pState->SetIntMsgHandle(OrderMsg_CheckReOrder,0,0,"exit");
		pState->SetIntMsgHandleDefault(OrderMsg_CheckReOrder,(E15_FsmHandler)&Trader_Order::ReOrder,E15_fsm_stateSelfState);

	pState = m_fsm->AddState("改价撤单中");
		pState->SetIntMsgHandleDefault(OrderMsg_Trade,(E15_FsmHandler)&Trader_Order::OnTrade,E15_fsm_stateSelfState);
		pState->SetIntMsgHandle(OrderMsg_OrderFinish,0,(E15_FsmHandler)&Trader_Order::OnOrderFinish,"订单结束");
		pState->SetIntMsgHandle(OrderMsg_OrderFinish,1,(E15_FsmHandler)&Trader_Order::OnOrderFinish,"改价?");

		pState->SetIntMsgHandle(OrderMsg_OrderStatus,3,(E15_FsmHandler)&Trader_Order::DelayCheckCancel,E15_fsm_stateSelfState);
		pState->SetIntMsgHandle(OrderMsg_OrderStatus,0,(E15_FsmHandler)&Trader_Order::DelayCheckCancel,E15_fsm_stateSelfState);

		pState->SetIntMsgHandle(OrderMsg_Cancel,1,(E15_FsmHandler)&Trader_Order::DoCancel,E15_fsm_stateSelfState);
		pState->SetIntMsgHandle(OrderMsg_Cancel,2,(E15_FsmHandler)&Trader_Order::DoCancel,E15_fsm_stateSelfState);
		pState->SetIntMsgHandleDefault(OrderMsg_Cancel,0,"取消订单");
		
		pState->SetIntMsgHandleDefault(OrderMsg_ChangePrice,(E15_FsmHandler)&Trader_Order::UpdateOrderPrice,E15_fsm_stateSelfState);
		pState->SetIntMsgHandle(OrderMsg_CheckReOrder,0,0,"exit");
		pState->SetIntMsgHandleDefault(OrderMsg_CheckReOrder,(E15_FsmHandler)&Trader_Order::ReOrder,"下单中");
		pState->SetStateExitHandler((E15_FsmHandler)&Trader_Order::ClearRedoCancelTimer);

	pState = m_fsm->AddState("改价?");
		pState->SetIntMsgHandleDefault(OrderMsg_Trade,(E15_FsmHandler)&Trader_Order::OnTrade,E15_fsm_stateSelfState);
		pState->SetIntMsgHandleDefault(OrderMsg_Cancel,0,"取消订单");
		pState->SetIntMsgHandle(OrderMsg_CheckReOrder,0,0,"exit");
		pState->SetIntMsgHandleDefault(OrderMsg_CheckReOrder,(E15_FsmHandler)&Trader_Order::ReOrder,"下单中"); //重新下单

	pState = m_fsm->AddState("取消订单");
		pState->SetStateExitHandler((E15_FsmHandler)&Trader_Order::ClearRedoCancelTimer);

		pState->SetIntMsgHandle(OrderMsg_Cancel,0,(E15_FsmHandler)&Trader_Order::DelayCheckCancel,E15_fsm_stateSelfState);
		pState->SetIntMsgHandle(OrderMsg_Cancel,1,(E15_FsmHandler)&Trader_Order::DoCancel,E15_fsm_stateSelfState);
		pState->SetIntMsgHandle(OrderMsg_Cancel,2,(E15_FsmHandler)&Trader_Order::DoCancel,E15_fsm_stateSelfState);

		pState->SetIntMsgHandleDefault(OrderMsg_OrderFinish,(E15_FsmHandler)&Trader_Order::OnOrderFinish,"订单结束");
		pState->SetIntMsgHandleDefault(OrderMsg_Trade,(E15_FsmHandler)&Trader_Order::OnTrade,E15_fsm_stateSelfState);
		//撤单中收到订单状态信息,此时可能撤单失败，需要定时继续撤单
		pState->SetIntMsgHandleDefault(OrderMsg_OrderStatus,(E15_FsmHandler)&Trader_Order::DelayCheckCancel,E15_fsm_stateSelfState);

	pState = m_fsm->AddState("订单结束"); //需要等待成交的部分
		pState->SetIntMsgHandleDefault(OrderMsg_CheckReOrder,(E15_FsmHandler)&Trader_Order::CheckExit,E15_fsm_stateSelfState);
		pState->SetIntMsgHandleDefault(OrderMsg_Trade,(E15_FsmHandler)&Trader_Order::OnTrade,E15_fsm_stateSelfState);
		pState->SetIntMsgHandleDefault(OrderMsg_Exit,0,"exit");
		
	pState = m_fsm->AddState("exit");
		pState->SetStateCleanHandler((E15_FsmHandler)&Trader_Order::OnExit);
		pState->SetIntMsgHandleDefault(OrderMsg_Open,(E15_FsmHandler)&Trader_Order::DoOpen ,"下单中"); //重新开仓;

	m_fsm->SetIntMsgHandleDefault(OrderMsg_Reset, (E15_FsmHandler)&Trader_Order::DoReset, 0);

	m_fsm->Inspect();
}


E15_OrderMgr::~E15_OrderMgr()
{
	delete m_orders;
	delete m_fsm;
	delete driver;
	delete m_hash;
}

void E15_OrderMgr::SetSpi(E15_TradeApi * api,E15_Dispatch * dp,E15_Id *evt_id)
{
	driver->api = api;
	driver->dp = dp;
	driver->evt_id = evt_id;
}

void E15_OrderMgr::Clear()
{
	m_hash->RemoveAll();
	m_orders->RemoveAll();
}

Trader_OrderItem * E15_OrderMgr::AllocOrder(Trader_UserTask * task,E15_Log * log,const E15_Id * user_id)
{
	Trader_OrderItem * oi = new Trader_OrderItem(m_hash,log);
	oi->task = task;
	oi->order.log = log;
	oi->order.user_id.id = user_id->id;
	m_orders->PutTail(oi);

	return oi;
}

Trader_OrderItem * E15_OrderMgr::PeekOrder(long sid[3])
{
	return (Trader_OrderItem *)m_hash->Lookup3(sid[0], sid[1], sid[2]);
}

void E15_OrderMgr::Reset(Trader_OrderItem * order)
{

}

void E15_OrderMgr::Open( Trader_OrderItem *oi,long long price,int volume,int dir,int trade_mode ,E15_QIF_Instrument * ins)
{
	driver->price = price;
	driver->volume = volume;
	driver->dir = dir;
	driver->ins = ins;

	if( trade_mode != 1 )
		trade_mode = 0;

	m_fsm->HandleIntMsg(&oi->order, OrderMsg_Open, trade_mode,driver);

//	m_hash->SetAt3(oi, oi->order.order->order_id[0], oi->order.order->order_id[1], oi->order.order->order_id[2]);//front + session + ref
}

void E15_OrderMgr::Close( Trader_OrderItem * oi,long long price,int volume,int trade_mode,unsigned int day,E15_QIF_Instrument * ins)
{
	driver->price = price;
	driver->volume = volume;
	driver->dir = -oi->task->req.Direct;
	driver->ins = ins;

	driver->close_today = 0;
	if(  oi->task->TradingDay >=  day  &&  ins->info->product->close_today_flag )
		driver->close_today = 1;

	if( trade_mode != 1 )
		trade_mode = 0;
	m_fsm->HandleIntMsg(&oi->order, OrderMsg_Close, trade_mode,driver);

	m_hash->SetAt3(oi, oi->order.order->order_id[0], oi->order.order->order_id[1], oi->order.order->order_id[2]);//front + session + ref
}

void E15_OrderMgr::Cancel( Trader_OrderItem * oi,E15_QIF_Instrument * ins,int is_timer_redo)
{
	if( !oi )
		return ;
	driver->ins = ins;

	m_fsm->HandleIntMsg(&oi->order, OrderMsg_Cancel, is_timer_redo,driver);
}

void E15_OrderMgr::ChangePrice(Trader_OrderItem * oi,long long price,unsigned int depth_date,E15_QIF_Instrument * ins)
{
	if( oi->order.order->price == price )
	{
		oi->order.change_price = price;
		return ;
	}
	if( oi->order.change_price == price )
		return ;

	if( TradingTime_Continous != ins->info->product->is_trading )
		return;

	driver->close_today = 0;
	if(  (oi->task->TradingDay >=  depth_date)  &&  ins->info->product->close_today_flag )
		driver->close_today = 1;

	driver->ins = ins;
	driver->price = price;

	do
	{
		if( oi->order.order->order_day == 0 )
			break;
		if( oi->order.order->order_day == depth_date )
			break;

		//交易日切换，原来的订单已经无效，直接下新的订单即可
		m_fsm->HandleIntMsg(&oi->order, OrderMsg_CheckReOrder, oi->order.Order_Volume,driver);
		return;
	} while (0);

	m_fsm->HandleIntMsg(&oi->order, OrderMsg_ChangePrice, depth_date,driver);
}


int E15_OrderMgr::TradeTriger(E15_QIF_Instrument * ins,Trader_OrderItem * oi,int volume,long long price)
{
	driver->price = price;
	driver->volume = volume;

	driver->ins = ins;
	m_fsm->HandleIntMsg( &oi->order, OrderMsg_Trade, volume,driver);

	return oi->order.is_finish();
}


int E15_OrderMgr::OrderTriger(E15_QIF_Instrument * ins,Trader_OrderItem * oi,int order_vol,int trade_vol,int is_cancel)
{
	driver->ins = ins;
	if( trade_vol < oi->order.Trade_Volume )
		trade_vol = oi->order.Trade_Volume; //避免某些插件没有正确赋值，在完全成交情况下，该纠正是有用的。
	driver->volume = trade_vol;
	m_fsm->HandleIntMsg( &oi->order, OrderMsg_OrderFinish, is_cancel,driver);

	return oi->order.is_finish();
}

int E15_OrderMgr::OrderStatus(E15_QIF_Instrument * ins,Trader_OrderItem * oi,int order_vol,int traded_vol,long long price)
{
	if( oi->order.change_price == price )
	{
		m_fsm->HandleIntMsg( &oi->order, OrderMsg_OrderStatus,0,driver);
		return 0;
	}

	driver->price = oi->order.change_price;
	driver->volume = order_vol;
	m_fsm->HandleIntMsg( &oi->order, OrderMsg_OrderStatus,3,driver);
	return 0;
}
