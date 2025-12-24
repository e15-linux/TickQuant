#include <string.h>
#include <stdio.h>
#include <stdlib.h>

#include "E15_debug.h"
#include "E15_system.h"

#include "trade_handler.h"
#include "stock_msg.h"
#include "broker_msg.h"

#include "trade_instrument.h"
#include "user_data.h"
#include "user_helper.h"
#include "order_item.h"

#include "E15_trade_api.h"
#include "E15_trade.h"

#include "trade_task.h"

int on_trading_day_change(InstrumentTradeInfo * t,unsigned int * day)
{
	t->bundle->info.cancel_index = 0;
	t->m_wait_cancel_order->RemoveAll(); //跨交易日，订单自动失效
	t->OnDayChange(*day);
	return 0;
}


void Trade_Handler::OnTradeConnected(int delay)
{
	if( req_login_delay_timer )
		return ;
	if( is_pwd_error != 0 )
	{
		unsigned int day = 0;
		E15_SystemApi::GetDayTime(&day,0);
		if( is_pwd_error >= day )
		{
			user->module->triger->Printf(0, "密码错误或者app未认证，今日不再登录\n");
			user->data->log->Printf(0, "密码错误或者app未认证，今日不再登录\n");
			return ;
		}
	}
	if( delay < 10 )
	{
		user->broke.m_trade->ReLogin();
		return ;
	}
	req_login_delay_timer = 1;
	user->delay_req(E15_Broker_Trade_Msg_ReLoginTimerTriger,delay);

}

void Trade_Handler::OnTradeLoginOk(unsigned int day,unsigned int time,int is_day_change)
{
	user->base.login_ok = 1;
	if( user->base.tradingDay != day )
	{
		user->base.tradingDay = day;
		user->arbitrage_seq = 0;
	}
	trade_relogin_flag = 0;
	if( m_ins_day < day )
		instrument_ok = 0; //需要重新查询
	if( !user->module->quote_only )
	{
		user->trade->trade_record->SetTradingDay(day);
		user->query_mgr.list->RemoveAll();
		user->query_mgr.task->RecycleAll();

		if( is_day_change )
		{
			//通知插件，交易日发生改变
			//撤单次数清0,所有持仓转变为历史持仓
			account_ok = 0; //账户资金重新查询
			user->trade_info_list->each((int (*)(E15_Object *,void * )) on_trading_day_change, &day);
			//所有order清理
			user->trade->m_order_hash->RemoveAll();
			Trader_OrderInfo * order = (Trader_OrderInfo*)user->trade->m_orders->RemoveHead(0);
			while( order )
			{
				InstrumentUserDataBundle * bundle = user->FindBundle(order->nick_id);
				if( bundle )
					user->module->triger->OnOrderFinish(user, bundle->ins->user_obj->app_ins, order->order.order);
				if( !order->ar_ref )
					delete order;
				order = (Trader_OrderInfo*)user->trade->m_orders->RemoveHead(0);
			}

		}
		m_mgr.SetTradingDay(day,time,is_day_change);
	}
	else
	{
		confirm_qry = 1;
		confirm_ok = 1;
		account_ok = 1;	//资金查询完成
		order_ok = 1;		//订单查询完成
		position_ok = 1;	//持仓查询完成
		task_load_ok = 1;
	}
	user->module->triger->OnTradeLoginOk(user,day);
//	E15_Debug::Printf(0, "%s 登录成功 trading day=%u,is_charnge = %d\n",user->base.username,day,is_day_change);
	user->data->log->Printf(0, "%s 登录成功 trading day=%u,is_change = %d\n",user->base.username,day,is_day_change);

	InitQuery(day);
}

void Trade_Handler::doQueryInstrument()
{
	if( !user->ins_engine)
		return ;
	user->ins_engine->QueryInstrument(m_tradingday,user->broke.m_trade,user->broke.instrument_callback);
}

