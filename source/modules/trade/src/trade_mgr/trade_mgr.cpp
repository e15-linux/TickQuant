#include <string.h>

#include "E15_debug.h"
#include "instrument_mgr.h"

#include "trade_mgr.h"

#include "trade_instrument.h"
#include "position_instrument.h"
#include "order_item.h"
#include "order_mgr.h"

#include "trade_task.h"
#include "stock_msg.h"
#include "user_helper.h"
#include "user_handler.h"

#include "arbitrage.h"

Trade_Mgr::Trade_Mgr()
{
	m_day = 0;
	user = 0;

	memset(&pos,0,sizeof(pos) );

	callback.uuid = 0;
	callback.uuid_fmt = 0;
	callback.obj = 0; //方便快速关联
	callback.pos = 0;

	callback.direct = 0;//任务的方向，> 0 买多， < 0 卖空
	callback.open_price = 0;	//任务的开仓价格

	uuid.strategy_user = 0;
	uuid.day_time = 0;
	uuid.trade = 0;

	callback.uuid = &uuid;
	callback.pos = &pos;
	callback.uuid_fmt = "";

	vol_params.errmsg = &limit_errmsg;

}

Trade_Mgr::~Trade_Mgr()
{

}

//撤单失败
void Trade_Mgr::doRespAction(InstrumentUserDataBundle * item,E15_TIF_OrderData * ctp)
{
	user->data->log->Printf(0,"%s doRespAction order_id=%lu:%lu:%lu,status=%d,msg=%s\n",
			item->ins->nick_id,ctp->FrontID,ctp->SessionID,ctp->OrderRef,ctp->status,ctp->Msg()->c_str() );

	Trader_OrderItem * order = order_mgr.PeekOrder(ctp->sid);
	if( !order )
		return ;

	//撤单失败，需要等待继续撤
	Trader_UserTask * task = order->task;

	ReTryTask * re_try = new ReTryTask;
	re_try->uid = task->req.uuid;
	re_try->order_id[0] = ctp->order_id[0];
	re_try->order_id[1] = ctp->order_id[1];
	re_try->order_id[2] = ctp->order_id[2];
	re_try->tradingDay = m_day;
	re_try->is_timer_retry = 2;

	item->trade_obj->m_wait_cancel_order->PutTail(re_try);
}

//下单失败
void Trade_Mgr::doRespOrder(InstrumentUserDataBundle * item,E15_TIF_OrderData * ctp)
{
	user->data->log->Printf(0,"%s doRespOrder order_id=%lu:%lu:%lu,status=%d,msg=%s\n",
			item->ins->nick_id,ctp->FrontID,ctp->SessionID,ctp->OrderRef,ctp->status,ctp->Msg()->c_str() );

	Trader_OrderItem * order = order_mgr.PeekOrder(ctp->sid);
	if( !order )
	{
//		E15_Debug::Printf(0, "%s Trade_Mgr::doRespOrder %s %s\n",user->base.username,item->ins->nick_id,ctp->Msg()->c_str() );
		user->data->log->Printf(0, "Trade_Mgr::doRespOrder %s %s\n",item->ins->nick_id,ctp->Msg()->c_str() );
		return ;
	}
	Trader_UserTask * task = order->task;

	if (ctp->status == 0) //下单已经成功//通知对应的终端，下单任务已经成功处理(也可以不通知，等到成交后再通知)
		return ;

	const char * errmsg = ctp->Msg()->c_str();
	//下单失败，通知策略源
	if( ctp->open_close ) // 开仓
	{

/*
		E15_Debug::Printf(0,"%s %s:%s 开仓失败,Volume_Opened=%d,err=%s\n",
				user->base.username,item->ins->nick_id,order->task->uuid_fmt.c_str() ,
				task->pos.Volume_Opened,errmsg);
*/
		user->data->log->Printf(0,"%s:%s 开仓失败,Volume_Opened=%d,err=%s\n",
				item->ins->nick_id, order->task->uuid_fmt.c_str() ,
				task->pos.Volume_Opened,errmsg );

		order_mgr.OrderTriger(item->ins,order, ctp->VolumeTotalOriginal, ctp->VolumeTraded, 0);
		if( TradingTime_Continous != item->ins->info->product->is_trading ) //非交易时间
		{
			if( TryOpenAgain(item,task) )
				 return ;
		}
		if( strstr( errmsg,"不可以交易状态") || strstr( errmsg,"不是交易时间") )
		{
			if( TryOpenAgain(item,task) )
				 return ;
		}

		if(  task->pos.Volume_Opened == 0 )
		{
	        TradeTaskCallback * pcallback = &task->callback;
			if( task->ar_ref )
			{
				task->ar_ref->OnOpenFailed(item->ins,&task->callback);
				pcallback = &callback;
			}

			user->module->triger->OnOpenFailed( user,item->ins->user_obj->app_ins,pcallback,ctp->Msg()->c_str() );
			if( !task->arbitrage)
				delete task;
		}
		return ;
	}

	//平仓
//	E15_Debug::Printf(0,"%s %s:%s 平仓失败 [%d:%s]\n",user->base.username,item->ins->nick_id,order->task->uuid_fmt.c_str() ,ctp->status,errmsg);
	user->data->log->Printf(0,"%s:%s 平仓失败 [%d:%s]\n",ctp->InstrumentID,order->task->uuid_fmt.c_str() ,ctp->status,errmsg);

	order_mgr.OrderTriger(item->ins,order, ctp->VolumeTotalOriginal, ctp->VolumeTraded, 0);

	do
	{
		if( strstr( errmsg,"不可以交易状态") || strstr( errmsg,"不是交易时间") )
		{
			//兼容融航子账户系统，
			Trader_UserTask * task = order->task;
			order->Remove();
			TryCloseAgain(item,task);
			delete order;
			return ;
		}
		if( strstr(errmsg,"自成交" ) )
		{
			//风控提示的自成交，则需要继续下单
			order->Remove();
			doClose(item,task,order->order.order->OrderMode,0,0,order->order.order->price);
			delete order;
			return ;
		}
		if( TradingTime_Continous != item->ins->info->product->is_trading  ) //非交易时间
		{
			Trader_UserTask * task = order->task;
			order->Remove();
			TryCloseAgain(item,task);
			delete order;
			return ;
		}
	}while(0);

	int del_task_flag = 0;

	if(  ctp->is_pos_over ) //仓位不足,一般是第三方进行了平仓，需要把任务删除掉
	{
		user->module->triger->Printf(0,"%s %s:%s 平仓仓位不足 [%d:%s]\n",user->base.username,ctp->InstrumentID,order->task->uuid_fmt.c_str() ,ctp->status,errmsg);
		user->data->log->Printf(0,"%s:%s 平仓仓位不足 [%d:%s]\n",ctp->InstrumentID,order->task->uuid_fmt.c_str() ,ctp->status,errmsg );

		//仓位不足,一般是第三方进行了平仓，需要把任务删除掉
		task->pos.Volume_Closed = task->pos.Volume_Opened;
		task->pos.task_close_price = order->order.order->price;

		UpdateTaskClose(task,item->ins->depth->base.nTradeDay,item->ins->depth->base.nTime);

		//user->module->triger->OnCloseTrade(user, ins, price, Trade_Volume, task)

		user->trade->trade_record->Write(); //刷写交易记录数据库

	}

	CheckOrderFinish(item,order,0,ctp->is_cancel);

	return ;
}


