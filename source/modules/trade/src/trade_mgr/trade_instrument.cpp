#include <string.h>

#include "E15_system.h"
#include "E15_debug.h"
#include "E15_server.h"

#include "E15_trade_api.h"
#include "instrument_mgr.h"

#include "trade_instrument.h"
#include "position_instrument.h"

#include "broker_msg.h"
#include "order_item.h"
#include "user_data.h"
#include "user_helper.h"
#include "user_handler.h"

#include "trade_task.h"

InstrumentTradeInfo::InstrumentTradeInfo()
{
	memset(&position,0,sizeof(position) );
	m_wait_close_task = new E15_Queue(0,0);
	m_wait_open_task = new E15_Queue(0,0);

	m_wait_cancel_order = new E15_Queue(0,0);

	hash_user = new E15_Intmap();
	hash_ctp = new E15_Strmap();

	history = 0;

	OpenInterest = 0;
	need_subscribe = 0;
	sync_time = 0;
	log = 0;
	arbitrage = 0;
}

InstrumentTradeInfo::~InstrumentTradeInfo()
{
	delete hash_user;
	delete hash_ctp;

	delete history;

	delete m_wait_close_task;
	delete m_wait_open_task;

	delete m_wait_cancel_order;

	delete arbitrage;

}

struct  close_out_val
{
	int vol;
	double money ; //
	double profit;
	double charge;
};

inline void close_pos_from_q(InstrumentUserDataBundle * item,E15_TIF_TradeData * ctp,E15_Queue * q,close_out_val * o,int dir,int today)
{
	Trader_HistoryPosition * pos = (Trader_HistoryPosition*)q->Head(0);

	while ( pos )
	{
		if( pos->volume > (ctp->volume - o->vol ) )
		{
			pos->volume -= (ctp->volume - o->vol);
			o->money += (ctp->volume - o->vol) * pos->price;

			if( today )
			{
				o->profit += (dir*( ctp->price - pos->price ))*(ctp->volume - o->vol)*item->ins->info->product->Multiple;

				o->charge += item->ins->depth->base.nPrice *(ctp->volume - o->vol)*item->ins->info->product->Multiple * (item->info.rate->charge->close_today_dyn/100000000.0);
				o->charge += (ctp->volume - o->vol)*item->info.rate->charge->close_today_fix;
			}
			else
			{
				o->profit += ( dir*(ctp->price - item->ins->depth->fix.PreSettlementPrice) )*(ctp->volume - o->vol)*item->ins->info->product->Multiple;

				o->charge += item->ins->depth->base.nPrice *(ctp->volume - o->vol)*item->ins->info->product->Multiple * (item->info.rate->charge->close_dyn/100000000.0);
				o->charge += (ctp->volume - o->vol)*item->info.rate->charge->close_fix;
			}

			o->vol = ctp->volume ;

			break;
		}

		o->vol += pos->volume;
		o->money += pos->volume * pos->price;

		if( today )
		{
			o->profit += (dir*( ctp->price - pos->price ))*pos->volume*item->ins->info->product->Multiple;
			o->charge += item->ins->depth->base.nPrice * pos->volume*item->ins->info->product->Multiple * (item->info.rate->charge->close_today_dyn/100000000.0);
			o->charge += pos->volume*item->info.rate->charge->close_today_fix;
		}
		else
		{
			o->profit +=  ( dir*(ctp->price - item->ins->depth->fix.PreSettlementPrice) )*pos->volume*item->ins->info->product->Multiple;

			o->charge += item->ins->depth->base.nPrice * pos->volume*item->ins->info->product->Multiple * (item->info.rate->charge->close_dyn/100000000.0);
			o->charge += pos->volume*item->info.rate->charge->close_fix;
		}


		delete pos;

		if( o->vol == ctp->volume )
			break;
		pos = (Trader_HistoryPosition*)q->Head(0);
	}

	o->profit /= item->ins->info->product->magnification;
	o->charge /= item->ins->info->product->magnification;

}


