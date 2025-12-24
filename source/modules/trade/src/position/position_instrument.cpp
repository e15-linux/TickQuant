#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <time.h>
#include <unistd.h>

#include "E15_system.h"
#include "E15_debug.h"

#include "stock_msg.h"

#include "E15_trade_api.h"

#include "instrument_mgr.h"
#include "position_instrument.h"
#include "trade_instrument.h"

#include "trade_handler.h"

#include "user_helper.h"

void Delete_HistoryPosition(Trader_History * obj)
{
	delete obj;
}

HistoryPosRef::HistoryPosRef()
{
	item = 0;
	history = 0;
}

HistoryPosRef::~HistoryPosRef()
{
	if( !history )
		return ;
	history->ref = 0;
};

Trader_HistoryPosition::Trader_HistoryPosition()
{
	TradeID = 0;
}

Trader_HistoryPosition::~Trader_HistoryPosition()
{
}

Trader_History::Trader_History(TradePosition * _pos)
{
	ref = 0;
	m_buy_pre = new E15_Queue(0,0);
	m_sell_pre = new E15_Queue(0,0);
	m_buy_today = new E15_Queue(0,0);
	m_sell_today = new E15_Queue(0,0);

	settlement = 0;
	total = 0;
	margin = 0;
	pos = _pos;

}

Trader_History::~Trader_History()
{
	delete m_buy_pre;
	delete m_sell_pre;

	delete m_buy_today;
	delete m_sell_today;


	delete ref;
}


int cmp_history_pos(Trader_HistoryPosition * obj1,Trader_HistoryPosition * obj2,void * param)
{
	if( obj1->date  == obj2->date )
	{
		if( obj1->TradeID > obj2->TradeID )
			return 1;
		return -1;
	}
	if( obj1->date  < obj2->date )
		return -1;

	return 1;
}

inline void PutPos(E15_Queue *  q,Trader_HistoryPosition * pos)
{
	Trader_HistoryPosition * ref = (Trader_HistoryPosition*)q->Tail(0);
	if( !ref )
	{
		q->PutTail(pos);
		return ;
	}

	while( ref )
	{
		if( cmp_history_pos(ref,pos,0) < 0 )
		{
			ref->AddAfter(pos);
			return ;
		}

		ref = (Trader_HistoryPosition*)ref->Pre();
	}

	q->PutHead(pos);
}

void Trader_History::PutBuyToday(Trader_HistoryPosition * pos)
{
	PutPos(m_buy_today,pos);
}

void Trader_History::PutBuyPre(Trader_HistoryPosition * pos)
{
	PutPos(m_buy_pre,pos);
}

void Trader_History::PutSellToday(Trader_HistoryPosition * pos)
{
	PutPos(m_sell_today,pos);
}

void Trader_History::PutSellPre(Trader_HistoryPosition * pos)
{
	PutPos(m_sell_pre,pos);
}