//下单的状态报告
void Trade_Mgr::doRtnOrder(InstrumentUserDataBundle * item,E15_TIF_OrderData * ctp,Trader_OrderItem * order)
{
	if( order->task->bundle != item )
	{
		user->data->log->Printf(0,"doRtnOrder(%s) 未找到订单[front:session:ref] = [%d:%d:%d],  [exchange:sysid]=[%s,%s]\n",
				item->ins->nick_id,ctp->sid[0], ctp->sid[1], ctp->sid[2],ctp->ExchangeID()->c_str(),ctp->OrderSysID()->c_str());
		return ;
	}

	do
	{
		if( !order->in_cancel )
			break; //当前不在撤单中

		//撤单中，如果当前订单还在队列中，则可能是同步问题造成撤单失败，需要继续撤单
		if( ctp->is_finish )
			break;
		if( TradingTime_Continous != item->ins->info->product->is_trading  )
			break;
			//还在挂单队列中，需要继续发送撤单
/*		if( ctp->OrderSysID()->Length() == 0 ) //已经有OrderSysID的情况下，才进行
			order->ReqCancel( user->broke.m_trade,ctp->InstrumentID);*/

	}while(0);

	if( !order->order.exchange_sys && ctp->OrderSysID()->Length() > 0 )
	{
		order->order.order->ExchangeID()->Memcpy(ctp->ExchangeID()->c_str(), ctp->ExchangeID()->Length());
		order->order.order->OrderSysID()->Memcpy(ctp->OrderSysID()->c_str(), ctp->OrderSysID()->Length());

		order->order.exchange_sys = 1;

//		key.Sprintf("%s-%s",item->ins->info->exchange,ctp->OrderSysID()->c_str());
		//item->trade_obj->hash_ctp->SetAtSI(order,key.c_str(),0);
		item->trade_obj->hash_ctp->SetAtSI(order,ctp->OrderSysID()->c_str(),item->ins->info->product->exchange_id);

/*		E15_Debug::Printf(0,"%s doRtnOrder(%s) hash_key = %s\n",
				user->base.username,
				ctp->InstrumentID,
				key.c_str() );*/
	}

	if( order->order.Trade_Volume > ctp->VolumeTraded )
	{
/*
		E15_Debug::Printf(0,"!-!-!-!-! %s doRtnOrder(%s) [front:session:ref] = [%d:%d:%d],  [exchange:sysid]=[%s,%s] order=%p task=%s is_finish=%d,t>v(%d|%d)\n",
				user->base.username,
				item->ins->nick_id,ctp->sid[0], ctp->sid[1], ctp->sid[2],
				ctp->ExchangeID()->c_str(),ctp->OrderSysID()->c_str() ,
				order ,order->task->uuid_fmt.c_str(),ctp->is_finish,order->order.Trade_Volume ,ctp->VolumeTraded);
*/
		user->data->log->Printf(0,"!-!-!-!-!doRtnOrder(%s) [front:session:ref] = [%d:%d:%d],  [exchange:sysid]=[%s,%s] order=%p,task=%s  is_finish=%d,t>v(%d|%d)\n",
				item->ins->nick_id,ctp->sid[0], ctp->sid[1], ctp->sid[2],
				ctp->ExchangeID()->c_str(),ctp->OrderSysID()->c_str(),
				order ,order->task->uuid_fmt.c_str() ,ctp->is_finish,order->order.Trade_Volume ,ctp->VolumeTraded);
		return ;
	}

/*	E15_Debug::Printf(0,"%s doRtnOrder(%s) [front:session:ref] = [%d:%d:%d],  [exchange:sysid]=[%s,%s] order=%p task=%s is_finish=%d\n",
			user->base.username,
			item->ins->nick_id,ctp->sid[0], ctp->sid[1], ctp->sid[2],
			ctp->ExchangeID()->c_str(),ctp->OrderSysID()->c_str() ,
			order ,order->task->uuid_fmt.c_str(),ctp->is_finish);*/
	user->data->log->Printf(0,"doRtnOrder(%s) [front:session:ref] = [%d:%d:%d],  [exchange:sysid]=[%s,%s] order=%p,task=%s  is_finish=%d\n",
			item->ins->nick_id,ctp->sid[0], ctp->sid[1], ctp->sid[2],
			ctp->ExchangeID()->c_str(),ctp->OrderSysID()->c_str(),
			order ,order->task->uuid_fmt.c_str() ,ctp->is_finish);

	if( ctp->is_cancel && order->cancel_flag )//主动发起的撤单
	{
		user->module->triger->OnCancel(user, item->ins->user_obj->app_ins, &order->task->callback );
	}

	if( ctp->is_finish )
	{
		order_mgr.OrderTriger(item->ins,order, ctp->VolumeTotalOriginal, ctp->VolumeTraded, ctp->is_cancel );

		if( ctp->is_reject )
		{
			user->module->triger->Printf(0,"%s 报单被拒绝::%s\n",user->base.username,ctp->Msg()->c_str() );
			user->data->log->Printf(0,"报单被拒绝::%s\n",ctp->Msg()->c_str() );
			CheckOrderFinish(item,order,1,ctp->is_cancel);
		}
		else
			CheckOrderFinish(item,order,0,ctp->is_cancel);
	}
	else
	{
		if( ctp->is_cancel  )//主动发起的撤单
		{
			if( TradingTime_Continous != item->ins->info->product->is_trading ) 
			{
				//需要等交易时间到了后再发起撤单
				ReTryTask * re_try = new ReTryTask;
				re_try->uid = order->task->req.uuid;
				re_try->order_id[0] = ctp->order_id[0];
				re_try->order_id[1] = ctp->order_id[1];
				re_try->order_id[2] = ctp->order_id[2];
				re_try->tradingDay = m_day;
				re_try->is_timer_retry = 2;
			
				item->trade_obj->m_wait_cancel_order->PutTail(re_try);
				return;
			}	
		}
		order_mgr.OrderStatus(item->ins,order,ctp->VolumeTotalOriginal, ctp->VolumeTraded, ctp->price );
	}
}

void Trade_Mgr::doRtnTrade(InstrumentUserDataBundle * item,E15_TIF_TradeData * ctp)
{
	//有可能是任务平仓，也可能是其系统交易或者没有任务关系的历史仓位交易
	Trader_OrderItem * order = (Trader_OrderItem *)item->trade_obj->hash_ctp->LookupSI(ctp->OrderSysID()->c_str(),item->ins->info->product->exchange_id);
	if( !order )
		order = order_mgr.PeekOrder(ctp->sid); //先收到trade,再收到order的情况

	if( order )
	{
		//避免外盘服务器不带该标志
		ctp->open_close = order->order.order->open_close;
	}
	UpdateHistory(item,ctp,m_day,order ); //更新持仓信息,用于计算资金

	if( item->trade_obj->history )
		item->trade_obj->OpenInterest = item->trade_obj->position.pre.volume_buy + item->trade_obj->position.pre.volume_sell + item->trade_obj->position.today.volume_buy + item->trade_obj->position.today.volume_sell;
	else
		item->trade_obj->OpenInterest = 0;

	do
	{
		if( item->trade_obj->need_subscribe )
			break;
		if( item->trade_obj->OpenInterest == 0 )
			break;
		item->trade_obj->need_subscribe = 1;
		if( !user->broke.m_quote )
			break;

		user->broke.m_quote->SubscribeMarketData(item->ins->info->base->id,&item->ins->info->product->exchange_info);
	}while(0);

/*	if( order )
	{
		E15_Debug::Printf(0,"%s RtnTrade(%s) [front:session:ref] = [%d:%d:%d],  [exchange:sysid]=[%s,%s] Lookup order=%p\n",
				user->base.username,
				item->ins->nick_id,ctp->sid[0], ctp->sid[1], ctp->sid[2],ctp->ExchangeID()->c_str(),ctp->OrderSysID()->c_str() , order );
	}*/

	user->data->log->Printf(0,"RtnTrade(%s) [front:session:ref] = [%d:%d:%d],  [exchange:sysid]=[%s,%s] Lookup order=%p\n",
			item->ins->nick_id,ctp->sid[0], ctp->sid[1], ctp->sid[2],ctp->ExchangeID()->c_str(),ctp->OrderSysID()->c_str() , order );

	if( !order )
	{
		user->trade->trade_record->RecordTrade(item->ins->nick_id,0,
			ctp->date,ctp->TradingTime,
			ctp->ExchangeID()->c_str(), ctp->TradeID()->c_str(),
			ctp->Direction,ctp->open_close,	ctp->price, ctp->volume);

		if( item->ins->user_obj->app_ins )
		{
			if( ctp->open_close )
			{
				user->module->triger->OnOpenTrade( user,item->ins->user_obj->app_ins,&item->trade_obj->position,ctp->Direction,ctp->price, ctp->volume,&callback);
			}
			else
				user->module->triger->OnCloseTrade( user,item->ins->user_obj->app_ins,&item->trade_obj->position,ctp->Direction,ctp->price, ctp->volume,&callback);
		}
		//对于有跟单的情况
		if( user->followed < 1 )
			return ;
		//跟单下单
		if( ctp->open_close )
			user->module->doFollowedOpen(user,item->ins, user->followed * ctp->volume,ctp->Direction);
		else
			user->module->doFollowedClose(user,item->ins, user->followed * ctp->volume,-ctp->Direction);
		return ;
	}
	//成交回报，更新持仓信息
	Trader_UserTask * task = order->task;
	order_mgr.TradeTriger(item->ins,order, ctp->volume,ctp->price);

	if( !order )
	{//外盘无此标志
		if( !user->broke.m_trade->IsSupportBullAndBearPos() )
		{
			//外盘，切换开平标志
			if( task->req.Direct != ctp->Direction  )
				ctp->open_close = 0; //
			else
				ctp->open_close = 1; //开仓
		}
	}

	RecordTrade(task,ctp);

	if( ctp->open_close == 0 ) //平仓
	{
		//平仓处理
		do
		{
			if( task->req.Direct > 0 )
				user->trade->statistic.total.buy += ctp->volume;
			else
				user->trade->statistic.total.sell += ctp->volume;


			if( !task )
				break;
			if( task->req.Direct > 0 )
				user->trade->statistic.plugin.buy += ctp->volume;
			else
				user->trade->statistic.plugin.sell += ctp->volume;

			TradeTaskCallback * pcallback = &task->callback;
			if( task->ar_ref )
				pcallback = &callback;

			if( item->ins->user_obj->app_ins )
				user->module->triger->OnCloseTrade( user,item->ins->user_obj->app_ins,&item->trade_obj->position,ctp->Direction, ctp->price, ctp->volume,pcallback);
			if( task->ar_ref )
				task->ar_ref->OnCloseTrade(item->ins, ctp->price, ctp->volume, &task->callback);
		}while(0);

		user->module->doFollowedClose(user,item->ins, user->followed * ctp->volume,-ctp->Direction);

		CheckTradeClose(item,task,ctp,order);
		return ;
	}

	//开仓处理
	UpdatePosition(item,task,ctp,order);

	do
	{
		if( !task )
			break;
		TradeTaskCallback * pcallback = &task->callback;
		if( task->ar_ref )
		{
			pcallback = &callback;
		}

		if( item->ins->user_obj->app_ins )
			user->module->triger->OnOpenTrade( user,item->ins->user_obj->app_ins,&item->trade_obj->position,ctp->Direction,ctp->price, ctp->volume,pcallback);
		if( task->ar_ref )
			task->ar_ref->OnOpenTrade(item->ins, ctp->price, ctp->volume, &task->callback);
	}while(0);

	user->module->doFollowedOpen(user,item->ins, user->followed * ctp->volume,ctp->Direction);

	CheckOpenFinish(item,task); //检查开仓任务是否完成
	task->TradingDay = ctp->date;
	UpdateTaskOpen(task);
}


void Trade_Mgr::UpdateTaskOpen(Trader_UserTask * task)
{
	user->trade->trade_record->UpdateOpen(task->bundle->ins->nick_id,&task->req.uuid,m_day,task->pos.task_open_price,task->pos.Volume_Opened);
}

