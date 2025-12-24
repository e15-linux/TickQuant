#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "dia_tick.h"
#include "E15_debug.h"
#include "E15_system.h"

DiaTickHandler::DiaTickHandler()
{
	current = new DiaTickData;
	tradingDay = 0;
	iTurnover = 0;
	iVolume = 0;
	depth_buffer.minute = &minute;
	minute.minute = 0;
	minute.reserve = 0;
	nPrice = -1;
}


DiaTickHandler::~DiaTickHandler()
{
	delete current;
}

void DiaTickHandler::ReadIni(E15_Ini * ini)
{
}


void DiaTickHandler::Init(E15_ContractInfo *contract,DiaType * driver,DiaType * self,DiaHistoryNeed * history) //初始化，加载历史数据等操作
{
	self_type = self;
}

void DiaTickHandler::Reset()
{
	current->Reset();
	memset(&current->tdata,0,sizeof(current->tdata));
	tradingDay = 0;
	iTurnover = 0;
	minute.minute = 0;
	minute.reserve = 0;

}

DiaData * DiaTickHandler::OnStatus(DiaDriverData * driver,const TradeStatus * iStatus)
{
	return 0;
}

int DiaTickHandler::do_on_depth(const MarketDepthFull * depth)
{
	unsigned int tick_volume = depth->base->tick_volume;
	do
	{
		if( self_type->param < 2 )
			break;
		if(  iVolume == depth->base->iVolume )
			return 0;
		if( self_type->param < 3 )
		{
			if( depth->base->iVolume > iVolume)
				tick_volume = depth->base->iVolume - iVolume;
			iVolume = depth->base->iVolume;
			break;
		}
		if( nPrice == depth->base->nPrice )
			return 0;
		if( depth->base->iVolume > iVolume)
			tick_volume = depth->base->iVolume - iVolume;
		iVolume = depth->base->iVolume;
		nPrice = depth->base->nPrice;
	} while (0);
	
	current->tdata.depth.base = *depth->base;
	current->tdata.depth.fix = *depth->fix;
	current->tdata.depth.minute = *depth->minute;
	current->tdata.ask_bid_cnt = depth->bid_ask_cnt;
	if( current->tdata.ask_bid_cnt > 10 )
		current->tdata.ask_bid_cnt = 10;

	for( int i=0; i<current->tdata.ask_bid_cnt;i++ )
	{
		current->tdata.ask_bid[i] = depth->bid_ask[i];
	}

	current->base._volume_tick = tick_volume;
	current->base._date = depth->base->nActionDay; //对于周线，则为周的最后一天日期
	current->base._seq = depth->base->nTime;

	current->base._volume_total = depth->base->iVolume;
	current->base._value = depth->base->nPrice;
	current->base.OpenInterest = depth->base->OpenInterest;
	current->base._time = depth->base->nTime;
	current->base._trade_date = depth->base->nTradeDay;
	if( tradingDay == depth->base->nTradeDay )
		current->base._pv_tick = depth->base->iTurnover - iTurnover;
	else
	{
		tradingDay = depth->base->nTradeDay;
		iTurnover =  depth->base->iTurnover;
		current->base._pv_tick = depth->base->iTurnover;
	}
	current->base._state = 2;
	current->base._value = depth->base->nPrice;
	current->base._pv_total = depth->base->iTurnover;
	return 1;
}

DiaData * DiaTickHandler::OnData(DiaDriverData * driver) //输入一个数据，可能产生一个新的数据,用来做链式反应
{
	if( !driver->depth_info->min_block )
	{
		if( !do_on_depth(driver->depth_info->tickdata) )
			return 0;
		return current;
	}
	
	//高速回测
	for( int i=0; i< driver->depth_info->min_block->items.item_cnt; i++ )
	{
		MarketDepthFull * depth = driver->depth_info->min_block->At(&depth_buffer,i);
		if( !depth )
			return 0;
		if( do_on_depth(depth) )
			TrigerNotify(driver,current,1);
	}
	return 0;
}


E15_dia_plugin_API DiaHandler * CreateDiaHandler()
{
    return new DiaTickHandler;
}

static DiaTypeInfo l_info = {DiaDrawType_Data,0,0,-1,1};

E15_dia_plugin_API const DiaTypeInfo * GetDiaTypeInfo()
{
	return &l_info;
}
