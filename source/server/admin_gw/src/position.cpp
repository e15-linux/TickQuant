#include "position.h"
#include "price_info.h"

StrategyPositionItem::StrategyPositionItem()
{
	volume = 0;
	price = 0; //开仓价
	dir = 0;		//多空

	ins = 0;
}

StrategyPositionItem::~StrategyPositionItem()
{

}

StrategyPositionById::StrategyPositionById()
{
	m_hash = new E15_Intmap;
	price = 0;
}

StrategyPositionById::~StrategyPositionById()
{
	delete m_hash;
	price->ref->UnRef();
}



PositionItem::PositionItem()
{
	price = 0;

	today.buy_price = 0;	//今仓
	today.volume_buy = 0;	//今仓
	today.sell_price = 0;	//今仓
	today.volume_sell = 0;	//今仓

	pre.buy_price = 0;	//今仓
	pre.volume_buy = 0;	//今仓
	pre.sell_price = 0;	//今仓
	pre.volume_sell = 0;	//今仓

	cache.is_change = 0;
	cache.margin = 0;
	cache.settlement = 0;
	cache.total = 0;
}

PositionItem::~PositionItem()
{
	price->ref->UnRef();
}