void Trade_Mgr::UpdateTaskClose(Trader_UserTask * task ,unsigned int nDate,unsigned int nTime)
{
	user->trade->trade_record->UpdateClose(task->bundle->ins->nick_id,&task->req.uuid,task->pos.task_close_price,task->pos.Volume_Closed,nDate,nTime,-1);
}

void Trade_Mgr::RecordTask(Trader_UserTask * task)
{
	user->trade->trade_record->RecordTask(task->bundle->ins->nick_id,task->bundle->ins->info->product->Multiple,task->bundle->ins->info->product->price_tick,&task->req,task->TradingDay);
}

void Trade_Mgr::RecordTrade(Trader_UserTask *task,E15_TIF_TradeData * ctp)
{
	user->trade->trade_record->RecordTrade(task->bundle->ins->nick_id,&task->req.uuid,
		ctp->date,ctp->TradingTime,
		ctp->ExchangeID()->c_str(), ctp->TradeID()->c_str(),
		ctp->Direction,ctp->Direction == task->req.Direct,	ctp->price, ctp->volume);
}


void Trade_Mgr::CheckOrderFinish(InstrumentUserDataBundle * item,Trader_OrderItem * order,int is_reject,int is_cancel)
{
	if( !order->order.is_finish() )
		return ;
	if( order->order.order->open_close > 0 )
		CheckOpenOrderFinish(item,order,is_reject,is_cancel);
	else
		CheckCloseOrderFinish(item,order,is_reject,is_cancel);
}

void Trade_Mgr::CheckOpenOrderFinish(InstrumentUserDataBundle * item,Trader_OrderItem * order,int is_reject ,int is_cancel)
{
	if( !order->task->pos.open_complete )
		return ;

	Trader_UserTask * task = order->task;

	if(  order->task->pos.Volume_Opened == 0 ) //开仓失败
	{
		user->module->price_str[0].FormatPrice(order->order.order->price, item->ins->info->product->magnification, item->ins->info->product->rounded);

/*
		E15_Debug::Printf(0,"%s %s:%s 开仓(price=%s,dir=%d)  未成交\n",
				user->base.username,
				item->ins->nick_id,order->task->uuid_fmt.c_str(),
				user->module->price_str[0].c_str(),order->task->req.Direct);
*/
		user->data->log->Printf(0,"%s:%s 开仓(price=%s,dir=%d)  未成交\n",
				item->ins->nick_id,order->task->uuid_fmt.c_str(),
				user->module->price_str[0].c_str(),order->task->req.Direct);

        if( is_reject &&  TradingTime_Continous != item->ins->info->product->is_trading  )
		{
			if( TryOpenAgain(item,task) )
				 return ;
		}

        TradeTaskCallback * pcallback = &task->callback;
		if( task->ar_ref )
		{
			task->ar_ref->OnOpenFailed(item->ins,&task->callback);
			pcallback = &callback;
		}
        user->module->triger->OnOpenFailed( user,item->ins->user_obj->app_ins,pcallback,"");

        if( !task->arbitrage)
		{
        	delete task;
		}	
		return ;
	}

	delete task->open_order;
	task->open_order = 0;

	user->module->price_str[0].FormatPrice(task->pos.task_open_price, item->ins->info->product->magnification, item->ins->info->product->rounded);
	user->module->price_str[1].FormatPrice(task->pos.task_close_price, item->ins->info->product->magnification, item->ins->info->product->rounded);
	user->module->price_str[2].FormatPrice(task->callback.open_price, item->ins->info->product->magnification, item->ins->info->product->rounded);

/*
	E15_Debug::Printf(0,"%s 开仓(id=%s:%s,price=%s,dir=%d)  完成 (%u/%u),开仓均价%s,平仓均价 %s\n",
			user->base.username,
			item->ins->nick_id,task->uuid_fmt.c_str(),
			user->module->price_str[2].c_str(),task->req.Direct,
		task->pos.Volume_Opened,task->pos.Task_Volume,user->module->price_str[0].c_str(),user->module->price_str[1].c_str() );
*/

	user->data->log->Printf(0,"开仓(id=%s:%s,price=%s,dir=%d)  完成 (%u/%u),开仓均价%s,平仓均价 %s\n",
			item->ins->nick_id,task->uuid_fmt.c_str(),
			user->module->price_str[2].c_str(),task->req.Direct,
		task->pos.Volume_Opened,task->pos.Task_Volume,user->module->price_str[0].c_str(),user->module->price_str[1].c_str() );

    TradeTaskCallback * pcallback = &task->callback;
	if( task->ar_ref )
	{
		pcallback = &callback;
	}
	user->module->triger->OnOpenFinish(user, item->ins->user_obj->app_ins, pcallback);
	user->trade->trade_record->Write();
	//开仓完成

	//如果有挂起的平仓任务
	DelayOrder * delay = (DelayOrder *)task->delay_order->RemoveHead(0);

	if( task->ar_ref )
	{
		task->ar_ref->OnOpenFinish(item->ins,&task->callback);
	}

	if( !delay )
		return ;

	doClose(item,task,delay->trade_mode,delay->index,delay->volume,delay->price);

	delete delay;
}

void Trade_Mgr::CheckCloseOrderFinish(InstrumentUserDataBundle * item,Trader_OrderItem * order,int is_reject ,int is_cancel )
{
	if( !order )
		return ;

	Trader_UserTask * task = order->task;

	if( order->order.Finish_Volume <= 0 ) //平仓失败
	{
		//操作结束，不需要等RtnTrade
		user->module->price_str[0].FormatPrice(order->order.order->price, item->ins->info->product->magnification, item->ins->info->product->rounded);
		if( !is_cancel )
		{
			user->module->triger->Printf(0,"%s %s:%s 平仓(price=%s,dir=%d)  未成交\n",
					user->base.username,
					item->ins->nick_id,task->uuid_fmt.c_str(),
					user->module->price_str[0].c_str(),order->task->req.Direct);

			user->data->log->Printf(0,"%s:%s 平仓(price=%s,dir=%d)  未成交\n",
					item->ins->nick_id,task->uuid_fmt.c_str(),
					user->module->price_str[0].c_str(),order->task->req.Direct);
		}
		else
		{
			user->module->triger->Printf(0,"%s %s:%s 平仓(price=%s,dir=%d) 被取消\n",
					user->base.username,
					item->ins->nick_id,task->uuid_fmt.c_str(),
					user->module->price_str[0].c_str(),order->task->req.Direct);

			user->data->log->Printf(0,"%s:%s 平仓(price=%s,dir=%d) 被取消\n",
					item->ins->nick_id,task->uuid_fmt.c_str(),
					user->module->price_str[0].c_str(),order->task->req.Direct);
		}

		delete order ;
		//被拒绝的要等待开盘后重新下单(张跌停的也需要)
		do
		{
			if( is_reject )
			{
				//被拒绝，（一般是过了交易时间造成）下一个交易日再下单
				TryCloseAgain(item,task);
				//其它被拒绝原因，可能需要手动干预
				break;
			}

			//未成交撤单
			if( order->order.order->OrderMode )
				break; //挂单
/*
			if( is_cancel )
				break;	//被撤单，则不再继续平仓
*/
			//不成即撤

			//如果是胀跌停造成，则不再频繁下单
			long long order_price = Build_OrderPrice(m_day,item,0, -task->req.Direct,2,40 );

			if( order_price != order->order.order->price)
			{
				doClose(item,task,0,0,0,order_price);
				break;
			}
			//价格如果与上一次相同且已经是涨跌停，则不再继续平仓
			if( task->req.Direct > 0 )
			{
				//多仓，卖平时如果已经跌停，则平仓会失败
				if( order_price == item->ins->depth->base.dyn.LowerLimitPrice )
				{
					//这种等
					user->module->triger->Printf(0, "!!!!!!!!!!!!!!%s %s %s 平多仓失败,当前价格跌停,不再继续平仓\n",user->base.username,item->ins->nick_id,task->uuid_fmt.c_str());
					TryCloseAgain(item,task);
					user->data->log->Printf(0, "!!!!!!!!!!!!!! %s %s 平多仓失败,当前价格跌停,开板后继续平仓\n",item->ins->nick_id,task->uuid_fmt.c_str());
					break;
				}
			}
			else
			{
				if( order_price == item->ins->depth->base.dyn.UpperLimitPrice )
				{
					TryCloseAgain(item,task);
					user->module->triger->Printf(0, "!!!!!!!!!!!!!!%s %s %s 平空仓失败,当前价格涨停,不再继续平仓\n",user->base.username,item->ins->nick_id,task->uuid_fmt.c_str());
					user->data->log->Printf(0, "!!!!!!!!!!!!!! %s %s 平空仓失败,当前价格涨停，开板后继续平仓\n",item->ins->nick_id,task->uuid_fmt.c_str());
					break;
				}
			}
			//继续平仓
			doClose(item,task,0,0,0,order_price);
		}while(0);

		DelayOrder * delay = (DelayOrder *)task->delay_order->RemoveHead(0);

		if( !delay )
			return ;

		doClose(item,task,delay->trade_mode,delay->index,delay->volume,delay->price);

		delete delay;

		return ;
	}

	//检查是否已经完全平仓完成
	if( order->order.Order_Volume > order->order.Trade_Volume )
	{
		//未完全成交，继续下单		//只有对价扫单这样处理
		//fuck
		if( order->order.order->OrderMode == 0 ) //不成即撤
		{
			doClose(item,task,0,0,order->order.Order_Volume - order->order.Trade_Volume);
			delete order;
			return ;
		}
	}

	delete order;

	if( task->order_list->Count() > 0 )
		return ;

	if( CheckCloseFinish(item,task,1) )
		return ;

	DelayOrder * delay = (DelayOrder *)task->delay_order->RemoveHead(0);

	if( !delay )
		return ;

	doClose(item,task,delay->trade_mode,delay->index,delay->volume,delay->price);

	delete delay;
}