void Trade_Handler::InitQuery(unsigned int day)
{
	int ms = user->broke.m_trade->GetDelayBetweenReq();
	do
	{
		if( confirm_qry )
			break;
		if( !user->delay_req(E15_Broker_Trade_Msg_Timer_QrySettmentInfo,ms) )
			if( !user->broke.m_trade->QuerySettlementInfo() )
			{
				confirm_qry = 1;
				break;
			}
		return ;
	}while(0);

	if( !confirm_ok )
	{
		if( m_confirm_day >= m_tradingday )
		{
//			E15_Debug::Printf(0,"%s 确认账单SettmentConfirm\n",user->base.username);
			user->broke.trade_callback->Log(0,"确认账单SettmentConfirm\n",user->base.username);
			if( !user->delay_req(E15_Broker_Trade_Msg_Timer_SettmentConfirm,ms) )
				user->broke.m_trade->ConfirmSettlementInfo();
		}
		return ;
	}
	if( !account_ok )
	{
		user->module->triger->Printf(0,"%s 查询账户资金\n",user->base.username );
		user->broke.trade_callback->Log(0,"查询账户资金\n");

		if( !user->delay_req(E15_Broker_Trade_Msg_Timer_QueryAccount,ms) )
			user->broke.m_trade->QueryTradingAccount();
		return ;
	}
	if( !instrument_ok )
	{
		user->module->triger->Printf(0,"%s 查询合约列表\n",user->base.username);
		user->broke.trade_callback->Log(0,"查询合约列表\n");

		if( !user->delay_req(E15_Broker_Trade_Msg_Timer_QueryInstrument,ms) )
			doQueryInstrument();
		return ;
	}
	if( !order_ok )
	{
		user->module->triger->Printf(0,"%s 查询订单\n",user->base.username);
		user->broke.trade_callback->Log(0,"查询订单\n",user->base.username);

		if( !user->delay_req(E15_Broker_Trade_Msg_Timer_QueryOrder,ms) )
			user->broke.m_trade->QueryOrder();
		return ;
	}
	if( !position_ok )
	{
		user->module->triger->Printf(0,"%s 查询持仓\n",user->base.username);
		user->broke.trade_callback->Log(0,"查询持仓\n",user->base.username);

		if( !user->delay_req(E15_Broker_Trade_Msg_Timer_QueryPosition,ms) )
			user->broke.m_trade->QueryPosition();
		return ;
	}

	StartRateReq(1);
}

void Trade_Handler::OnConfirmOk()
{
	confirm_ok = 1;
//	E15_Debug::Printf(0, "%s OnConfirmOk(m_ins_day=%u),instrument_ok=%d\n",user->base.username,m_ins_day,instrument_ok);
	do
	{
		if( instrument_ok )
			break;
		if( m_ins_day < m_tradingday )
			break;
		doQueryInstrument();
		instrument_ok = 1;
		BuildRateReqList(m_tradingday);
	}while(0);

	InitQuery( m_tradingday );
}

int do_update_history_money(E15_TradeUserHelper * h,Trader_History * history,InstrumentUserDataBundle * item );

void onMarginCommissionOk(InstrumentUserDataBundle * bundle,E15_TradeUserHelper * user,unsigned int tradingDay)
{
	if( !bundle )
		return ;
	if( bundle->info.rate->charge->day != tradingDay )
		return;
	if( user->trade->trade_record )
		user->trade->trade_record->UpdateCharge(bundle->ins->nick_id, bundle->info.rate);
	//计算该合约的保证金和手续费
	//计算手续费
	if( bundle->trade_obj->history )
	{
		do_update_history_money(user,bundle->trade_obj->history,bundle );
	}
}

typedef struct BundleRefEachParams
{
	unsigned long tradingDay;
	MarginCommisionQueryTask * task;
	E15_TradeUserHelper * user;
}BundleRefEachParams;

const char * query_type_str[] = {
	"合约",
	"品种"
};

