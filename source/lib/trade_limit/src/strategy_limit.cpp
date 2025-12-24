#include <stdlib.h>

#include "strategy_limit.h"


int del_product_obj(E15_TreeItem * ti,void * p);
int del_instrument_obj(E15_TreeItem * ti,void * p);

int open_disable(E15_TradeLimitData * limit)
{
	if( limit->buy > 0 )
		return 0;
	if( limit->sell > 0)
		return 0;
	return 1;
}

E15_StrategyLimit::E15_StrategyLimit()
{
	//默认情况下，买卖加仓都允许
	ctrl.main.buy = 1;
	ctrl.main.sell = 1;
	ctrl.main.over = 1;

	ctrl.product.dominat = 1; //默认情况下，打开主力
	ctrl.product.minor = 0;   //默认情况下，打开主力
	ctrl.product.normal = 0;

	//必须显式配置品种/合约的开仓权限，否则不能开仓，策略里面需要自行开设
	ctrl.volume.buy = 0;
	ctrl.volume.sell = 0;
	ctrl.volume.over = 0;

	id = -1;
}

E15_StrategyLimit::~E15_StrategyLimit()
{
	m_data.Each(0, del_product_obj , 0);
	m_data.Each(1, del_instrument_obj, 0);
}


E15_Object * Create_StrategyLimit(void *)
{
	return new E15_StrategyLimit;
}

int del_product_obj(E15_TreeItem * ti,void * p)
{
	delete (E15_TradeLimitData*)ti->user_obj;
	ti->user_obj = 0;
	return 0;
}

int del_instrument_obj(E15_TreeItem * ti,void * p)
{
	delete (E15_TradeLimitData*)ti->user_obj;
	ti->user_obj = 0;
	return 0;
}
