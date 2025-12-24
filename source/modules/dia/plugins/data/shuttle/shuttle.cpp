#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "E15_debug.h"
#include "E15_system.h"
#include "E15_queue.h"

#include "shuttle.h"

DiaShuttleHandler::DiaShuttleHandler()
{
	m_tlbs = new E15_Queue(0,0);
	pre = 0;
	current = 0;

	vol_total = 0;
	max_price = 0;
	min_price = 0;

	price = 0;
	shuttle_dir = 0;
}


DiaShuttleHandler::~DiaShuttleHandler()
{
	delete current;
	delete pre;
	pre = 0;
	current = 0;
	delete m_tlbs;
}



void DiaShuttleHandler::Init(E15_ContractInfo *ins,DiaType * driver,DiaType * self,DiaHistoryNeed * history) //初始化，加载历史数据等操作
{
	dt_self = self;
	history->bar_cnt = 1;
	history->data_cnt = 1;
}


DiaData * DiaShuttleHandler::OnHistoryBar(DiaDriverData * driver,const DiaKlineData * k,DiaType * dt)
{
	return 0;
}


void DiaShuttleHandler::Reset()
{

	delete current;
	current = 0;
	delete pre;
	pre = 0;


	m_tlbs->RemoveAll();
}


DiaData * DiaShuttleHandler::OnData(DiaDriverData * driver)
{
	price = GetPrice(current,driver->depth_info->tickdata);
	if( !current)//新增
	{
		max_price = price;
		min_price = price;
		current = NewTLB(driver->depth_info->tickdata,price);
		current->base._value = price;

		return current;
	}

	if( min_price == max_price )
	{
		if( price == min_price )
		{
			current->base._volume_tick += driver->depth_info->tickdata->base->tick_volume;
			return 0;//没有任何变化
		}
		if( price < min_price )
		{
			min_price = price;
			current->kdata.min_item.price = price;
		}
		else if( price > max_price )
		{
			max_price = price;
			current->kdata.max_item.price = price;
		}
	}

	if( price > max_price)
	{
		current->base._state = 2;
		current->base._type = 1;
		if( shuttle_dir > 0 )
			shuttle_dir++;
		else
			shuttle_dir = 1;

		long long price_x = price;
		if( price > (max_price + (dt_self->param+1)*driver->ins->product->price_tick ) )
			price_x = price - (dt_self->param+1)*driver->ins->product->price_tick;

		m_tlbs->PutTail( current );
		current->kdata.close_item.price = price_x;
		current->kdata.max_item.price = price_x;
		if( pre )
		{
			current->kdata.min_item.price = pre->kdata.max_item.price ;
			current->kdata.open_item.price = pre->kdata.max_item.price ;
		}
		else
		{
			current->kdata.min_item.price = max_price;
			current->kdata.open_item.price = max_price;
		}

		while( m_tlbs->Count() > dt_self->param)
		{
			delete m_tlbs->RemoveHead(0);
		}

		TrigerNotify(driver,current,2);
		pre = current ;
		if( price > price_x )
		{
			//跳开的情况，为避免一根巨大的线影响后续数据，切分出几个小的
			price_x += driver->ins->product->price_tick;
			for(  ;price_x < price;price_x+= driver->ins->product->price_tick)
			{
				current = NewTLB(driver->depth_info->tickdata,price_x);
				current->kdata.min_item.price = pre->kdata.max_item.price ;
				current->kdata.open_item.price = pre->kdata.max_item.price ;
				current->kdata.max_item.price = price_x;
				current->base._state = 2;
				current->base._type = 1;
				m_tlbs->PutTail( current );
				TrigerNotify(driver,current,1);
				pre = current;
			}
			while( m_tlbs->Count() > dt_self->param)
			{
				delete m_tlbs->RemoveHead(0);
			}
		}
		current = NewTLB(driver->depth_info->tickdata,price);
		current->kdata.min_item.price = pre->kdata.max_item.price ;
		current->kdata.open_item.price = pre->kdata.max_item.price ;
		current->kdata.max_item.price = price;

		locationMinMaxPrice();

		max_price = price;

		return current;
	}

	if( price < min_price)
	{
		current->base._state = 2;
		current->base._type = -1;
		if( shuttle_dir < 0 )
			shuttle_dir--;
		else
			shuttle_dir = -1;

		m_tlbs->PutTail(current);
		long long price_x = price;
		if( (price + (dt_self->param+1)*driver->ins->product->price_tick ) < min_price )
		{
			//跳开的情况，为避免一根巨大的线影响后续数据，切分出几个小的
			price_x = price + dt_self->param*driver->ins->product->price_tick;
		}
		current->kdata.close_item.price = price_x;
		current->kdata.min_item.price = price_x;
		if( pre )
		{
			current->kdata.max_item.price = pre->kdata.min_item.price ;
			current->kdata.open_item.price = pre->kdata.min_item.price ;
		}
		else
		{
			current->kdata.max_item.price = min_price;
			current->kdata.open_item.price = min_price;
		}

		while( m_tlbs->Count() > dt_self->param)
		{
			delete m_tlbs->RemoveHead(0);
		}

		TrigerNotify(driver,current,2);
		pre = current;

		if( price  < price_x )
		{
			//跳开的情况，为避免一根巨大的线影响后续数据，切分出几个小的
			price_x -= driver->ins->product->price_tick;
			for(  ;price_x > price; price_x -= driver->ins->product->price_tick)
			{
				current = NewTLB(driver->depth_info->tickdata,price_x);
				current->kdata.max_item.price = pre->kdata.min_item.price ;
				current->kdata.open_item.price = pre->kdata.min_item.price ;
				current->kdata.min_item.price = price_x;
				current->base._state = 2;
				current->base._type = -1;
				m_tlbs->PutTail( current );
				TrigerNotify(driver,current,1);
				pre = current;
			}
			while( m_tlbs->Count() > dt_self->param)
			{
				delete m_tlbs->RemoveHead(0);
			}
		}
		current = NewTLB(driver->depth_info->tickdata,price);
		current->kdata.max_item.price = pre->kdata.min_item.price ;
		current->kdata.open_item.price = pre->kdata.min_item.price ;
		current->kdata.min_item.price = price;

		locationMinMaxPrice();
		min_price = price;

		return current;
	}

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
	return current ;

}