int do_product_margin(E15_TreeItem * ti,BundleRefEachParams * p)
{
	InstrumentUserDataBundle * bundle = (InstrumentUserDataBundle *)ti->user_obj;
	if( bundle->rate.charge->day < p->tradingDay )
	{
		bundle->rate.charge = p->task->bundle.product->rate.charge;
		bundle->rate.charge->day = p->tradingDay;
	}
	if( bundle->rate.margin->day < p->tradingDay )
	{
		bundle->rate.margin->LongMarginRatio = p->task->bundle.product->rate.margin->LongMarginRatio;
		bundle->rate.margin->ShortMarginRatio = p->task->bundle.product->rate.margin->ShortMarginRatio;
		bundle->rate.margin->day = p->tradingDay;
	}
	onMarginCommissionOk(bundle,p->user,p->task->trading_day);
	return 0;
}

void Trade_Handler::OnTradeMsg(E15_Msg * msg)
{
	switch(msg->msg)
	{
	case E15_Broker_Trade_Msg_Connected:
	{
		OnTradeConnected(0);
	}
		break;
	case E15_Broker_Trade_Msg_DisConnected:
		if( user->broke.m_trade->NeedConfirmSettle())
		{
			confirm_qry = 0;
			confirm_ok = 0;
		}
		OnTradeDisconnected(0);	//主要是用来进行非交易时间的系统重置和定时重联
		break;
	case E15_Broker_Trade_Msg_LoginOk:
	{
		if( user->base.login_ok )
			return ;
		user->base.login_ok = 1;
		unsigned int day = 0;
		unsigned int t = 0;
		const char * nbuf = ((E15_String*)msg->params)->c_str();

		E15_f_ReadVal(nbuf,day);
		E15_f_ReadVal(nbuf,t);

		int is_change = 0;
		if( m_tradingday < day )
		{
			m_tradingday = day;
			is_change = 1;
		}
		if( user->ins_engine )
			user->ins_engine->trading_day = m_tradingday;
		OnTradeLoginOk(day,t,is_change);
	}
		break;
	case E15_Broker_Trade_Msg_LoginFailed: //登录失败，需要重新登录，一般发生在15~21:00间
		user->base.login_ok = 0;
		confirm_ok = 0;
		is_pwd_error = msg->submsg;
		OnTradeDisconnected(1000);
		break;

	case E15_Broker_Trade_Msg_RtnSettmentConfirmInfo:
		confirm_qry = 1;
		user->data->log->Printf(0,"结算确认单::\n%s\n",msg->s->c_str());
		user->module->triger->OnSettlementConfirm(user,msg->s->c_str() ) ;

		break;
	case E15_Broker_Trade_Msg_SettmentConfirmOk:
		OnConfirmOk();
		break;
	case E15_Broker_Trade_Msg_QueryAccountOk:
	{
		if( account_ok )
			return ;
		account_ok = 1;
		const char * rawbuf = ((E15_String*)msg->params)->c_str();
		const char * nbuf = rawbuf;
		user->base.profit = 0;
		user->base.charge = 0;
		user->charge = 0;
		user->profit = 0;
		long m = 0;
		int mag = 100;

		E15_f_ReadVal(nbuf,mag);
		if( mag == 0 )
			mag = 1;
		nbuf++;
		E15_f_ReadVal(nbuf,m);
		user->base.Equity = ((double)m)/mag;
		nbuf++;
		E15_f_ReadVal(nbuf,m);
		user->base.FrozenMoney = ((double)m)/mag;

		nbuf++;
		E15_f_ReadVal(nbuf,m);
		user->profit = ((double)m)/mag;
		user->base.profit = user->profit;

		nbuf++;
		E15_f_ReadVal(nbuf,m);
		user->base.charge = ((double)m)/mag;
		user->charge = user->base.charge;
		user->base.money = user->base.Equity + user->base.profit;
		E15_Debug::Printf(0, "%s 资金查询完成,Equity=%.2f\n",user->base.username,user->data->info->Equity);
		E15_Debug::Log(0, "%s 资金查询完成,Equity=%.2f\n",user->base.username,user->data->info->Equity);

		InitQuery(m_tradingday);
	}
		break;
	case E15_Broker_Trade_Msg_QueryOrderRsp:
	{
		E15_TIF_OrderData * pOrder = (E15_TIF_OrderData *)msg->params;
		if( !pOrder->is_cancel )
			break;
		InstrumentUserDataBundle * bundle = user->FindBundle(pOrder->ins);
		if( !bundle )
			break;
		bundle->info.cancel_index++;

		//user->module->triger.

		//cancel_display->PutTail(ins);
	}
		break;
	case E15_Broker_Trade_Msg_QueryOrderFinish:
		order_ok = 1;
		do
		{
			if( ! cancel_display )
				break;
			InstrumentUserDataBundle * item = (InstrumentUserDataBundle *)cancel_display->Head(0);
			while(item )
			{
				user->module->triger->Printf(0, "%s::%s 撤单次数 %d\n",user->base.username,item->ins->nick_id,item->info.cancel_index);
				user->data->log->Printf(0, "%s 撤单次数 %d\n",item->ins->nick_id,item->info.cancel_index);
				//m_datas.queue->PutTail(item);
				item = (InstrumentUserDataBundle *)cancel_display->Head(0);
			}

			delete cancel_display;
			cancel_display = 0;
		}while(0);

		user->module->triger->Printf(0, "%s Order 查询完成\n",user->base.username);
		E15_Debug::Log(0, "%s Order 查询完成\n",user->base.username);

		InitQuery(m_tradingday);
		break;
	case E15_Broker_Trade_Msg_QueryPositionRsp:	//账户持仓
	{
		E15_TIF_TradeData * pos = (E15_TIF_TradeData*)msg->params;
		InstrumentUserDataBundle * bundle = user->FindBundle(pos->ins);
		if( !bundle )
			break ;
		if( msg->submsg ) //价格实际为cost，需要转换
		{
			if( pos->volume > 0 )
			{
				pos->price /= bundle->ins->info->product->Multiple;
//				pos->price /= pos->volume;
			}
		}
		m_mgr.UpdateHistory(bundle,pos,m_tradingday,0);

	}
		break;
	case E15_Broker_Trade_Msg_QueryPositionFinish:
		//开始查询保证金和手续费
		position_ok = 1;

		user->module->triger->Printf(0, "%s 持仓查询完成\n",user->base.username);
		E15_Debug::Log(0, "%s 持仓资金查询完成\n",user->base.username);

		StartRateReq(1);
		break;
	case E15_Broker_Trade_Msg_QueryCommissionRateRsp:
		{
			E15_TIF_ChargeMarginRateData * rate = (E15_TIF_ChargeMarginRateData*)msg->params;
			MarginCommisionQueryTask * task = (MarginCommisionQueryTask *)user->query_mgr.task->Peek(&rate->qry_id);
			if( !task )
				break;

			E15_Debug::Log(0,"按%s查询 手续费 %s 返回:%s\n",query_type_str[task->query_type&0x1],task->qry_id,rate->ins.c_str());
			InstrumentUserDataBundle * bundle = 0;
			if( task->query_type == 0 )
			{
				//按照合约查询
				
				bundle = task->bundle.ins;
				if( !bundle )
					break;
			}
			else
			{ //按照品种查询
				if( rate->ins.Equal(task->bundle.product->id) )
				{
					//返回品种
					//品种下所有合约都需要同步
					task->bundle.product->charge = rate->charge;
					task->bundle.product->charge.day = m_tradingday;
				}
				else
				{//返回合约
					bundle = (InstrumentUserDataBundle *)task->bundle.product->ins_list.PeekItem(0,rate->ins.c_str());
				}
			}

			do
			{
				if( !bundle )
					break;
				bundle->info.rate = &bundle->rate;

				if( bundle->rate.charge->day == m_tradingday)
					break;
				bundle->charge = rate->charge;
				bundle->charge.day = m_tradingday ;
				bundle->rate.charge = &bundle->charge;
				
			} while (0);
						
			if( !msg->submsg)
				break;//查询未结束，等待后续返回

			if( task->query_type == 0 )
			{//按合约查询
				onMarginCommissionOk(task->bundle.ins,user,m_tradingday);
				task->bundle.ins->query_tring = 0;
			}
			else
			{//按品种查询
				BundleRefEachParams ep;
				ep.user = user;
				ep.task = task;
				ep.tradingDay = m_tradingday;

				task->bundle.product->ins_list.Each(0,(int (*)(E15_TreeItem * ,void * ))do_product_margin,&ep);

				task->bundle.product->query_tring = 0;
			}

			RateQueryDelayItem * item = task->item;
			item->task = 0;
			task->item = 0;
			user->query_mgr.task->Recycle(&item->task_id);
			delete item;

			//启动下一个查询
			StartRateReq();
		}
		break;
	case E15_Broker_Trade_Msg_QueryMarginRateRsp:
	{
		E15_TIF_ChargeMarginRateData * rate = (E15_TIF_ChargeMarginRateData*)msg->params;
		MarginCommisionQueryTask * task = (MarginCommisionQueryTask *)user->query_mgr.task->Peek(&rate->qry_id);
		if( !task )
			break;

		E15_Debug::Log(0,"按%s查询 保证金 %s 返回:%s\n",query_type_str[task->query_type&0x1],task->qry_id,rate->ins.c_str());
		InstrumentUserDataBundle * bundle = 0;
		if( task->query_type == 0 )
		{
			//按照合约查询
			bundle = task->bundle.ins;
			if( !bundle )
				break;
		}
		else
		{ //按照品种查询
			if( rate->ins.Equal(task->bundle.product->id) )
			{
				//返回品种
				//品种下所有合约都需要同步
				task->bundle.product->margin.LongMarginRatio = rate->LongMargin;
				task->bundle.product->margin.ShortMarginRatio = rate->ShortMargin;
				task->bundle.product->margin.day = m_tradingday;
			}
			else
			{//返回合约
				bundle = (InstrumentUserDataBundle *)task->bundle.product->ins_list.PeekItem(0,rate->ins.c_str());
			}
		}

		if( bundle )
		{
			if( bundle->margin.day < m_tradingday)
			{
				bundle->margin.LongMarginRatio = rate->LongMargin;
				bundle->margin.ShortMarginRatio = rate->ShortMargin;
				bundle->margin.day = m_tradingday;
				bundle->rate.margin = &bundle->margin;
			}
		}

		if( !msg->submsg)
			break; //未完成，一般是按照品种查询
		//查询手续费
		if ( query_Margin_all )
			break;
		if( !user->delay_req(E15_Broker_Trade_Msg_Timer_QueryCommissionRate,user->broke.m_trade->GetDelayBetweenReq(),&rate->qry_id ) )
			user->broke.m_trade->QueryCommissionRate(task->qry_id,task->bundle.product->exchange,&task->item->task_id);
	}
		break;

	case E15_Broker_Trade_Msg_QueryMarginRateFinish:	// 当支持查询所有合约时，指示查询完成
		user->module->triger->Printf(0, "E15_Broker_Trade_Msg_QueryMarginRateFinish\n");
		user->data->log->Printf(0, "E15_Broker_Trade_Msg_QueryMarginRateFinish\n");
		if( !user->delay_req(E15_Broker_Trade_Msg_Timer_QueryCommissionRate,user->broke.m_trade->GetDelayBetweenReq()) )
			query_Commission_all = user->broke.m_trade->QueryAllCommissionRate();
		break;
	case E15_Broker_Trade_Msg_QueryCommissionRateFinish:	// 当支持查询所有合约时，指示查询完成
		user->module->triger->Printf(0, "E15_Broker_Trade_Msg_QueryCommissionRateFinish\n");
		user->data->log->Printf(0, "E15_Broker_Trade_Msg_QueryCommissionRateFinish\n");
		user->query_mgr.list->RemoveAll();
		user->query_mgr.task->RecycleAll();

		user->module->triger->Printf(0, "%s 手续费查询完成\n",user->base.username);
		E15_Debug::Log(0, "%s 手续费查询完成\n",user->base.username);

		break;
	case E15_Broker_Trade_Msg_N_RspOrder://订单响应
	{
		if( user->module->quote_only )
			break;
		E15_TIF_OrderData * order = (E15_TIF_OrderData*)msg->params;
		InstrumentUserDataBundle * bundle = user->FindBundle(order->ins);
		if( !bundle )
			break;
		m_mgr.doRespOrder(bundle, order);
	}
		break;
	case E15_Broker_Trade_Msg_N_RtnOrder://订单状态通知
	{
		if( user->module->quote_only )
			break;
		E15_TIF_OrderData * ctp = (E15_TIF_OrderData*)msg->params;
		InstrumentUserDataBundle * bundle = user->FindBundle(ctp->ins);
		if( !bundle )
		{
			user->data->log->Printf(0,"doRtnOrder(%s) 未找到合约[front:session:ref] = [%d:%d:%d],  [exchange:sysid]=[%s,%s]\n",
					ctp->InstrumentID,ctp->sid[0], ctp->sid[1], ctp->sid[2],ctp->ExchangeID()->c_str(),ctp->OrderSysID()->c_str());

			break;
		}

		Trader_OrderItem * order = m_mgr.order_mgr.PeekOrder(ctp->sid);
		doRtnOrder(bundle,ctp,order); //记录orer或者清理完成的order

		if( ctp->is_query )
		{
			if( !ctp->is_cancel )
				break;
			bundle->info.cancel_index++;

			if( !cancel_display )
				cancel_display = new E15_Queue(0,0);
			//cancel_display->PutTail(bundle);
			break;
		}

		if( ctp->is_cancel )
		{
			bundle->info.cancel_index++;

			user->module->triger->Printf(0, "%s::%s 撤单次数 --> %d\n",user->base.username,ctp->InstrumentID,bundle->info.cancel_index);
			user->data->log->Printf(0, "%s 撤单次数 --> %d\n",ctp->InstrumentID,bundle->info.cancel_index);
		}
		if( order )
			m_mgr.doRtnOrder(bundle, ctp,order);
	}
		break;
	case E15_Broker_Trade_Msg_N_RspCancelOrder://订单状态通知
	{
		if( user->module->quote_only )
			break;
		E15_TIF_OrderData * ctp = (E15_TIF_OrderData*)msg->params;
		InstrumentUserDataBundle * bundle = user->FindBundle(ctp->ins);
		if( !bundle )
			break;
		if( msg->submsg == 0 )
		{
			m_mgr.doRespAction(bundle, ctp);
		}
		else
		{
			Trader_OrderItem * order = m_mgr.order_mgr.PeekOrder(ctp->sid);
			if( order )
				m_mgr.doRtnOrder(bundle, ctp,order);
		}	
	}
		break;
	case E15_Broker_Trade_Msg_N_RtnTrade://成交
	{
		if( user->module->quote_only )
			break;
		E15_TIF_TradeData * trade = (E15_TIF_TradeData*)msg->params;
		InstrumentUserDataBundle * bundle = user->FindBundle(trade->ins);
		if( !bundle )
		{
			user->module->triger->Printf(0,"### %s::RtnTrade(%s) 未找到订单[front:session:ref] = [%d:%d:%d],  [exchange:sysid]=[%s,%s]\n",
					user->base.username,trade->InstrumentID,trade->sid[0], trade->sid[1], trade->sid[2],trade->ExchangeID()->c_str(),trade->OrderSysID()->c_str());
			user->data->log->Printf(0,"### RtnTrade(%s) 未找到订单[front:session:ref] = [%d:%d:%d],  [exchange:sysid]=[%s,%s]\n",
					trade->InstrumentID,trade->sid[0], trade->sid[1], trade->sid[2],trade->ExchangeID()->c_str(),trade->OrderSysID()->c_str());
			break;
		}
		if( trade->is_query )
		{
			m_mgr.UpdateHistory(bundle,trade,m_tradingday,0);

/*
			bundle->trade_obj->doUpdateHistoryOpen(bundle, trade, m_tradingday, 0, user);
			if( !bundle->ins->user_obj->app_ins )
				return;
			bundle->trade_obj->position.callback = user->module->triger->OnPositionChange(user,bundle->ins->user_obj->app_ins,&bundle->trade_obj->position);
*/

		}
		else
			m_mgr.doRtnTrade(bundle, trade);
	}
		break;
	default:
		break;
	}
	return ;
}

