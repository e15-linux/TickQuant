#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "E15_debug.h"
#include "E15_system.h"
#include "E15_queue.h"

#include "staff.h"


DiaStaffHandler::DiaStaffHandler()
{
	pre = 0;
	current = 0;

	vol_total = 0;
	price = 0;

	staff_day = 0;
	staff_level = 0;//-5~5
	staff_step1 = 0;
	staff_step2 = 0;

	for( int i = 0;i < 11 ; i++)
	{
		staff_list[i].price = 0;
		staff_list[i].type = 0;
	}
}


DiaStaffHandler::~DiaStaffHandler()
{
	delete current;
	delete pre;
	pre = 0;
	current = 0;
}



void DiaStaffHandler::Init(E15_ContractInfo *ins,DiaType * driver,DiaType * self,DiaHistoryNeed * history) //初始化，加载历史数据等操作
{
	dt_self = self;
}


DiaData * DiaStaffHandler::OnHistoryBar(DiaDriverData * driver,const DiaKlineData * k,DiaType * dt)
{
	return 0;
}


void DiaStaffHandler::Reset()
{
	delete current;
	current = 0;
	delete pre;
	pre = 0;
}

void DiaStaffHandler::UpdateCurrent(DiaDriverData * driver)
{
	current->base._value = price;
	current->kdata.close_item.price = price;

	current->kdata.close_item.date = driver->depth_info->tickdata->base->nActionDay;
	current->kdata.close_item.seq = driver->data->base._seq;
	current->kdata.close_item.time = driver->depth_info->tickdata->base->nTime;
	current->base._volume_tick += driver->depth_info->tickdata->base->tick_volume;

	if( price > current->kdata.max_item.price )
		current->kdata.max_item.price = price;
	if( price < current->kdata.min_item.price )
		current->kdata.min_item.price = price;
}

#define level_max 7

int price_level[] =
{
		0,0,
		1,1,
		2,2,2,2,
		3,3,3,3,3,3,3,3,
		4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,
		5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,
		6,6,6,6,6,6,6,6,6,6,6,6,6,6,6,6,6,6,6,6,6,6,6,6,6,6,6,6,6,6,6,6,6,6,6,6,6,6,6,6,6,6,6,6,6,6,6,6,6,6,6,6,6,6,6,6,6,6,6,6,6,6,6,6,
		7
};

DiaData * DiaStaffHandler::OnData(DiaDriverData * driver)
{
	if( driver->ins->product->type_e == E15_InstrumentType_customizedCombination )
		return 0;
	if( 0 == driver->depth_info->tickdata->base->nTradeDay )
		return 0;
	long long diff;
	int step;
	int i;
	price = GetPrice(current,driver->depth_info->tickdata);


	if( !current || staff_day != driver->depth_info->tickdata->base->nTradeDay )
	{
		//初始化线谱
		staff_day = driver->depth_info->tickdata->base->nTradeDay;

		staff_list[level_max].price = driver->depth_info->tickdata->fix->PreClose;
		long long h = driver->depth_info->tickdata->base->dyn.UpperLimitPrice - driver->depth_info->tickdata->fix->PreClose;
		staff_step1 = h >> level_max;
		staff_step1 -= (staff_step1 % driver->ins->product->price_tick);
		if( staff_step1 < 2 *driver->ins->product->price_tick)
			staff_step1 = 2 *driver->ins->product->price_tick;

		for( i=1; i <= level_max ;i++ )
		{
			staff_list[i+level_max].price  = driver->depth_info->tickdata->fix->PreClose + (staff_step1 << i);
			staff_list[i+level_max].price_down = (staff_list[i+ level_max].price + staff_list[i+level_max -1].price) / 2;
			staff_list[i+level_max-1].price_up = staff_list[i+level_max].price_down;
		}



		h = driver->depth_info->tickdata->fix->PreClose - driver->depth_info->tickdata->base->dyn.LowerLimitPrice;
		staff_step2 = h >> level_max;
		staff_step2 -= (staff_step2 % driver->ins->product->price_tick);

		if( staff_step2 < 2 *driver->ins->product->price_tick )
			staff_step2 = 2 *driver->ins->product->price_tick;
		for( i=1; i <= level_max ;i++ )
		{
			staff_list[level_max-i].price  = driver->depth_info->tickdata->fix->PreClose - (staff_step2 << i);
			staff_list[level_max-i].price_up = (staff_list[level_max-i].price + staff_list[level_max-i +1].price) / 2;
			staff_list[level_max-i+1].price_down = staff_list[level_max-i].price_up;
		}

		for( i = 1;i < (level_max*2) ; i++)
		{
			staff_list[i].price_max = staff_list[i+1].price - driver->ins->product->price_tick;
			staff_list[i].price_min = staff_list[i-1].price + driver->ins->product->price_tick;
		}

		staff_list[0].price_down = driver->depth_info->tickdata->base->dyn.LowerLimitPrice;
		staff_list[0].price_min = driver->depth_info->tickdata->base->dyn.LowerLimitPrice;
		staff_list[level_max*2].price_max= driver->depth_info->tickdata->base->dyn.UpperLimitPrice;
		staff_list[level_max*2].price_up = driver->depth_info->tickdata->base->dyn.UpperLimitPrice;


		if( price >= driver->depth_info->tickdata->fix->PreClose )
		{
			diff = price - driver->depth_info->tickdata->fix->PreClose;
			step = diff / staff_step1;
			if( step > ((1 << level_max ) - 1 ) )
				step = ((1 << level_max ) - 1 );
			staff_level = price_level[step] + level_max;
		}
		else
		{
			diff = driver->depth_info->tickdata->fix->PreClose - price ;
			step = diff / staff_step2;
			if( step > ((1 << level_max ) - 1 ) )
				step = ((1 << level_max ) - 1 );
			staff_level = level_max - price_level[step];
		}

		if( price <= staff_list[staff_level].price_down )
			staff_list[staff_level].type = -1;
		else if( price >= staff_list[staff_level].price_up )
			staff_list[staff_level].type = 1;

		current = NewTLB(driver->depth_info->tickdata);
		current->base._value = price;

		//E15_Debug::Printf(0, "%s staff_level = %d ,staff_step=%lld,,%lld\n",driver->ins->id,staff_level,staff_step1,staff_step2);
		return current;
	}

	do
	{
		if( price > staff_list[staff_level].price_max )
			break;
		if( price < staff_list[staff_level].price_min )
			break;

		//级别未变
		if( staff_list[staff_level].type == 0 )
		{
			if( price <= staff_list[staff_level].price_down )
				staff_list[staff_level].type = -1;
			else if( price >= staff_list[staff_level].price_up )
				staff_list[staff_level].type = 1;

			if( staff_list[staff_level].type == 0 ) //类型未变
			{
				UpdateCurrent(driver);
				return current;
			}
			//类型改变，生成新的K
			current->base._type = staff_list[staff_level].type;
			current = NewTLB(driver->depth_info->tickdata);
			return current;
		}

		if( staff_list[staff_level].type > 0 )
		{
			if( price > staff_list[staff_level].price )
			{
				UpdateCurrent(driver);
				return current;
			}
			staff_list[staff_level].type = 0;
			current = NewTLB(driver->depth_info->tickdata);
			return current;
		}
		else
		{
			if( price < staff_list[staff_level].price )
			{
				UpdateCurrent(driver);
				return current;
			}
			staff_list[staff_level].type = 0;
			current = NewTLB(driver->depth_info->tickdata);
			return current;
		}
		return current;

	}while(0);

	//原来的级别清理掉
	//int old_level = staff_level;
	staff_list[staff_level].type = 0;
	if( price >= driver->depth_info->tickdata->fix->PreClose )
	{
		diff = price - driver->depth_info->tickdata->fix->PreClose;
		step = diff / staff_step1;
		if( step > ((1 << level_max ) - 1 ) )
			step = ((1 << level_max ) - 1 );
		staff_level = price_level[step] + level_max;
	}
	else
	{
		diff = driver->depth_info->tickdata->fix->PreClose - price ;
		step = diff / staff_step2;
		if( step > ((1 << level_max ) - 1 ) )
			step = ((1 << level_max ) - 1 );
		staff_level = level_max - price_level[step];
	}

	if( price <= staff_list[staff_level].price_down )
		staff_list[staff_level].type = -1;
	else if( price >= staff_list[staff_level].price_up )
		staff_list[staff_level].type = 1;

	current = NewTLB(driver->depth_info->tickdata);
	current->base._value = price;

	return current;

}


