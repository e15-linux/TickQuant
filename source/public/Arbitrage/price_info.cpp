#include "price_info.h"

PriceItem::PriceItem()
{
	price = 0;
	ask = 0;
	bid = 0;
	old_ask = 0 ;
	old_bid = 0;

	vol_ask = 0;
	vol_bid = 0;
	nTime = 0;

	nTradingDay = 0;

	index = 0;

	upper = 0;
	lower = 0;

	dt.uuid = 0;
}


PriceItem::~PriceItem()
{
}

long long PriceItem::PriceDiff(MarketDepthData * depth,Arbitrage_Instrument *instrument[2])
{
	if( instrument[0]->price.price == 0 )
		return 0;
	if( instrument[1]->price.price == 0 )
		return 0;

	if ( depth->base.uuid < (dt.uuid + 500) )
		return 0;

	dt.uuid = depth->base.uuid;

	old_ask = ask;
	old_bid = bid;

	price = (instrument[1]->price.price/instrument[1]->helper->info->price_tick) - (instrument[0]->price.price/instrument[0]->helper->info->price_tick) ;
	ask = (instrument[1]->price.ask/instrument[1]->helper->info->price_tick) - (instrument[0]->price.ask/instrument[0]->helper->info->price_tick) ;
	bid = (instrument[1]->price.bid/instrument[1]->helper->info->price_tick) - (instrument[0]->price.ask/instrument[0]->helper->info->price_tick) ;

	vol_ask = instrument[0]->price.vol_ask < instrument[0]->price.vol_ask ? instrument[0]->price.vol_ask : instrument[1]->price.vol_ask;
	vol_bid = instrument[0]->price.vol_bid < instrument[0]->price.vol_bid ? instrument[0]->price.vol_bid : instrument[1]->price.vol_bid;

	nTime = depth->base.nTime;
	nTradingDay = depth->base.nTradeDay;

	index++;

	return price;
}


Arbitrage_Instrument::Arbitrage_Instrument()
{
	helper = 0;
	arbitrage = new E15_Queue(0,0);

}

Arbitrage_Instrument::~Arbitrage_Instrument()
{
	delete arbitrage;
}