void Trade_Handler::OnTradeDisconnected(int delay)
{
	unsigned int day = 0;
	unsigned int ms = 0;
	E15_SystemApi::GetDayTime(&day,&ms);
	int lt =  user->broke.m_trade->IsLoginTime(day, ms);
	if( user->base.login_ok )
	{
		user->module->triger->Printf(0, "!!!!!!!!!!!!%s@%s 断线\n",user->base.username,user->broke.m_broker_name.c_str());
		E15_Debug::Log(0, "!!!!!!!!!!!!%s@%s 断线\n",user->base.username,user->broke.m_broker_name.c_str());

		user->base.login_ok = 0;
		user->module->triger->OnTradeDisConnect(user,day);
	}
	user->base.login_ok = 0;
	if( lt )
	{
		OnTradeConnected(delay);
		return ;
	}

	user->module->triger->Printf(0, "!!!!!!!!!!!! %s 当前时间柜台不可登录，稍后自动登录 %s@%s\n",user->base.apiname,user->base.username,user->broke.m_broker_name.c_str());
	E15_Debug::Log(0, "!!!!!!!!!!!! %s 当前时间柜台不可登录，稍后自动登录%s@%s\n",user->base.apiname,user->base.username,user->broke.m_broker_name.c_str());

	user->broke.m_trade->Stop(); //非可交易时间，底层资源释放

	trade_relogin_flag = 1;
}