long long InstrumentTradeInfo::doUpdateHistoryClose_SHFE_IME(InstrumentUserDataBundle * ins,E15_TIF_TradeData * ctp,E15_TradeUserHelper * user)
{
	//上期所+能源所
	double price  = 0;
	close_out_val val = {0};
	long long profit = 0;
	if( ctp->close_today == 1 )
	{ //平今仓
		if( ctp->Direction > 0)
		{ //平空仓
			close_pos_from_q(ins,ctp,ins->trade_obj->history->m_sell_today,&val,-1,1);
			//调整今仓的平均价
			profit += val.profit;
			if( val.vol > 0 )
			{
				ins->trade_obj->position.close_total.sell += val.vol;
				ins->trade_obj->position.volume.sell -= val.vol;
				ins->trade_obj->position.profit.sell += val.profit;
				ins->trade_obj->position.profit.charge += val.charge;

				user->base.profit += val.profit;
				user->base.charge += val.charge;

				price = history->pos->today.sell_price * history->pos->today.volume_sell - val.money;
				history->pos->today.volume_sell -= val.vol;

				if( history->pos->today.volume_sell > 0 )
					history->pos->today.sell_price = price / history->pos->today.volume_sell;
			}

			return profit;
		}
		//平多仓
		close_pos_from_q(ins,ctp,history->m_buy_today,&val,1,1);
		profit += val.profit;
		if( val.vol > 0 )
		{
			ins->trade_obj->position.close_total.buy += val.vol;
			ins->trade_obj->position.volume.buy -= val.vol;
			ins->trade_obj->position.profit.buy += val.profit;
			ins->trade_obj->position.profit.charge += val.charge;

			user->base.profit += val.profit ;
			user->base.charge += val.charge ;
			//调整今仓的平均价
			price = history->pos->today.buy_price * history->pos->today.volume_buy - val.money;
			history->pos->today.volume_buy -= val.vol;

			if( history->pos->today.volume_buy > 0 )
				history->pos->today.buy_price = price / history->pos->today.volume_buy;
		}

		return profit;
	}

	//平昨仓

	if( ctp->Direction > 0 )
	{ //平空仓
		close_pos_from_q(ins,ctp,history->m_sell_pre,&val,-1,0);
		profit += val.profit;
		if( val.vol > 0 )
		{
			ins->trade_obj->position.close_total.sell += val.vol;
			ins->trade_obj->position.volume.sell -= val.vol;
			ins->trade_obj->position.profit.sell += val.profit;
			ins->trade_obj->position.profit.charge += val.charge;

			user->base.profit += val.profit ;
			user->base.charge += val.charge ;
			//调整昨仓的平均价
			price = history->pos->pre.sell_price * history->pos->pre.volume_sell - val.money;
			history->pos->pre.volume_sell -= val.vol;

			if( history->pos->pre.volume_sell > 0 )
				history->pos->pre.sell_price = price / history->pos->pre.volume_sell;
		}

		return profit;
	}
	//平多仓
	close_pos_from_q(ins,ctp,history->m_buy_pre,&val,1,0);
	profit += val.profit;
	if( val.vol > 0 )
	{
		ins->trade_obj->position.close_total.buy += val.vol;
		ins->trade_obj->position.volume.buy -= val.vol;
		ins->trade_obj->position.profit.buy += val.profit;
		ins->trade_obj->position.profit.charge += val.charge;

		user->base.profit += val.profit;
		user->base.charge += val.charge ;

		//调整昨仓的平均价
		price = history->pos->pre.buy_price * history->pos->pre.volume_buy - val.money;
		history->pos->pre.volume_buy -= val.vol;

		if( history->pos->pre.volume_buy > 0 )
			history->pos->pre.buy_price = price / history->pos->pre.volume_buy;
	}
	return profit;
}