void Trade_Mgr::CheckTradeClose(InstrumentUserDataBundle * item,Trader_UserTask * task,E15_TIF_TradeData *ctp,Trader_OrderItem * order)
{
	if( ctp->open_close )
		return ;

	UpdatePosition(item,task,ctp,order);
	UpdateTaskClose(task,item->ins->depth->base.nTradeDay,item->ins->depth->base.nTime);

	do
	{
		if( !order )
			break;
		//检查任务是否已经开平结束
		if( task->pos.Volume_Opened > task->pos.Volume_Closed )
		{
			user->module->price_str[0].FormatPrice(task->pos.task_open_price, item->ins->info->product->magnification, item->ins->info->product->rounded);
			user->module->price_str[1].FormatPrice(task->pos.task_close_price, item->ins->info->product->magnification, item->ins->info->product->rounded);
			user->module->price_str[2].FormatPrice(task->callback.open_price, item->ins->info->product->magnification, item->ins->info->product->rounded);

			user->module->triger->Printf(0,"!!!!!!!%s 任务(id=%s:%s,price=%s,dir=%d)  交易进度(%u/%u/%u/%u),开仓均价%s,平仓均价 %s\n",
					user->base.username,
					item->ins->nick_id,task->uuid_fmt.c_str(),
					user->module->price_str[2].c_str(),task->req.Direct,
					task->pos.Task_Volume,task->pos.Volume_Opened,task->pos.Volume_Closed,task->pos.Volume_Closing,user->module->price_str[0].c_str(),user->module->price_str[1].c_str());
			user->data->log->Printf(0,"!!!!!!! 任务(id=%s:%s,price=%s,dir=%d)  交易进度(%u/%u/%u/%u),开仓均价%s,平仓均价 %s\n",
					item->ins->nick_id,task->uuid_fmt.c_str(),
					user->module->price_str[2].c_str(),task->req.Direct,
					task->pos.Task_Volume,task->pos.Volume_Opened,task->pos.Volume_Closed,task->pos.Volume_Closing,user->module->price_str[0].c_str(),user->module->price_str[1].c_str());
		}

		if( !order->order.is_finish() )
			break ;

		CheckCloseOrderFinish(item,order);
	}while(0);

}

void Trade_Mgr::CheckOpenFinish(InstrumentUserDataBundle * item,Trader_UserTask * task,int trade_driver)
{
	user->module->price_str[0].FormatPrice(task->pos.task_open_price, item->ins->info->product->magnification, item->ins->info->product->rounded);
	user->module->price_str[1].FormatPrice(task->pos.task_close_price, item->ins->info->product->magnification, item->ins->info->product->rounded);
	user->module->price_str[2].FormatPrice(task->callback.open_price, item->ins->info->product->magnification, item->ins->info->product->rounded);

	if( !task->is_open_finish() )
	{
		if( !trade_driver )
			return ;
/*
		E15_Debug::Printf(0,"%s 开仓(id=%s:%s,price=%s,dir=%d)  进度(%u/%u),开仓均价%s,平仓均价 %s\n",
				user->base.username,
				item->ins->nick_id,task->uuid_fmt.c_str(),
				user->module->price_str[2].c_str() ,task->req.Direct,
			task->pos.Volume_Opened,task->pos.Task_Volume,user->module->price_str[0].c_str(),user->module->price_str[1].c_str() );
*/
		user->data->log->Printf(0,"开仓(id=%s:%s,price=%s,dir=%d)  进度(%u/%u),开仓均价%s,平仓均价 %s\n",
				item->ins->nick_id,task->uuid_fmt.c_str(),
				user->module->price_str[2].c_str() ,task->req.Direct,
			task->pos.Volume_Opened,task->pos.Task_Volume,user->module->price_str[0].c_str(),user->module->price_str[1].c_str() );

		return ;
	}

/*
	E15_Debug::Printf(0,"%s 开仓(id=%s:%s,price=%s,dir=%d)  完成 (%u/%u),开仓均价%s,平仓均价 %s\n",
			user->base.username,
			item->ins->nick_id,task->uuid_fmt.c_str(),
			user->module->price_str[2].c_str() ,task->req.Direct,
		task->pos.Volume_Opened,task->pos.Task_Volume,user->module->price_str[0].c_str(),user->module->price_str[1].c_str() );
*/
	user->data->log->Printf (0,"开仓(id=%s:%s,price=%s,dir=%d)  完成 (%u/%u),开仓均价%s,平仓均价 %s\n",
			item->ins->nick_id,task->uuid_fmt.c_str(),
			user->module->price_str[2].c_str() ,task->req.Direct,
		task->pos.Volume_Opened,task->pos.Task_Volume,user->module->price_str[0].c_str(),user->module->price_str[1].c_str() );

    TradeTaskCallback * pcallback = &task->callback;
	if( task->ar_ref )
	{
		pcallback = &callback;
	}

	if( item->ins->user_obj->app_ins )
		user->module->triger->OnOpenFinish(user, item->ins->user_obj->app_ins,pcallback);

	user->trade->trade_record->Write();

	delete task->open_order;
	task->open_order = 0;
	DelayOrder * delay = (DelayOrder *)task->delay_order->RemoveHead(0);
	if( task->ar_ref )
	{
		task->ar_ref->OnOpenFinish(item->ins,&task->callback);
	}

	//开仓完成
	if( !delay )
		return ;

	doClose(item,task,delay->trade_mode,delay->index,delay->volume,delay->price);

	delete delay;
}

int Trade_Mgr::CheckCloseFinish(InstrumentUserDataBundle * item,Trader_UserTask * task,int trade_driver)
{
	if( task->is_close_finish() )
		return 0;
	if( !task->pos.open_complete )
		return 0;

	if( task->order_list->Count() > 0 )
		return 0;

	if( task->pos.Volume_Opened > task->pos.Volume_Closed )
		return 0;

	//所有仓位已平，该交易任务完成
	//计算盈亏+手续费,记录
	//删除该任务
	user->module->price_str[0].FormatPrice(task->pos.task_open_price, item->ins->info->product->magnification, item->ins->info->product->rounded);
	user->module->price_str[1].FormatPrice(task->pos.task_close_price, item->ins->info->product->magnification, item->ins->info->product->rounded);
	user->module->price_str[2].FormatPrice(task->callback.open_price, item->ins->info->product->magnification, item->ins->info->product->rounded);

/*
	E15_Debug::Printf(0,"%s 任务(id=%s:%s,price=%s,dir=%d)  交易完结(%u/%u),开仓均价%s,平仓均价 %s\n",
			user->base.username,
			item->ins->nick_id,task->uuid_fmt.c_str(),
			user->module->price_str[2].c_str(),task->req.Direct,
			task->pos.Volume_Opened,task->pos.Task_Volume,user->module->price_str[0].c_str(),user->module->price_str[1].c_str());
*/
	long long profit = 0;
	if( task->req.Direct > 0 )
	{
		profit = task->pos.task_close_price - task->callback.open_price ;
	}
	else
	{
		profit = task->callback.open_price - task->pos.task_close_price ;
	}

	profit = profit*item->ins->info->product->Multiple*task->pos.Volume_Closed / item->ins->info->product->magnification;

	user->data->log->Printf (0,"任务(id=%s:%s,price=%s,dir=%d)  交易完结(%u/%u),开仓均价%s,平仓均价 %s , 盈亏 = %lld\n",
			item->ins->nick_id,task->uuid_fmt.c_str(),
			user->module->price_str[2].c_str(),task->req.Direct,
			task->pos.Volume_Opened,task->pos.Task_Volume,user->module->price_str[0].c_str()
			,user->module->price_str[1].c_str(),profit);

	task->pos.close_complete = 1;

	item->trade_obj->hash_user->Remove3(task->req.uuid.strategy_user,task->req.uuid.day_time,task->req.uuid.trade);

    TradeTaskCallback * pcallback = &task->callback;
	if( task->ar_ref )
		pcallback = &callback;

	if( item->ins->user_obj->app_ins )
		user->module->triger->OnTaskFinish( user,item->ins->user_obj->app_ins,pcallback );
	if( !task->arbitrage)
		delete task;
	else if( task->ar_ref )
		task->ar_ref->OnTaskFinish(item->ins,&task->callback);
	return 1;
}

int Trade_Mgr::CheckPositionForTask(InstrumentUserDataBundle * item,Trader_UserTask * task,int volume)
{
	if( !task )
		return 0;

	if( !item->trade_obj->history )
		return 0;

	if( item->ins->info->product->close_today_flag )
	{
		//区分平今和平昨
		if( task->TradingDay >=  m_day )
		{
			//任务为今仓
			//查看今仓是否足够
			if( task->req.Direct > 0 )
			{
				if( volume > item->trade_obj->position.today.volume_buy )
					return 0;
				return 1;
			}
			if( volume > item->trade_obj->position.today.volume_sell )
				return 0;
			return 1;
		}
		//任务为昨仓
		//检查昨仓是否足够
		if( task->req.Direct > 0 )
		{
			if( volume > item->trade_obj->position.pre.volume_buy )
				return 0;
			return 1;
		}
		if( volume > item->trade_obj->position.pre.volume_sell )
			return 0;
		return 1;
	}

	if( task->req.Direct > 0 )
	{
		if( volume > (item->trade_obj->position.pre.volume_buy + item->trade_obj->position.today.volume_buy ) )
			return 0;
		return 1;
	}
	if( volume > (item->trade_obj->position.pre.volume_sell + item->trade_obj->position.today.volume_sell) )
		return 0;
	return 1;
}

