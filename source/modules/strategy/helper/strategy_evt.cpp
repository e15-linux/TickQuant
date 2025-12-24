#include <string.h>
#include "E15_debug.h"
#include "strategy_evt.h"

E15_StrategyModuleDelObj::E15_StrategyModuleDelObj()
{
	obj = 0;
	func = 0;
	dispatch = 0;
}

E15_StrategyModuleDelObj::~E15_StrategyModuleDelObj()
{
	if( func )
		func(obj);
}

E15_StrategyUserEvt::E15_StrategyUserEvt(E15_StrategyPluginObjItem * item)
{
	pi = item;
	user = 0;
	sync_time = 0;
	bundle = 0;
	position = 0;
	price = 0;
	Trade_Volume = 0;
	cb = 0;
}

E15_StrategyUserEvt::~E15_StrategyUserEvt()
{

}

E15_StrategyAdminEvt::E15_StrategyAdminEvt(E15_String * s)
{
	plugins = 0;
	cmd = s;
}

E15_StrategyAdminEvt::~E15_StrategyAdminEvt()
{
	delete cmd;
	plugins = 0;
}

E15_ProductInsStatusEvt::E15_ProductInsStatusEvt(E15_StrategyPluginObjItem * item)
{
	pi = item;
	status = 0;
	day = 0;
	hhmiss = 0;
}
E15_ProductInsStatusEvt::~E15_ProductInsStatusEvt()
{

}


TradeTimeRangeNode::TradeTimeRangeNode()
{

}

TradeTimeRangeNode::~TradeTimeRangeNode()
{

}

TradeTimeRangeGroup::TradeTimeRangeGroup(const char * name)
{
	g_name = name;
	disable.begin = 0;
	disable.close = 0;
	disable.end = 0;


	m_info.current = &disable;
	pre_state = TradeTimeType_Invalid;
	m_info.current_state = TradeTimeType_Invalid;

	info = &m_info;

	range_cnt = 0;
	for( int i=0;i<5; i++)
		range[i] = 0;
}

TradeTimeRangeGroup::~TradeTimeRangeGroup()
{

}

void TradeTimeRangeGroup::AddRange(TradeTimeRange * r)
{
	if( range_cnt >= 5 )
		return ;

	range[range_cnt] = r;
	range_cnt++;
}

const TradeTimeRange * TradeTimeRangeGroup::TradeTimeRange_Calc(const TradeTimeRange * range ,unsigned int t,TradeTimeType & tt)
{
	if( t < range->begin )
		return 0;
	if( t > range->end )
		return 0;

	if( t > range->close )
		tt = TradeTimeType_NoOpen;
	else
		tt = TradeTimeType_Open;
	return range;
}

void TradeTimeRangeGroup::CheckTime(unsigned int t)
{
	const TradeTimeRange * r = 0;
	pre_state = info->current_state;

	if( info->current == &disable )
	{
		for( int i=0;i<range_cnt; i++)
		{
			r = TradeTimeRange_Calc(range[i],t,info->current_state);
			if( r )
				break;
		}

		if( !r )
			return ;
		//从非交易进入可交易
		info->current = r;
		E15_Debug::Printf(0,"%s 进入交易时间\n",g_name);
		return ;
	}

	do
	{
		r = TradeTimeRange_Calc(info->current,t,info->current_state);
		if( r )
			break;
		for( int i=0;i<range_cnt; i++)
		{
			r = TradeTimeRange_Calc(range[i],t,info->current_state);
			if( r )
				break;
		}
		if( r )
			break;
		info->current = &disable;
		info->current_state = TradeTimeType_Invalid;
		E15_Debug::Printf(0,"%s 进入非交易时间\n",g_name);
		return ;
	}while(0);

	info->current = r;
	if( info->current_state == pre_state )
		return;

	if( info->current_state == TradeTimeType_Open)
	{
		E15_Debug::Printf(0,"%s 进入可开仓交易时间\n",g_name);
	}
	else
	{
		E15_Debug::Printf(0,"%s 当前进入非开仓时间，准备平仓\n",g_name);
	}
}


int do_check_time_range(TradeTimeRangeGroup * tg,E15_QIF_Instrument * ins)
{
	tg->CheckTime(ins->depth->base.nTime);
	return 0;
}