long long InstrumentTradeInfo::doUpdateHistoryClose_Other(InstrumentUserDataBundle * ins,E15_TIF_TradeData * ctp ,E15_TradeUserHelper * user)
{
	double price  = 0;
	close_out_val val = {0};
	//其他不区分平今平昨指令的交易所
	long long profit = 0;
	if( ctp->Direction > 0 )
	{ //平空仓
		//先平昨，再平今
		close_pos_from_q(ins,ctp,history->m_sell_pre,&val,-1,0);
		profit += val.profit;
		if( val.vol > 0 )
		{
			user->base.profit += val.profit;
			user->base.charge += val.charge ;
			//调整昨仓的平均价
			price = history->pos->pre.sell_price * history->pos->pre.volume_sell - val.money;
			history->pos->pre.volume_sell -= val.vol;

			if( history->pos->pre.volume_sell > 0 )
				history->pos->pre.sell_price = price / history->pos->pre.volume_sell;
			else
				history->pos->pre.sell_price = 0;
		}

		if( val.vol >= ctp->volume )
			return profit;

		//再平今
		ctp->volume -= val.vol;

		val.money = 0;
		val.vol = 0;
		val.profit = 0;
		val.charge = 0;
		close_pos_from_q(ins,ctp,history->m_sell_today,&val,-1,1);
		profit += val.profit;
		if( val.vol > 0 )
		{
			ins->trade_obj->position.close_total.sell += val.vol;
			ins->trade_obj->position.profit.sell = val.profit;

			user->base.profit += val.profit;
			user->base.charge += val.charge;
			//调整今仓的平均价
			price = history->pos->today.sell_price * history->pos->today.volume_sell - val.money;
			history->pos->today.volume_sell -= val.vol;

			if( history->pos->today.volume_sell > 0 )
				history->pos->today.sell_price = price / history->pos->today.volume_sell;
			else
				history->pos->today.sell_price = 0;
		}

		return profit;
	}

	//先平昨，再平今
	close_pos_from_q(ins,ctp,history->m_buy_pre,&val,1,0);
	profit += val.profit;
	if( val.vol > 0 )
	{
		user->base.profit += val.profit;
		user->base.charge += val.charge;
		//调整昨仓的平均价
		price = history->pos->pre.buy_price * history->pos->pre.volume_buy - val.money;
		history->pos->pre.volume_buy -= val.vol;

		if( history->pos->pre.volume_buy > 0 )
			history->pos->pre.buy_price = price / history->pos->pre.volume_buy;
		else
			history->pos->pre.buy_price = 0;
	}

	if( val.vol >= ctp->volume )
		return profit;

	//再平今
	ctp->volume -= val.vol;

	val.money = 0;
	val.vol = 0;
	val.profit = 0;
	val.charge = 0;

	close_pos_from_q(ins,ctp,history->m_buy_today,&val,1,1);
	profit += val.profit;
	ins->trade_obj->position.close_total.buy += val.vol;
	ins->trade_obj->position.profit.buy = val.profit;

	user->base.profit += val.profit;
	user->base.charge += val.charge;
	//调整今仓的平均价
	price = history->pos->today.buy_price * history->pos->today.volume_buy - val.money;
	history->pos->today.volume_buy -= val.vol;

	if( history->pos->today.volume_buy > 0 )
		history->pos->today.buy_price = price / history->pos->today.volume_buy;
	else
		history->pos->today.buy_price = 0;
	return profit;
}

long long InstrumentTradeInfo::doUpdateHistoryClose(InstrumentUserDataBundle * item,E15_TIF_TradeData * ctp,E15_TradeUserHelper * user )
{
	item->trade_obj->OpenInterest -= ctp->volume;
	if( !item->trade_obj->history )
		return 0;

	long long profit = 0;
	if( item->ins->info->product->close_today_flag )
	{
		profit = doUpdateHistoryClose_SHFE_IME(item,ctp ,user);
	}
	else
	{
		profit = doUpdateHistoryClose_Other(item,ctp ,user);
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

		//单独处理
//完全平仓，后续不会计算，在这里单独处理
		user->PosProfit.total -= history->total;
		user->PosProfit.settlement -= history->settlement;
		user->Margin -= history->margin;

		user->base.PosProfit.total = user->PosProfit.total / item->ins->info->product->magnification;
		user->base.PosProfit.settlement = user->PosProfit.settlement / item->ins->info->product->magnification;
		user->base.Margin = (user->Margin/1000000.0) / item->ins->info->product->magnification;

		user->base.money = user->base.Equity + user->charge - user->base.charge + user->base.PosProfit.settlement ;//+ h->base.profit;


		delete item->trade_obj->history;
		item->trade_obj->history = 0;

	}while(0);

	return profit;
}