long long Build_OrderPrice(unsigned int & day,InstrumentUserDataBundle * item,long long price,int direct,int trade_mode,int tick )
{
	if( item->ins->depth->base.nTradeDay > day )
		day = item->ins->depth->base.nTradeDay;

	if( trade_mode == 2 || price == 0 )
	{
		if( item->ins->info->product->exchange_id > FUTURE_HK_ )
		{
			if( tick > 12 ) //美债的报价不能笔当前价超过16tick,所有对所有外盘，统一限制在12tick以内
				tick = 12;
		}
		if( direct <  0 )
		{
			if(item->ins->depth->base.nTradeDay == day)
				price = item->ins->depth->base.bid_ask.Bid -item->ins->info->product->price_tick*tick;
			else
				price = item->ins->depth->base.dyn.LowerLimitPrice;
		}
		else
		{
			if(item->ins->depth->base.nTradeDay == day)
				price =item->ins->depth->base.bid_ask.Ask +item->ins->info->product->price_tick*tick;
			else
				price =item->ins->depth->base.dyn.UpperLimitPrice;
		}
	}

	if( item->ins->depth->base.nTradeDay )
	{
		if( item->ins->depth->base.dyn.LowerLimitPrice != 0 )
		{
			if( price < item->ins->depth->base.dyn.LowerLimitPrice )
				price = item->ins->depth->base.dyn.LowerLimitPrice;
		}
		if( item->ins->depth->base.dyn.UpperLimitPrice != 0 )
		{
			if( price > item->ins->depth->base.dyn.UpperLimitPrice )
				price = item->ins->depth->base.dyn.UpperLimitPrice;
		}
	}

	return price;
}

long long Build_OrderPrice(unsigned int & day,InstrumentUserDataBundle * item,TradeTaskRequest2 * req)
{
	if( item->ins->ar_info )
		return req->order_price;

	long long price = 0;

	if( item->ins->depth->base.nTradeDay > day )
		day = item->ins->depth->base.nTradeDay;

	price = req->order_price;

	if( price == 0 || req->trade_mode == 2 )
	{ //对手价下单
		if( req->Direct <  0 )
		{
			if( item->ins->depth->base.nTradeDay == day)
				price = item->ins->depth->base.bid_ask.Bid - item->ins->info->product->price_tick*5;
			else
				price = item->ins->depth->base.dyn.LowerLimitPrice;
		}
		else
		{
			if( item->ins->depth->base.nTradeDay == day)
				price = item->ins->depth->base.bid_ask.Ask + item->ins->info->product->price_tick*5;
			else
				price = item->ins->depth->base.dyn.UpperLimitPrice;
		}
	}

	if( item->ins->depth->base.dyn.LowerLimitPrice != 0 )
	{
		if( price < item->ins->depth->base.dyn.LowerLimitPrice )
			price = item->ins->depth->base.dyn.LowerLimitPrice;
	}
	if( item->ins->depth->base.dyn.UpperLimitPrice != 0 )
	{
		if( price > item->ins->depth->base.dyn.UpperLimitPrice )
			price = item->ins->depth->base.dyn.UpperLimitPrice;
	}

	return price;
}

void Trade_Mgr::UpdatePosition(InstrumentUserDataBundle * item,Trader_UserTask * task,E15_TIF_TradeData *ctp,Trader_OrderItem 	* order)
{
	if( !order )
		return;

	Trader_Position * position = 0;
	position = (Trader_Position *) task->position->Head(0);

	while(position)
	{
		if( position->date == ctp->date && ctp->TradeID()->Equal(position->TradeID) )
		{ //同一交易
			//由于某些重传原因，该交易重复，直接丢弃
			user->module->triger->Printf(0,"%s RtnTrade(%s) [front:session:ref] = [%d:%d:%d],  [exchange:sysid]=[%s,%s],重复的TradeID=%s\n",
					user->base.username,
					item->ins->nick_id,ctp->sid[0], ctp->sid[1], ctp->sid[2],ctp->ExchangeID()->c_str(),ctp->OrderSysID()->c_str(),ctp->TradeID()->c_str());
			user->data->log->Printf(0,"RtnTrade(%s) [front:session:ref] = [%d:%d:%d],  [exchange:sysid]=[%s,%s],重复的TradeID=%s\n",
					item->ins->nick_id,ctp->sid[0], ctp->sid[1], ctp->sid[2],ctp->ExchangeID()->c_str(),ctp->OrderSysID()->c_str(),ctp->TradeID()->c_str());
			return;
		}
		position = (Trader_Position *)position->Next();
	}

	position = new Trader_Position;
	position->volume = ctp->volume;
	position->price = ctp->price;
	position->date = ctp->date;
	position->time = ctp->time;
	position->TradeID.Memcpy(ctp->TradeID()->c_str(), ctp->TradeID()->Length());

	task->position->PutTail(position);
}

int do_update_history_money(E15_TradeUserHelper * h,Trader_History * history,InstrumentUserDataBundle * item )
{
	if( !item->ins->depth->base.nPrice )
		return 0;

	h->PosProfit.total -= history->total;
	h->PosProfit.settlement -= history->settlement;
	h->Margin -= history->margin;

	history->total = (history->pos->today.sell_price - item->ins->depth->base.nPrice )*history->pos->today.volume_sell*item->ins->info->product->Multiple;
	history->total += (item->ins->depth->base.nPrice - history->pos->today.buy_price)*history->pos->today.volume_buy*item->ins->info->product->Multiple;

	history->total += (history->pos->pre.sell_price - item->ins->depth->base.nPrice )*history->pos->pre.volume_sell*item->ins->info->product->Multiple;
	history->total += (item->ins->depth->base.nPrice - history->pos->pre.buy_price)*history->pos->pre.volume_buy*item->ins->info->product->Multiple;
	//昨仓
	history->settlement = (item->ins->depth->fix.PreSettlementPrice - item->ins->depth->base.nPrice )*history->pos->pre.volume_sell *item->ins->info->product->Multiple;
	history->settlement += (item->ins->depth->base.nPrice - item->ins->depth->fix.PreSettlementPrice)*history->pos->pre.volume_buy *item->ins->info->product->Multiple;

	history->margin = item->ins->depth->fix.PreSettlementPrice * history->pos->pre.volume_sell*item->ins->info->product->Multiple * item->info.rate->margin->ShortMarginRatio ;
	history->margin += item->ins->depth->fix.PreSettlementPrice * history->pos->pre.volume_buy*item->ins->info->product->Multiple* item->info.rate->margin->LongMarginRatio;

	//今仓
	history->settlement += (history->pos->today.sell_price - item->ins->depth->base.nPrice )*history->pos->today.volume_sell*item->ins->info->product->Multiple;
	history->settlement += (item->ins->depth->base.nPrice - history->pos->today.buy_price)*history->pos->today.volume_buy*item->ins->info->product->Multiple;


	history->margin += item->ins->depth->base.nPrice * history->pos->today.volume_sell*item->ins->info->product->Multiple * item->info.rate->margin->ShortMarginRatio ;
	history->margin += item->ins->depth->base.nPrice  * history->pos->today.volume_buy*item->ins->info->product->Multiple* item->info.rate->margin->LongMarginRatio;

	h->PosProfit.total += history->total;
	h->PosProfit.settlement += history->settlement;
	h->Margin += history->margin;

	h->base.PosProfit.total = h->PosProfit.total / item->ins->info->product->magnification;
	h->base.PosProfit.settlement = h->PosProfit.settlement / item->ins->info->product->magnification;
	h->base.Margin = (h->Margin/1000000.0) / item->ins->info->product->magnification;

	h->base.money = h->base.Equity + h->charge - h->base.charge + h->base.PosProfit.settlement + h->base.profit - h->profit;

	return 1;
}

void Trade_Mgr::UpdateHistory(InstrumentUserDataBundle * item,E15_TIF_TradeData * trade,unsigned int trading_day,Trader_OrderItem * order)
{
	item->trade_obj->doUpdateHistory(item,trade,trading_day,user,order);
	if( !item->trade_obj->history )
	{
		item->trade_obj->position.volume.buy = 0;
		item->trade_obj->position.volume.sell = 0;
		item->trade_obj->position.volume.buy = 0;
		item->trade_obj->position.volume.sell = 0;
	}
	else
	{
		item->trade_obj->position.volume.buy = item->trade_obj->position.pre.volume_buy + item->trade_obj->position.today.volume_buy ;
		item->trade_obj->position.volume.sell = item->trade_obj->position.pre.volume_sell + item->trade_obj->position.today.volume_sell ;

		do_update_history_money(item->h->m_user,item->trade_obj->history,item);
	}

	if( !item->ins->user_obj->app_ins )
		return;
	item->trade_obj->position.callback = user->module->triger->OnPositionChange(user,item->ins->user_obj->app_ins,&item->trade_obj->position);
}


void Trade_Mgr::doOpen(InstrumentUserDataBundle * item,Trader_UserTask * task)
{
	if( !task->open_order )
		return ;
	task->callback.open_price = Build_OrderPrice(m_day,item,&task->req);
	task->pos.order_price = task->callback.open_price;
	order_mgr.Open(task->open_order, task->callback.open_price, task->pos.Task_Volume - task->pos.Volume_Opened,
			task->req.Direct, task->req.trade_mode,item->ins);

}