long long DiaStaffHandler::GetPrice(DiaKlineData *tlb,const MarketDepthFull * depth)
{
	if( !tlb )
		return depth->base->nPrice;

	if(depth->base->nPrice > price )
	{//一买上涨r
		if( depth->base->bid_ask.Bid > price )
			price = depth->base->bid_ask.Bid;
	}
	else if(depth->base->nPrice < price ){//一卖下降
		if( depth->base->bid_ask.Ask < price )
			price = depth->base->bid_ask.Ask;
	}
	return price;
}

DiaKlineData * DiaStaffHandler::NewTLB(const MarketDepthFull * depth)
{
	DiaKlineData * tlb = new DiaKlineData();
	tlb->base._volume_tick = depth->base->tick_volume;

	tlb->base._date = depth->base->nActionDay; //对于周线，则为周的最后一天日期
	tlb->base._seq = NextTicks(tlb->base._date);

	tlb->base._volume_total = depth->base->iVolume;
	tlb->base._value = price;

	tlb->base.OpenInterest = depth->base->OpenInterest;
	tlb->base._time = depth->base->nTime;
	tlb->base._trade_date = depth->base->nTradeDay;

	tlb->kdata.open_item.price = price;
	tlb->kdata.open_item.date = depth->base->nActionDay;
	tlb->kdata.open_item.time = depth->base->nTime;
	tlb->kdata.open_item.seq = depth->base->nTime;

	tlb->kdata.close_item.price = price;
	tlb->kdata.close_item.date = depth->base->nActionDay;
	tlb->kdata.close_item.time = depth->base->nTime;
	tlb->kdata.close_item.seq = depth->base->nTime;

	tlb->kdata.min_item.price = price;
	tlb->kdata.min_item.date = depth->base->nActionDay;
	tlb->kdata.min_item.time = depth->base->nTime;
	tlb->kdata.min_item.seq = depth->base->nTime;

	tlb->kdata.max_item.price = price;
	tlb->kdata.max_item.date = depth->base->nActionDay;
	tlb->kdata.max_item.time = depth->base->nTime;
	tlb->kdata.max_item.seq = depth->base->nTime;


	return tlb;
}


E15_dia_plugin_API DiaHandler * CreateDiaHandler()
{
	return new DiaStaffHandler;
}

static DiaTypeInfo l_info = {DiaDrawType_Data,0,0,-1,1};

E15_dia_plugin_API const DiaTypeInfo * GetDiaTypeInfo()
{
	return &l_info;
}