void Trade_Handler::RestartTrade()
{
	if( user->base.login_ok )
		return ;
	user->broke.m_trade->Stop();
	trade_relogin_flag = 1;

	user->broke.m_trade->ReLogin(1);
}

void Trade_Handler::OnCheckTimer(unsigned int day,unsigned int ms)
{
	//更新持仓盈亏
	do
	{
		if( user->module->quote_only )
			break;
		if( !user->broke.m_trade )
			break;
		if( !user->broke.m_trade->IsLoginTime(day, ms) )
			break;
		if( !user->trade )
			break;
		if( !user->trade->trade_record )
			break;
		//更新策略持仓盈亏
		long long money = user->base.money + 0.0000000001;
		user->trade->trade_record->UpdateMoney(day,ms,money);

		Trader_UserTask * t = (Trader_UserTask * )user->trade->m_tasks->Head(0);
		while( t )
		{
			long long profit = (t->bundle->ins->depth->base.nPrice - t->pos.task_open_price)*(t->pos.Volume_Opened - t->pos.Volume_Closed);
			if( t->pos.Direct < 0 )
				profit = -profit;

			user->trade->trade_record->UpdateProfit(t->bundle->ins->nick_id, &t->req.uuid, t->bundle->ins->depth->base.nActionDay, t->bundle->ins->depth->base.nTime, profit);
			t = (Trader_UserTask * )t->Next();
		}
	}while(0);
	do
	{	//确保到不可交易时间后重新登录系统
		if( trade_relogin_flag )
			break;
		if( user->base.login_ok )
			break;
		if( !user->broke.m_trade )
			break;
		if( user->broke.m_trade->IsLoginTime(day, ms) )
			break;

		user->module->triger->Printf(0, "!!!!!!!!!!!! %s 当前时间柜台不可登录，稍后自动登录 %s@%s\n",user->broke.m_apiname.c_str(),user->base.username,user->broke.m_broker_name.c_str());
		E15_Debug::Log(0, "!!!!!!!!!!!! %s 当前时间柜台不可登录，稍后自动登录%s@%s\n",user->broke.m_apiname.c_str(),user->base.username,user->broke.m_broker_name.c_str());

		user->broke.m_trade->Stop(); //非可交易时间，底层资源释放
		trade_relogin_flag = 1;
		user->base.login_ok = 0;
/*		if( !user->broke.m_quote )
			break;
		user->broke.m_quote->Stop();*/
	}while(0);

	do
	{
		if( !trade_relogin_flag )
			break;
		if( !user->broke.m_trade )
			break;
		if( !user->broke.m_trade->IsLoginTime(day, ms) )
			break;
		OnTradeConnected(0);
//		user->broke.m_quote->ReLogin();
	}while(0);

}