void Trade_Mgr::doClose(InstrumentUserDataBundle * item,Trader_UserTask * task,int trade_mode,unsigned int index,int volume,long long price)
{
	if( task->ar_trade )
	{
		task->ar_trade->CloseTask(price, trade_mode);
		return;
	}
	int volume_available = task->close_volume_available();
	if( volume <= 0 )
	{
		//如果开仓未完成，则挂一个延迟平仓任务
		int delay_flag = 0;
		if( task->open_order && !task->is_open_finish() )
		{
			//取消开仓
			order_mgr.Cancel(task->open_order,item->ins);
			delay_flag = 1;
		}
		Trader_OrderItem * order = (Trader_OrderItem * )task->order_list->Head(0);
		while( order )
		{
			delay_flag = 1;

			order_mgr.Cancel(order,item->ins);
			order = (Trader_OrderItem * )order->Next();
		}

		if( delay_flag )
		{
			DelayOrder * delay = new DelayOrder;
			delay->trade_mode = trade_mode;
			delay->index = index;
			delay->volume = volume;
			delay->price = price;

			task->delay_order->PutTail(delay);
			return ;
		}

		volume = volume_available;

	}

	do
	{
		//检测任务本身仓位是否足够（同一个任务分多次平仓的情况）
		if( volume >0 && volume <= volume_available)
			break;
		user->module->triger->Printf(0,"%s 任务id [%s:%s] 平仓请求错误，仓位不足%d [开=%d,平=%d,挂=%d]\n",item->ins->nick_id,task->uuid_fmt.c_str(),
				user->base.username,
				volume,task->pos.Volume_Opened,task->pos.Volume_Closed,task->pos.Volume_Closing
				);
		user->data->log->Printf(0,"任务id [%s:%s] 平仓请求错误，仓位不足 [开=%d,平=%d,挂=%d]\n",item->ins->nick_id,task->uuid_fmt.c_str(),
				task->pos.Volume_Opened,task->pos.Volume_Closed,task->pos.Volume_Closing);
		return ;
	}while(0);


	do
	{
		//检测当前账户仓位是否足够(防止由于第三方软件操作后引起的仓位不足造成平仓失败（国内期货）或者开反向仓(外盘))
		if( CheckPositionForTask(item,task,volume) )
			break;
		//仓位不足，可能是第三方进行了平仓操作，此时直接对账户进行平仓
		doUserClose(item,0,task->req.Direct,volume,0);

		//删除当前任务
	    task->pos.Volume_Closed = task->pos.Volume_Opened;
	    task->pos.task_close_price = task->pos.task_open_price;
	    UpdateTaskClose(task,item->ins->depth->base.nTradeDay,item->ins->depth->base.nTime);

	    item->trade_obj->hash_user->Remove3(task->req.uuid.strategy_user,task->req.uuid.day_time,task->req.uuid.trade);

        TradeTaskCallback * pcallback = &task->callback;
		if( task->ar_ref )
			pcallback = &callback;

		user->module->triger->OnTaskFinish( user,item->ins->user_obj->app_ins,pcallback);
		if( !task->arbitrage)
			delete task;
		else
			task->ar_ref->OnTaskFinish(item->ins,&task->callback);
	    return ;
	}while(0);

	Trader_OrderItem * order = order_mgr.AllocOrder(task,user->data->log,&user->id);

	order->index = index;
	long long order_price = Build_OrderPrice(m_day,item,price, -task->req.Direct,trade_mode,20);
	task->order_list->PutTail(order);
	order_mgr.Close(order, order_price, volume,trade_mode,m_day,item->ins);
}

Trader_UserTask * find_task_for_func(const char * user,InstrumentUserDataBundle * item,TradeUUID2 * uuid,long long order_price,const char * fname,E15_String * price_str)
{
	Trader_UserTask * task = (Trader_UserTask *) item->trade_obj->hash_user->Lookup3(uuid->strategy_user,uuid->day_time,uuid->trade); //根据客户端id来查找，避免重复

	if( !task )
	{
		E15_String uuid_fmt;
		FormatTradeUUID2(uuid,&uuid_fmt);
		item->trade_obj->log->Printf(0,"%s 请求错误 -4,未找到对应的仓位任务id [%s:%s]\n",
				fname,
				item->ins->nick_id,uuid_fmt.c_str() );

		return 0;
	}

	if( !price_str )
		return task;

	price_str[0].FormatPrice(order_price, item->ins->info->product->magnification, item->ins->info->product->rounded);
	item->trade_obj->log->Printf(0, "%s %s %s --> %s\n",item->ins->nick_id,fname,task->uuid_fmt.c_str(),price_str[0].c_str() );

	return task;
}

void Trade_Mgr::doRemove(InstrumentUserDataBundle * stock,TradeTaskRequest2 * req )
{
	Trader_UserTask * task = find_task_for_func(user->base.username,stock,&req->uuid,req->order_price,"doRemove",0);
	if( !task )
		return ;

	task->pos.Volume_Closed = task->pos.Volume_Opened;
	task->pos.task_close_price = task->pos.task_open_price;
	UpdateTaskClose(task,stock->ins->depth->base.nTradeDay,stock->ins->depth->base.nTime);

	stock->trade_obj->hash_user->Remove3(task->req.uuid.strategy_user,task->req.uuid.day_time,task->req.uuid.trade);

    TradeTaskCallback * pcallback = &task->callback;
	if( task->ar_ref )
		pcallback = &callback;

	if( stock->ins->user_obj->app_ins )
		user->module->triger->OnTaskFinish( user,stock->ins->user_obj->app_ins,pcallback );
	if( !task->arbitrage)
		delete task;
	else if( task->ar_ref )
		task->ar_ref->OnTaskFinish(stock->ins,&task->callback);
	return;
}

#include "E15_OrderDataObj.h"

void Trade_Mgr::doUserOpenArbitrage(InstrumentUserDataBundle * item,long long price,int direct, int vol,int mode)
{
	if( item->ins->info->product->type_e != E15_InstrumentType_customizedCombination)
		return ;
	Trader_UserTask * ptask = new Trader_UserTask;
	ptask->arbitrage = 3;
	ptask->user_temp = 1; //用户临时开仓

	ptask->user = user->base.username;
	ptask->bundle = item;
	ptask->req.Direct = direct;
	ptask->req.uuid.date = item->ins->ar_info->a->depth->base.nTradeDay;
	ptask->req.uuid.time = item->ins->ar_info->a->depth->base.nTime;
	ptask->req.uuid.level = 0;
	ptask->req.uuid.seq = ar_seq++;
	FormatTradeUUID2(&ptask->req.uuid,&ptask->uuid_fmt);
	ptask->callback.uuid = &ptask->req.uuid;
	ptask->req.volume = vol;
	ptask->TradingDay = user->base.tradingDay;
	ptask->pos.Task_Volume = vol;
	ptask->pos.Direct = direct;
	ptask->pos.order_price = price;

	user->trade->m_tasks->PutTail(ptask);
//	item->trade_obj->hash_user->SetAt3(task,req->uuid.strategy_user,req->uuid.day_time,req->uuid.trade);

	ptask->ar_trade = new E15_ArbitrageTrade;
	ptask->ar_trade->Init(user, this, item, ptask);

	ptask->ar_trade->OpenTask(direct, vol, price, mode);
}

void Trade_Mgr::doUserCloseArbitrage(InstrumentUserDataBundle * item,long long price,int direct, int vol,int mode)
{
	if( item->ins->info->product->type_e != E15_InstrumentType_customizedCombination)
		return ;
	//自定义套利合约的交易
	//生成一个套利任务
	Trader_UserTask * ptask = new Trader_UserTask;
	ptask->arbitrage = 3;
	ptask->user_temp = 1; //用户临时平仓
	ptask->user = user->base.username;
	ptask->bundle = item;
	ptask->req.Direct = direct;
	ptask->req.uuid.date = item->ins->ar_info->a->depth->base.nTradeDay;
	ptask->req.uuid.time = item->ins->ar_info->a->depth->base.nTime;
	ptask->req.uuid.level = 0;
	ptask->req.uuid.seq = ar_seq++;
	FormatTradeUUID2(&ptask->req.uuid,&ptask->uuid_fmt);
	ptask->callback.uuid = &ptask->req.uuid;
	ptask->req.volume = vol;
	ptask->TradingDay = user->base.tradingDay;
	ptask->pos.Task_Volume = vol;
	ptask->pos.Direct = direct;

	user->trade->m_tasks->PutTail(ptask);
//	item->trade_obj->hash_user->SetAt3(task,req->uuid.strategy_user,req->uuid.day_time,req->uuid.trade);

	ptask->ar_trade = new E15_ArbitrageTrade;
	ptask->ar_trade->Init(user, this, item, ptask);

	ptask->ar_trade->UserClose(direct, vol, price, mode);
}



void Trade_Mgr::doUserOpen(InstrumentUserDataBundle * item,long long price,int direct, int vol,int mode)
{
	//下单
	do
	{
		if( item->ins->info->product->type_e != E15_InstrumentType_customizedCombination)
			break;
		doUserOpenArbitrage(item,price,direct,vol,mode);
		return  ;
	}while(0);

	OrderDataObj order;
	order.price = Build_OrderPrice(m_day,item,price,direct,mode,20);
	order.magnification = item->ins->info->product->magnification;
	order.Direction = direct;
	order.open_close = 1;
	if( mode != 1 )
		mode = 0;
	order.OrderMode = mode;
	order.VolumeTotalOriginal = vol;
	order.ExchangeID()->Strcpy(item->ins->info->product->exchange);
	order.sdk_exchange_id = item->ins->info->product->sdk_exchange_id;
	//下单
	order.ins = item->ins->info->base->id;

	user->broke.m_trade->ReqOrder(&order);
}