long long DiaShuttleHandler::GetPrice(DiaKlineData *tlb,const MarketDepthFull * depth)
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

DiaKlineData * DiaShuttleHandler::NewTLB(const MarketDepthFull * depth,long long price_x)
{
	DiaKlineData * tlb = new DiaKlineData();
	tlb->base._volume_tick = depth->base->tick_volume;

	tlb->base._date = depth->base->nActionDay; //对于周线，则为周的最后一天日期
	tlb->base._seq = NextTicks(tlb->base._date);

	tlb->base._volume_total = depth->base->iVolume;
	tlb->base._value = price_x;

	tlb->base.OpenInterest = depth->base->OpenInterest;
	tlb->base._time = depth->base->nTime;
	tlb->base._trade_date = depth->base->nTradeDay;

	tlb->kdata.open_item.price = price_x;
	tlb->kdata.open_item.date = depth->base->nActionDay;
	tlb->kdata.open_item.time = depth->base->nTime;
	tlb->kdata.open_item.seq = depth->base->nTime;

	tlb->kdata.close_item.price = price_x;
	tlb->kdata.close_item.date = depth->base->nActionDay;
	tlb->kdata.close_item.time = depth->base->nTime;
	tlb->kdata.close_item.seq = depth->base->nTime;

	tlb->kdata.min_item.price = price_x;
	tlb->kdata.min_item.date = depth->base->nActionDay;
	tlb->kdata.min_item.time = depth->base->nTime;
	tlb->kdata.min_item.seq = depth->base->nTime;

	tlb->kdata.max_item.price = price_x;
	tlb->kdata.max_item.date = depth->base->nActionDay;
	tlb->kdata.max_item.time = depth->base->nTime;
	tlb->kdata.max_item.seq = depth->base->nTime;


	return tlb;
}

void DiaShuttleHandler::locationMinMaxPrice()
{
	DiaKlineData * tlb = (DiaKlineData*)m_tlbs->Head(0);
	if(!tlb)
		return;
	max_price = tlb->kdata.max_item.price;
	min_price = tlb->kdata.min_item.price;
	tlb = (DiaKlineData*)tlb->Next();
	while(tlb){
		if(max_price < tlb->kdata.max_item.price)
			max_price = tlb->kdata.max_item.price;

		if(min_price > tlb->kdata.min_item.price)
			min_price = tlb->kdata.min_item.price;
		tlb = (DiaKlineData*)tlb->Next();
	}

}

E15_dia_plugin_API DiaHandler * CreateDiaHandler()
{
	return new DiaShuttleHandler;
}

static DiaTypeInfo l_info = {DiaDrawType_Data,0,0,-1,1};

E15_dia_plugin_API const DiaTypeInfo * GetDiaTypeInfo()
{
	return &l_info;
}