int InstrumentTradeInfo::doUpdateHistoryOpen(InstrumentUserDataBundle * item,E15_TIF_TradeData * ctp ,unsigned int trading_day,int calc_charge,E15_TradeUserHelper * user)
{
	user->data->log->Printf(0, "[%u:%u:%s] %s %lld %ld  doUpdateHistoryOpen\n",ctp->date,ctp->time,ctp->TradeID()->c_str(),ctp->ins,ctp->price,ctp->volume);
	item->trade_obj->OpenInterest += ctp->volume;

	do
	{
		if( !calc_charge )
			break;
		if( item->info.rate->charge->day < ctp->date )
			break;
		long long charge = ctp->price*ctp->volume *item->ins->info->product->Multiple * (item->info.rate->charge->open_dyn/100000000.0);
		charge += ctp->volume*item->info.rate->charge->close_fix;
		charge /= item->ins->info->product->magnification;
		position.profit.charge += charge;
		user->base.charge += charge ;
	}while(0);

	do
	{
		if( !history )
			break;
		if( ((history->pos->pre.volume_buy + history->pos->today.volume_buy ) == 0 )
			&& ((history->pos->pre.volume_sell + history->pos->today.volume_sell ) == 0) )
			break; //持仓为0
		if( need_subscribe )
			break;
		need_subscribe = 1;//需要订阅行情
		//订阅行情()
		if( user->broke.m_quote )
			user->broke.m_quote->SubscribeMarketData(item->ins->info->base->id, &item->ins->info->product->exchange_info);
	}while(0);


	if (!history )
	{
		history = new Trader_History(&position);

		history->ref = new HistoryPosRef;
		history->ref->history = history;
		history->ref->item = item;

		user->trade->position->PutTail(item->trade_obj->history->ref);
	}

	Trader_HistoryPosition * pos = new Trader_HistoryPosition;
	pos->volume = ctp->volume;
	pos->price = ctp->price;
	pos->date = ctp->date;
	pos->time = ctp->time;
	pos->TradeID = ctp->nTradeID;

	double price = 0;

	if( ctp->Direction > 0 )
	{
		if(  (ctp->date >= trading_day )   )
		{//今仓
			item->trade_obj->history->PutBuyToday(pos);

			price = item->trade_obj->history->pos->today.buy_price *item->trade_obj->history->pos->today.volume_buy + ctp->volume * ctp->price;
			item->trade_obj->history->pos->today.volume_buy += ctp->volume ;

			item->trade_obj->history->pos->today.buy_price = price / history->pos->today.volume_buy;
		}
		else
		{
			item->trade_obj->history->PutBuyPre(pos);

			price = history->pos->pre.buy_price *history->pos->pre.volume_buy + ctp->volume * ctp->price;
			item->trade_obj->history->pos->pre.volume_buy += ctp->volume ;
			item->trade_obj->history->pos->pre.buy_price = price / history->pos->pre.volume_buy;
		}
	}
	else
	{
		if(  ctp->date >= trading_day )
		{//今仓

			history->PutSellToday(pos);

			price = history->pos->today.sell_price *history->pos->today.volume_sell + ctp->volume * ctp->price;
			history->pos->today.volume_sell += ctp->volume ;

			history->pos->today.sell_price = price / history->pos->today.volume_sell;
		}
		else //昨仓
		{
			history->PutSellPre(pos);
			price = history->pos->pre.sell_price *history->pos->pre.volume_sell + ctp->volume * ctp->price;
			history->pos->pre.volume_sell += ctp->volume ;//- ctp->status;
			history->pos->pre.sell_price = price / history->pos->pre.volume_sell;
		}
	}
	return 1;
}