void Trade_Mgr::doUserClose(InstrumentUserDataBundle * item,long long price,int direct, int vol,int mode)
{
	//下单
	do
	{
		if( item->ins->info->product->type_e != E15_InstrumentType_customizedCombination)
			break;
		doUserCloseArbitrage(item,price,direct,vol,mode);
		return  ;
	}while(0);

	if( !item->trade_obj->history)
		return ;
	OrderDataObj order;
	order.magnification = item->ins->info->product->magnification;
	order.price = Build_OrderPrice(m_day,item,price,-direct,mode,20);
	order.Direction = -direct;
	order.open_close = 0;
	if( mode != 1 )
		mode = 0;
	order.OrderMode = mode;
	order.VolumeTotalOriginal = vol;
	//下单
	order.ins = item->ins->info->base->id;
	order.ExchangeID()->Strcpy(item->ins->info->product->exchange);
	order.sdk_exchange_id = item->ins->info->product->sdk_exchange_id;

	if( !item->ins->info->product->close_today_flag )
	{
		//不区分平今平昨
		if( direct > 0 )
		{
			if( order.VolumeTotalOriginal > (item->trade_obj->position.today.volume_buy + item->trade_obj->position.pre.volume_buy) )
				order.VolumeTotalOriginal = item->trade_obj->position.today.volume_buy + item->trade_obj->position.pre.volume_buy;
		}
		else
		{
			if( order.VolumeTotalOriginal > (item->trade_obj->position.today.volume_sell + item->trade_obj->position.pre.volume_sell) )
				order.VolumeTotalOriginal = item->trade_obj->position.today.volume_sell + item->trade_obj->position.pre.volume_sell;
		}
		if( order.VolumeTotalOriginal == 0 )
		{
			user->module->triger->Printf(0, "平仓仓位不足\n");
			return ;
		}
		user->broke.m_trade->ReqOrder(&order);

		return ;
	}

	//优先平昨

	int pre = vol;
	int today = 0;

	int real = 0;
	if ( direct > 0) //平多仓
	{
		if( pre > item->trade_obj->position.pre.volume_buy )
			pre = item->trade_obj->position.pre.volume_buy;

		if( pre > 0 )
		{
			real += pre;
			order.VolumeTotalOriginal = pre;
			user->broke.m_trade->ReqOrder(&order);
		}

		today = vol - pre;
		if( today > item->trade_obj->position.today.volume_buy )
			today = item->trade_obj->position.today.volume_buy;

		if( today > 0 )
		{
			real += today;
			order.close_today = 1;
			order.VolumeTotalOriginal = today;
			user->broke.m_trade->ReqOrder(&order);
		}

		if( real == 0 )
		{
			user->module->triger->Printf(0, "平仓仓位不足\n");
		}
		return ;
	}

	if( pre > item->trade_obj->position.pre.volume_sell )
		pre = item->trade_obj->position.pre.volume_sell;

	if( pre > 0 )
	{
		order.VolumeTotalOriginal = pre;
		user->broke.m_trade->ReqOrder(&order);
	}

	today = vol - pre;
	if( today > item->trade_obj->position.today.volume_sell )
		today = item->trade_obj->position.today.volume_sell;

	if( today > 0 )
	{
		order.VolumeTotalOriginal = today;
		order.close_today = 1;
		user->broke.m_trade->ReqOrder(&order);
	}
}


int Trade_Mgr::TryCloseAgain(InstrumentUserDataBundle * item,Trader_UserTask * task,int force )
{
	if( !task )
		return 0;
	//当任务因为刚好处于开盘前或者收盘瞬间造成的无法正常开仓，则生成一个重新开仓任务，等待开盘后再次平仓
	if ( task->reopen_cnt > 0 ) //已经重新处理过，不再进行操作
		return -1;

	order_mgr.Reset(task->open_order);
	task->pos.close_complete = 0;

	//1、刚开盘，集合竞价时，等状态变化为连续交易即可
	//2、刚好收盘时，也需要等到状态变化为连续交易即可

	user->module->triger->Printf(0,"%s:%s 平仓失败，等待下次开盘后再尝试平仓\n",item->ins->nick_id,task->uuid_fmt.c_str() );
	user->data->log->Printf(0,"%s:%s 平仓失败，等待下次开盘后再尝试平仓\n",item->ins->nick_id,task->uuid_fmt.c_str() );

	ReTryTask * re_try = new ReTryTask;
	re_try->uid = task->req.uuid;

	item->trade_obj->m_wait_close_task->PutTail(re_try);

	task->reopen_cnt ++;

	return 1;
}

int Trade_Mgr::TryOpenAgain(InstrumentUserDataBundle * item,Trader_UserTask * task)
{
	if( !task )
		return 0;
	//当任务因为刚好处于开盘前或者收盘瞬间造成的无法正常平仓，则生成一个重新平仓任务，等待开盘后再次平仓

	//平仓报单被拒绝，在这里一般是非交易时间导致，需要在交易可用时继续平仓，或者是价格不正确（目前只有没收到行情的情况下才可能）
	//1、刚开盘，集合竞价时，等状态变化为连续交易即可
	//2、刚好收盘时，也需要等到状态变化为连续交易即可

	user->module->triger->Printf(0,"%s:%s 开仓失败，等待下次开盘后再尝试开仓\n",item->ins->nick_id,task->uuid_fmt.c_str() );
	user->data->log->Printf(0,"%s:%s 开仓失败，等待下次开盘后再尝试开仓\n",item->ins->nick_id,task->uuid_fmt.c_str() );

	ReTryTask * re_try = new ReTryTask;
	re_try->uid = task->req.uuid;

	item->trade_obj->m_wait_open_task->PutTail(re_try);

	return 1;
}


void Trade_Mgr::SetTradingDay(unsigned int day,unsigned int time,int is_day_change)
{
	m_day = day;

}

long Trade_Mgr::doReqCancelOpen(InstrumentUserDataBundle * stock,TradeTaskRequest2 * req)
{
	Trader_UserTask * task = find_task_for_func(user->base.username,stock,&req->uuid,req->order_price,"doReqCancelOpen",0);
	if( !task )
		return 0;

//	E15_Debug::Printf(0, "%s doReqCancelOpen %s \n",user->base.username,task->uuid_fmt.c_str());
	user->data->log->Printf(0, "doReqCancelOpen %s task->open_order = %p\n",task->uuid_fmt.c_str(),task->open_order);

	if( !task->open_order)
		return 0;
	task->open_order->cancel_flag = 1;
	order_mgr.Cancel(task->open_order,stock->ins);

	return 0;

}

long Trade_Mgr::doReqCancelClose(InstrumentUserDataBundle * item,TradeTaskRequest2 * req)
{
	Trader_UserTask * task = find_task_for_func(user->base.username,item,&req->uuid,req->order_price,"doReqCancelClose",0);
	if( !task )
		return 0;

//	E15_Debug::Printf(0, "%s doReqCancelClose %s \n",user->base.username,task->uuid_fmt.c_str());
	user->data->log->Printf(0, "doReqCancelClose %s \n",task->uuid_fmt.c_str());

	Trader_OrderItem * order = (Trader_OrderItem *)task->order_list->Head(0);
	while( order )
	{
		order->cancel_flag = 1;
		order_mgr.Cancel(order,item->ins);
		order = (Trader_OrderItem *)order->Next();
	}
	return 0;
}