void Trade_Handler::doRtnOrder(InstrumentUserDataBundle * ins,E15_TIF_OrderData * ctp,Trader_OrderItem * task_order)
{
	if( ctp->OrderSysID()->Length() == 0 )
		return ;
	E15_String key;
	key.Strcpy(ins->ins->nick_id);
	key.Addch('@', 1);
	key.Memcat(ctp->OrderSysID()->c_str(),ctp->OrderSysID()->Length() );
	Trader_OrderInfo * order = (Trader_OrderInfo *)user->trade->m_order_hash->LookupSI(key.c_str(),ins->ins->info->product->exchange_id);

	do
	{
		//处理回调
		if( !ctp->is_finish )
			break;
		if( order )
		{
			user->trade->m_order_hash->RemoveSI(key.c_str(),ins->ins->info->product->exchange_id);
			order->order.Trade_Volume = ctp->VolumeTraded;
			order->order.order->VolumeTraded = ctp->VolumeTraded;
			user->module->triger->OnOrderFinish(user, ins->ins->user_obj->app_ins, order->order.order);

			order->Remove();
			if( !order->ar_ref )
			{
				delete order;
				order = 0;
			}
			break;
		}
		if( ctp->is_query )
			break;
		if( task_order )
			break;
		if( ctp->VolumeTraded > 0 )
			break;
		m_mgr.pos.Direct = ctp->Direction;
		m_mgr.pos.Task_Volume = ctp->VolumeTotalOriginal;
		m_mgr.pos.Volume_Opened = 0;

		const char * errmsg = ctp->Msg()->c_str();
		if( ctp->open_close )
			user->module->triger->OnOpenFailed(user, ins->ins->user_obj->app_ins, &m_mgr.callback,errmsg);
		else
			user->module->triger->OnCloseFailed(user, ins->ins->user_obj->app_ins, &m_mgr.callback ,errmsg);
	}while(0);

	if( ctp->is_finish )
	{
		delete order;
		return ;
	}

	int begin = 0;
	if( !order )
	{
		begin = 1;
		order = new Trader_OrderInfo(ins->ins->info,&user->id);

		order->nick_id = ins->ins->nick_id;
		user->trade->m_order_hash->SetAtSI(order,key.c_str(),ins->ins->info->product->exchange_id);
		user->trade->m_orders->PutTail(order);

		order->order.order->OrderSysID()->Memcpy(ctp->OrderSysID()->c_str(),ctp->OrderSysID()->Length() );
		order->order.order->InstrumentID = ins->ins->info->base->id;
		order->order.order->direct = ctp->Direction;
		order->order.order->price = ctp->price;
		order->order.order->amplification = ctp->amplification;
		order->order.Order_Volume = ctp->VolumeTotalOriginal;

		order->order.order->VolumeTotalOriginal = ctp->VolumeTotalOriginal;
		order->order.order->ExchangeID()->Strcpy(ins->ins->info->product->exchange);
		order->order.order->sid[0] = ctp->sid[0];
		order->order.order->sid[1] = ctp->sid[1];
		order->order.order->sid[2] = ctp->sid[2];

		order->order.order->order_day = ctp->order_day;
		order->order.order->order_time = ctp->order_time;
		order->order.order->open_close = ctp->open_close;
	}

	order->order.Trade_Volume = ctp->VolumeTraded;
	order->order.order->VolumeTraded = ctp->VolumeTraded;

	if( begin )
		order->order.order->callback = user->module->triger->OnOrderBegin(user, ins->ins->user_obj->app_ins, order->order.order,0);
	else
		user->module->triger->OnOrderStatus(user, ins->ins->user_obj->app_ins, order->order.order);
}


void Trade_Handler::doCancelOrder(E15_QIF_Instrument * ins,E15_String * key)
{
	Trader_OrderInfo * order = (Trader_OrderInfo *)m_trade.m_order_hash->LookupSI(key->c_str(),ins->info->product->exchange_id);
	if( !order )
		return ;
	user->broke.m_trade->CancelOrder(order->order.order);

}