int InstrumentTradeInfo::doUpdateHistory(InstrumentUserDataBundle * ins,E15_TIF_TradeData * ctp ,unsigned int trading_day,E15_TradeUserHelper * user,Trader_OrderItem * order)
{
	int vol = ctp->volume;//可能变更了ctp->volume的值，这里把数值保存并恢复)
	if( !order && ins->ins->info->product->exchange_id >= FUTURE_HK_ )
	{
		//外盘，只有买卖开仓，无平仓，所以需要单独处理
		if( ctp->Direction < 0 )
		{
			int buy_vol = 0;
			if( ins->trade_obj->history)
				buy_vol = ins->trade_obj->history->pos->pre.volume_buy + ins->trade_obj->history->pos->today.volume_buy ;
			if( buy_vol == 0 )
			{
				//开空仓
				doUpdateHistoryOpen(ins,ctp,trading_day,!ctp->is_query ,user);
				ctp->volume = vol;
				ctp->open_close = 1;
				return 1;
			}
			//先处理平多仓
			if( ctp->volume <= buy_vol )
			{
				long long profit = doUpdateHistoryClose(ins,ctp,user);
				do
				{
					if( !order )
						break;
					if( !order->task )
						break;
					if( !user->trade )
						break;
					if( !user->trade->trade_record )
						break;
					user->trade->trade_record->UpdateProfit(ins->ins->nick_id, &order->task->req.uuid, ins->ins->depth->base.nActionDay, ins->ins->depth->base.nTime, profit);
				}while(0);
				ctp->volume = vol;
				ctp->open_close = 0;
				return 1;
			}
			//开空仓
			ctp->volume = vol - buy_vol;
			doUpdateHistoryOpen(ins,ctp,trading_day,!ctp->is_query,user);
			ctp->volume = vol;
			ctp->open_close = 1;
			return 1;
		}
		else
		{
			int sell_vol = 0;
			if( ins->trade_obj->history)
				sell_vol = ins->trade_obj->history->pos->pre.volume_sell + ins->trade_obj->history->pos->today.volume_sell ;
			if( sell_vol == 0 )
			{
				//开多仓
				doUpdateHistoryOpen(ins,ctp,trading_day,!ctp->is_query,user);
				ctp->volume = vol;
				ctp->open_close = 1;
				return 1;
			}
			//先处理平空仓
			if( ctp->volume <= sell_vol )
			{
				long long profit = doUpdateHistoryClose(ins,ctp,user);
				do
				{
					if( !order )
						break;
					if( !order->task )
						break;
					if( !user->trade )
						break;
					if( !user->trade->trade_record )
						break;
					user->trade->trade_record->UpdateProfit(ins->ins->nick_id, &order->task->req.uuid, ins->ins->depth->base.nActionDay, ins->ins->depth->base.nTime, profit);
				}while(0);
				ctp->volume = vol;
				ctp->open_close = 0;
				return 1;
			}
			//开多仓
			ctp->volume = vol - sell_vol;
			doUpdateHistoryOpen(ins,ctp,trading_day,!ctp->is_query,user);
			ctp->volume = vol;
			ctp->open_close = 1;
			return 1;
		}

		return 1;
	}

	//国内盘

	if( ctp->open_close > 0 )
	{
		doUpdateHistoryOpen(ins,ctp,trading_day,!ctp->is_query,user);
		ctp->volume = vol;
		return 1;
	}
	long long profit = doUpdateHistoryClose(ins,ctp,user);
	do
	{
		if( !order )
			break;
		if( !order->task )
			break;
		if( !user->trade )
			break;
		if( !user->trade->trade_record )
			break;
		user->trade->trade_record->UpdateProfit(ins->ins->nick_id, &order->task->req.uuid, ins->ins->depth->base.nActionDay, ins->ins->depth->base.nTime, profit);
	}while(0);
	ctp->volume = vol;

	return 1;
}


int InstrumentTradeInfo::OnDayChange(unsigned int day)
{
	if( !history )
		return 0;
	//需要把所有仓位转为历史持仓
	int is_change = 0;
	if( history->pos->today.volume_buy > 0 )
	{
		is_change = 1;
		history->pos->pre.buy_price = (history->pos->pre.buy_price * history->pos->pre.volume_buy + history->pos->today.buy_price * history->pos->today.volume_buy) / (history->pos->pre.volume_buy + history->pos->today.volume_buy);
		history->pos->pre.volume_buy += history->pos->today.volume_buy;
		history->pos->today.volume_buy = 0;
		history->pos->today.buy_price = 0;
	}
	if( history->pos->today.volume_sell > 0 )
	{
		is_change = 1;
		history->pos->pre.sell_price = (history->pos->pre.sell_price * history->pos->pre.volume_sell + history->pos->today.sell_price * history->pos->today.volume_sell) / (history->pos->pre.volume_sell + history->pos->today.volume_sell);
		history->pos->pre.volume_sell += history->pos->today.volume_sell;
		history->pos->today.volume_sell = 0;
		history->pos->today.sell_price = 0;
	}

	Trader_HistoryPosition * pos = (Trader_HistoryPosition *) history->m_buy_today->Head(0);
	while(pos)
	{
		history->m_buy_pre->PutTail( pos );
		pos = (Trader_HistoryPosition *) history->m_buy_today->Head(0);
	}

	pos = (Trader_HistoryPosition *) history->m_sell_today->Head(0);
	while(pos)
	{
		history->m_sell_pre->PutTail( pos );
		pos = (Trader_HistoryPosition *) history->m_sell_today->Head(0);
	}

	if( is_change && bundle->ins->user_obj->app_ins)
	{
		position.callback = bundle->h->m_user->module->triger->OnPositionChange(
				bundle->h->m_user,
				bundle->ins->user_obj->app_ins,
				&position);
	}

	return is_change;
}