long Trade_Mgr::doReqOpen(InstrumentUserDataBundle * item,TradeTaskRequest2 * req)
{

	E15_String uuid_fmt;
	FormatTradeUUID2(&req->uuid,&uuid_fmt);
	int trade_volume = req->volume;

	user->module->price_str[0].FormatPrice(req->order_price, item->ins->info->product->magnification, item->ins->info->product->rounded);

	user->module->triger->Printf(0,"%s 收到开仓请求[%s:%s] price/volume=%s/%d\n",
			user->base.username,
			item->ins->nick_id,uuid_fmt.c_str(),
			user->module->price_str[0].c_str(),trade_volume);
	user->data->log->Printf(0,"收到开仓请求[%s:%s] price/volume=%s/%d\n",
			item->ins->nick_id,uuid_fmt.c_str(),user->module->price_str[0].c_str(),trade_volume );

	if( !user->base.login_ok )
	{
		user->module->triger->Printf(0,"%s 开仓请求错误 -1000,id=[%s:%s] ,CTP未登录\n",user->base.username,item->ins->nick_id,uuid_fmt.c_str() );
		user->data->log->Printf(0,"%s 开仓请求错误 -1000,id=[%s:%s] ,CTP未登录\n",user->base.username,item->ins->nick_id,uuid_fmt.c_str() );

		callback.id.id = req->req_task_id.id;

		pos.Task_Volume = trade_volume;
		pos.Direct = req->Direct;
		pos.order_price = req->strategy_price;

		user->module->triger->OnOpenFailed(user,item->ins->user_obj->app_ins,&callback,"CTP未登录");
		callback.id.id = 0;

		return 0;
	}

	if( req->Direct == 0 )
	{
		user->module->triger->Printf(0,"%s 开仓请求错误 -1001,id=[%s:%s] ,开仓方向指定不能为0\n",user->base.username,item->ins->nick_id,uuid_fmt.c_str() );
		user->data->log->Printf(0,"%s 开仓请求错误 -1001,id=[%s:%s] ,开仓方向指定不能为0\n",user->base.username,item->ins->nick_id,uuid_fmt.c_str() );

		callback.id.id = req->req_task_id.id;

		pos.Task_Volume = trade_volume;
		pos.Direct = req->Direct;
		pos.order_price = req->strategy_price;

		user->module->triger->OnOpenFailed(user,item->ins->user_obj->app_ins,&callback,"CTP未登录");
		callback.id.id = 0;

		return 0;
	}

	Trader_UserTask * task = (Trader_UserTask *) item->trade_obj->hash_user->Lookup3(req->uuid.strategy_user,req->uuid.day_time,req->uuid.trade); //根据客户端id来查找，避免重复

	if( task )
	{
		user->module->triger->Printf(0,"开仓请求错误 -3,重复的id=[%s:%s] \n",
				item->ins->nick_id,task->uuid_fmt.c_str() );
		user->data->log->Printf(0,"开仓请求错误 -3,重复的id=[%s:%s] \n",
				item->ins->nick_id,task->uuid_fmt.c_str() );
		return 0 ;
	}

	int trade_volume_user = -1;
	do
	{
		limit_errmsg.Reset();
		//查看产品的配置
		vol_params.instrument = item->ins->nick_id;
		vol_params.product = item->ins->info->product->id;
		vol_params.master_flag = item->ins->info->base->master_flag;

		vol_params.direct = req->Direct;
		vol_params.overweight = req->uuid.overweight;
		vol_params.vol_ref = req->volume;

		trade_volume_user = user->trade->m_limit->GetTradeVolume(req->uuid.strategy,&vol_params);

		if( trade_volume_user > 0 )//查看指定合约的配置
			break;

		if( trade_volume_user == 0 )
		{
			limit_errmsg.Sprintf("%s","未配置开仓头寸");
		}

		user->module->triger->Printf(0,"开仓请求错误 id=[%s:%s] 当前合约主力标志(%d) 错误信息:%s\n",
				item->ins->nick_id,uuid_fmt.c_str(),
				item->ins->info->base->master_flag,
				limit_errmsg.c_str() );
		user->data->log->Printf(0,"开仓请求错误 id=[%s:%s] 当前合约主力标志(%d) 错误信息:%s\n",
				item->ins->nick_id,uuid_fmt.c_str(),
				item->ins->info->base->master_flag,
				limit_errmsg.c_str() );

		return 0;
	}while(0);

	trade_volume = trade_volume_user;

	task = new Trader_UserTask;

	task->user = user->base.username;
	task->bundle = item;

	task->req = *req;
	FormatTradeUUID2(&task->req.uuid,&task->uuid_fmt);

	task->callback.uuid = &task->req.uuid;
	task->callback.id.id = req->req_task_id.id;

	task->req.volume = trade_volume;
	task->TradingDay = m_day;
	task->pos.Task_Volume = trade_volume;
	task->pos.Direct = req->Direct;
	

	task->callback.direct = req->Direct;
	task->callback.open_price = Build_OrderPrice(m_day,item,&task->req);
	task->pos.order_price = task->callback.open_price;

	user->trade->m_tasks->PutTail(task);
	item->trade_obj->hash_user->SetAt3(task,req->uuid.strategy_user,req->uuid.day_time,req->uuid.trade);
	task->uuid_fmt = uuid_fmt;

	task->callback.uuid_fmt = task->uuid_fmt.c_str();

	if( item->ins->user_obj->app_ins )
		user->module->triger->OnTaskBegin(user,item->ins->user_obj->app_ins,&task->callback);

	if( item->ins->ar_info )
	{
		//这是一个自定义套利合约
		task->arbitrage = 3;
		task->ar_trade = new E15_ArbitrageTrade;
		task->ar_trade->Init(user, this, item, task);

		task->ar_trade->OpenTask(req->Direct, trade_volume, req->order_price, req->trade_mode);
		return 0;
	}

	task->open_order = order_mgr.AllocOrder(task,user->data->log,&user->id);

	task->open_order->Remove();
	//向CTP发起交易请求
	doOpen(item,task);

	RecordTask(task);

	return 0;
}

long Trade_Mgr::doReqClose(InstrumentUserDataBundle * item,TradeTaskRequest2 * req)
{
	Trader_UserTask * task = find_task_for_func(user->base.username,item,&req->uuid,req->order_price,"doReqClose",0);
	if( !task )
		return 0;

	if( req->req_task_id.id != 0 )
		task->callback.id.id = req->req_task_id.id;

	if( ! user->base.login_ok )
	{
		user->module->triger->Printf(0,"%s ##### 平仓警告 id=[%s:%s] ,CTP未登录，待登陆后继续平仓\n",
				user->base.username,
				item->ins->nick_id,task->uuid_fmt.c_str() );
		user->data->log->Printf(0,"##### 平仓警告 id=[%s:%s] ,CTP未登录，待登陆后继续平仓\n",
				item->ins->nick_id,task->uuid_fmt.c_str() );

		TryCloseAgain(item,task,0);

		return 0;
	}

	user->module->price_str[0].FormatPrice(req->order_price, item->ins->info->product->magnification, item->ins->info->product->rounded);
	user->module->triger->Printf(0, "%s doReqClose %s:%s req->volume=%d,order_price=%s\n",
			user->base.username,
			item->ins->nick_id,task->uuid_fmt.c_str(),req->volume,user->module->price_str[0].c_str());
	user->data->log->Printf(0, "doReqClose %s:%s req->volume=%d,order_price=%s\n",
			item->ins->nick_id,task->uuid_fmt.c_str(),req->volume,user->module->price_str[0].c_str());

	doClose(item,task,req->trade_mode,req->close_index,req->volume,req->order_price);

	return 0;
}

long Trade_Mgr::doReqRemove(InstrumentUserDataBundle * item,TradeTaskRequest2 * req)
{
	Trader_UserTask * task = find_task_for_func(user->base.username,item,&req->uuid,req->order_price,"doReqRemove",0);
	if( !task )
		return 0;
	if( req->req_task_id.id != 0 )
		task->callback.id.id = req->req_task_id.id;
    task->pos.Volume_Closed = task->pos.Volume_Opened;
    task->pos.task_close_price = task->pos.task_open_price;
    UpdateTaskClose(task,item->ins->depth->base.nTradeDay,item->ins->depth->base.nTime);

    item->trade_obj->hash_user->Remove3(task->req.uuid.strategy_user,task->req.uuid.day_time,task->req.uuid.trade);

    if( !task->arbitrage)
    	delete task;
    return 0;
}


long Trade_Mgr::doChangeOpenPrice(InstrumentUserDataBundle * item,TradeTaskRequest2 * req)
{
	Trader_UserTask * task = find_task_for_func(user->base.username,item,&req->uuid,req->order_price,"doChangeOpenPrice",user->module->price_str);
	if( !task )
		return 0;
	if( req->req_task_id.id != 0 )
		task->callback.id.id = req->req_task_id.id;

	if( task->ar_trade )
	{
		task->ar_trade->ChangeOpen(req->order_price);
		return 0;
	}

	if( !task->open_order )
		return 0;
	if( !task->open_order->task )
		return 0;

	task->callback.open_price = req->order_price;
	order_mgr.ChangePrice(task->open_order, req->order_price,item->ins->depth->base.nTradeDay,item->ins);
	return 0;
}


long Trade_Mgr::doChangeClosePrice(InstrumentUserDataBundle * item,TradeTaskRequest2 * req)
{
	Trader_UserTask * task = find_task_for_func(user->base.username,item,&req->uuid,req->order_price,"doChangeClosePrice",user->module->price_str);
	if( !task )
		return 0;

	if( req->req_task_id.id != 0 )
		task->callback.id.id = req->req_task_id.id;

	if( task->ar_trade )
	{
		task->ar_trade->ChangeClose(req->order_price);
		return 0;
	}

	Trader_OrderItem * order = (Trader_OrderItem *)task->order_list->Head(0);
	while( order )
	{
		order_mgr.ChangePrice(order, req->order_price,item->ins->depth->base.nTradeDay,item->ins);
		order = (Trader_OrderItem *)order->Next();
	}

	return 0;
}


void Trade_Mgr::doRetry(InstrumentUserDataBundle * item,int status,long diff)
{
	if( status != TradingTime_Continous )
		return ;
	if( diff > 2*60*1000)
		return ;

	//处理挂起的平仓任务
	Trader_UserTask * task;
	ReTryTask * re_try = (ReTryTask *)item->trade_obj->m_wait_close_task->Head(0);
	if( re_try )
	{
		while( re_try )
		{
			//cbd->req->uuid.strategy_user,cbd->req->uuid.day_time,cbd->req->uuid.trade
			task = (Trader_UserTask *) item->trade_obj->hash_user->Lookup3(re_try->uid.strategy_user,re_try->uid.day_time,re_try->uid.trade); //根据客户端id来查找，避免重复
			if( task )
				doClose(item,task,0,0 );

			re_try = (ReTryTask *)re_try->Next();
		}
		item->trade_obj->m_wait_close_task->RemoveAll();
	}

	//处理挂起的开仓任务(应为收盘，涨停原因挂起)
	re_try = (ReTryTask *)item->trade_obj->m_wait_open_task->Head(0);
	if( re_try )
	{
		while( re_try )
		{
			task = (Trader_UserTask *) item->trade_obj->hash_user->Lookup3(re_try->uid.strategy_user,re_try->uid.day_time,re_try->uid.trade); //根据客户端id来查找，避免重复
			if( task )
				doOpen(item,task );

			re_try = (ReTryTask *)re_try->Next();
		}
		item->trade_obj->m_wait_open_task->RemoveAll();
	}

	re_try = (ReTryTask *)item->trade_obj->m_wait_cancel_order->Head(0);
	if( re_try )
	{
		while( re_try )
		{
			do
			{
				Trader_OrderItem * order = order_mgr.PeekOrder(re_try->sid);
				if( !order )
					break;
				if( re_try->tradingDay != m_day )
				{
					//订单已经不存在
					order_mgr.OrderTriger(item->ins,order,order->order.Order_Volume,order->order.Trade_Volume,1);
					break;
				}
				order_mgr.Cancel(order, item->ins,re_try->is_timer_retry);
			}while(0);

			re_try = (ReTryTask *)re_try->Next();
		}
		item->trade_obj->m_wait_cancel_order->RemoveAll();
	}

}
