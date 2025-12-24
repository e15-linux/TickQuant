#include "E15_debug.h"

#include "bundle.h"
#include "strategy_ins.h"

#include "strategy_engine.h"
#include "product_bundle.h"

E15_StrategyBundleObj::E15_StrategyBundleObj(E15_StrategyPluginObj * obj,E15_QIF_Instrument * _ins)
{
	ins = _ins;
	del_func = 0;

	triger = 0;
	data = 0;
	cbdata = 0;
	log = 0;
	plugin = obj;
	trade = 0;
	info = 0;
	thread_index = 0;

	total_profit = 0;

	disable_open.open = 0;

	m_limit.disable.ins = &disable_open;
	m_limit.disable.user = &disable_open;
	m_limit.cancel = 0;
	m_limit.time_info = 0;
	trade_limit = &m_limit;

	m_limit.pre_state = TradeTimeType_Open;

	group_info.name = "";
	group_info.vol = 0;

	group_info.hash = ins->info->hash;

	group_info.bundle_pos = 0;

	group_data.buy = 0;
	group_data.sell = 0;
	group_data.data = 0;

	m_group.callback = 0;
	m_group.info = &group_info;
	m_group.plugin_data = &group_data;
	m_group.total = &total_volume;

	group_info.product_cnt = 0;
	group_info.products = 0;
	group_info.trade_limit.group = 0;
	group_info.trade_limit.ins = 0;

	m_group.product_bundle = &product_bundle;
	group = &m_group;
	group_index = 0;
	params.ins = 0;
	params.product = 0;

	if( !obj )
		return ;
	E15_StrategyPluginObjItem * plugin = (E15_StrategyPluginObjItem *)obj;
	m_limit.disable.user = &plugin->disable_open;

	E15_TreeItem * ti = plugin->product.PeekItem(1,ins->product->id);
	if( !ti )
		return ;

	ProductBundleRef * ref = (ProductBundleRef *)ti->user_obj;
	group_info.name = ref->bundle->group.info->name;
	group_info.hash = ref->bundle->group.info->hash;
	group_info.vol = ref->vol;
	m_group.plugin_data = ref->bundle->group.plugin_data;

	group_info.trade_limit.group = ref->bundle->trade_limit.group;
	group_info.trade_limit.ins = ref->bundle->trade_limit.ins;

	group_info.product_cnt = ref->bundle->group.info->product_cnt;
	group_info.products = ref->bundle->group.info->products;

	m_group.product_bundle = ref->bundle->group.info->products[ref->index];
	group_index = ref->index;
}

E15_StrategyBundleObj::~E15_StrategyBundleObj()
{
	do
	{
		if( !del_func )
			break ;
		if( !data )
			break ;
		del_func(data);
	}while(0);
}

void E15_StrategyBundleObj::SetData( void * d,void (*f)(void *))
{
	data = d;
	del_func = f;
}

void E15_StrategyBundleObj::SetThreadHash(long h)
{
	group_info.hash = h;
//	hash = h;
}

#include "strategy_evt.h"

TradeTimeType E15_StrategyBundleObj::CheckTimeStatus(const MarketDepthBase2 *base)
{
	if( m_limit.tg )
		m_limit.tg->CheckTime(base->nTime);
	return m_limit.time_info->current_state;
}


E15_StrategyBundle * Create_E15_StrategyBundle(E15_StrategyPluginObj * obj,E15_QIF_Instrument * ins)
{
	return new E15_StrategyBundleObj(obj,ins);
}
