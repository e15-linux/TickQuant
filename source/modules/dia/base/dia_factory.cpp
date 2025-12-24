#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "dia_pri.h"

#include "DiaTypeMap.h"
#include "dia_factory.h"
#include "dia_plugin_conf.h"
#include "E15_quote_api.h"
#include "dia_base.h"

DiaDriverDataHelper::DiaDriverDataHelper()
{
	history_flag = 0;
	fh = 0;
}

DiaDriverDataHelper::~DiaDriverDataHelper()
{

}

DiaFactoryHelper::DiaFactoryHelper(DiaPluginMgr * _plugins )
{
	m_tick.minute = &minute;
	m_data.plugins = _plugins;
	m_data.dia = &m_dia;

	bar_min.class_name = "kline";
	bar_min.name = "分钟";
	bar_min.param = 1;
	bar_min.bar_type = dia_get_bar_type(bar_min.class_name,bar_min.name);

	m_tickP.raw = (DiaType * )m_dia.sys_tick;
	m_tickP.rawdata.base._state = 2;

	bar_type_dt[0].class_name = "tick";
	bar_type_dt[0].name = "tick";
	bar_type_dt[0].param = 1;
	bar_type_dt[0].bar_type = BarType_Tick;

	bar_type_dt[1].class_name = "brickP";
	bar_type_dt[1].name = "brick";
	bar_type_dt[1].param = 25;
	bar_type_dt[1].bar_type = BarType_BrickP;

	bar_type_dt[2].class_name = "brickT";
	bar_type_dt[2].name = "brick";
	bar_type_dt[2].param = 20;
	bar_type_dt[2].bar_type = BarType_BrickT;

	bar_type_dt[3].class_name = "kline";
	bar_type_dt[3].name = "分钟";
	bar_type_dt[3].param = 1;
	bar_type_dt[3].bar_type = BarType_MinK;

	bar_type_dt[4].class_name = "kline";
	bar_type_dt[4].name = "小时";
	bar_type_dt[4].param = 1;
	bar_type_dt[4].bar_type = BarType_HourK;

	bar_type_dt[5].class_name = "kline";
	bar_type_dt[5].name = "日";
	bar_type_dt[5].param = 1;
	bar_type_dt[5].bar_type = BarType_DayK;

	for( int i=0; i< 6; i++ )
		bar_type[i] = &bar_type_dt[i];
}

int release_handler_map(DiaType * dia,DiaType * parent,void *)
{
	if( dia->children )
		dia->children->RemoveAll();
	return 0;
}

DiaFactoryHelper::~DiaFactoryHelper()
{

}


void DiaFactoryHelper::Reset()
{
	m_dia.Each(release_handler_map, 0);
}


struct DiaFactoryInitParam
{
	DiaFactoryData * df;
	DiaTypeMap *map;
};

void DiaFactoryHelper::InitHandler( DiaTypeMap * dia) //对应的处理器
{
	m_dia.Clear();
	m_dia.Clone(dia,1);

	int cnt = m_dia.sys_tick->children->Count();
	E15_Debug::Printf(0,"!!!!!!!!!! %p dia data cnt=%d\n",m_dia.sys_tick->children,cnt);
}


void DiaFactoryHelper::RemoveData(const char * cls_name,const char * name,long param)
{
	DiaType * x = m_dia.Peek(cls_name, name, param, DiaType_Invalid);
	if( !x )
		return ;
	x->disable = 1;
}

static int do_disable_tag(DiaType * tag,DiaType * parent,void * )
{
	tag->disable = 1;
	return 0;
}

void DiaFactoryHelper::RemoveTag(const char * cls,const char * name,long param)
{
	m_dia.EachTag(do_disable_tag, cls, name, param, 0);
}

struct DiaInstrumentInitParam
{
	E15_DiaBundle * bundle;
	DiaFactoryHelper * fh;
	DiaFactoryData * df;
	InstrumentDiaInfo * ins;
};

int init_handler_4_ins(DiaType * dia,DiaType * parent,DiaInstrumentInitParam * p)
{
	if( dia->localIndex > p->ins->cnt )
		return 0;

	if( p->ins->handlers[dia->localIndex] )
		return 0;

	p->ins->handlers[dia->localIndex] = p->df->plugins->GetHandler(dia);


	if( p->ins->handlers[dia->localIndex] )
	{
/*		E15_Debug::Printf(0, "init_handler_4_ins %s ,localIndex=%u,dia=%s:%s:%ld,dt=%p,children=%p\n",
				p->ins->dd.ins->id,dia->localIndex,dia->class_name,dia->name,dia->param,
				dia,dia->children);*/
		DiaType * driver  = p->df->dia->Peek(dia->parent_index);
		if( !driver )
			driver = p->df->raw;

		DiaHistoryNeed hn;
		hn.bar_cnt = 0;
		hn.data_cnt = 0;
		p->ins->handlers[dia->localIndex]->DiaHandler::Init(p->ins->dd.ins, driver, dia, &hn); //确保被调用
		p->ins->handlers[dia->localIndex]->Init(p->ins->dd.ins, driver, dia, &hn);
		p->ins->handlers[dia->localIndex]->Reset();


		do
		{
			if( hn.data_cnt <= 0 )
				break;
			if(dia->parent_index == DiaType_Invalid)
			{
				dia->history_need = hn.bar_cnt;
				dia->history_init = 1;
				if( p->fh->history_bar_need < hn.data_cnt * hn.bar_cnt )
					p->fh->history_bar_need = hn.data_cnt * hn.bar_cnt;
			}
			else
			{
				if( p->fh->history_bar_need < hn.data_cnt * driver->history_need )
					p->fh->history_bar_need = hn.data_cnt * driver->history_need;
			}
		}while(0);
		//1分钟K线暂时不加载，等其他级别加载完毕再统一加载500根，确保执行顺序
	}
	return 0;
}

//每个合约在处理行情前都需要初始化
void DiaFactoryHelper::Init4Instrument(E15_DiaBundle * bundle) //初始化合约数据
{
	unsigned int i;
	unsigned int cnt = m_dia.CountAll()+1;
	if( bundle->info->cnt < cnt )
	{
		DiaHandler ** h = new DiaHandler*[cnt];
		for(i= 0; i<  bundle->info->cnt; i++)
			h[i] = bundle->info->handlers[i];
		for(i= bundle->info->cnt; i<  cnt; i++)
			h[i] = 0;

		bundle->info->cnt = cnt;
		delete[] bundle->info->handlers;
		bundle->info->handlers = h;
	}

	bundle->info->dd.fh = this;
	bundle->info->dd.ins = bundle->ins->info;

	DiaInstrumentInitParam p;
	p.bundle = bundle;
	p.ins = bundle->info;
	p.df = &m_data;
	p.fh = this;

	history_bar_need = 0;
	//E15_Debug::Printf(0, " DiaFactoryHelper::Init4Instrument(%s) %p --> %p\n",info->id,ret,user_data);
	m_dia.Each( (int (*)(DiaType * ,DiaType *,void * ))init_handler_4_ins, &p);

	//在这里加载历史数据
	//先加载日线，8根
	//再加载小时	64根
	//再加载1分钟	128根//(需要超过1天，保证分钟级别seq都是正确的)
	if( bundle->history )
	{
		bundle->history->LoadBar(this, bundle, bar_type[BarType_DayK - BarType_Tick ], 8);
		bundle->history->LoadBar(this, bundle, bar_type[BarType_HourK - BarType_Tick ], 64);
		bundle->history->LoadBar(this, bundle, bar_type[BarType_MinK - BarType_Tick ], 128);
	}

	bundle->triger->OnInitFinish(bundle);
}

int call_tick_handler(DiaTypeRef * ref,tick_handler_param * p)
{
	if( ref->dia->localIndex >  p->bundle->info->cnt )
		return 0;
	if( ref->dia->disable  )
		return 0; //当前被禁止
	if( !p->bundle->info->handlers[ref->dia->localIndex] )
		return 0;

	p->bundle->info->handlers[ref->dia->localIndex]->m_pri->CallDataHandler( p->bundle->info->handlers[ref->dia->localIndex], p->bundle->info, &p->rawdata, p->raw);
	return 0;
}

void do_ResetDiaBundle(E15_DiaBundle * bundle)
{
	bundle->info->latest.uuid = 0;
	for( int i=0; i< 5;i++)
	{
		//bundle->info->latest[i].uuid = 0;
		bundle->info->first[i].uuid = 0;
	}
	for( unsigned int i=0; i< bundle->info->cnt; i++)
	{
		if( bundle->info->handlers[i] )
		{
			bundle->info->handlers[i]->Reset();
			bundle->info->handlers[i]->DiaHandler::Reset();
		}
	}
}
//原始数据，需要加工
void DiaFactoryHelper::OnTick(E15_DiaBundle * bundle,const MarketDepthFull * tickdata,int history_flag)
{
	if( bundle->info->first[2].uuid == 0 )
		bundle->info->first[2].uuid = tickdata->base->uuid;

	else if( tickdata->base->uuid < bundle->info->first[2].uuid )
	{
		//更古老的数据出现，则整个数据都需要重新更正
		do_ResetDiaBundle(bundle);
	}

	bundle->info->dd.history_flag = history_flag;
	bundle->info->dd.depth_info = &m_tickP.depth;

	m_tickP.bundle = bundle;
	if( tickdata->base->uuid < bundle->info->latest.uuid )
		return ;
	bundle->info->latest.uuid = tickdata->base->uuid ;

	m_tickP.rawdata.base._value = tickdata->base->nPrice;
	m_tickP.rawdata.base.uuid = tickdata->base->uuid;
	m_tickP.rawdata.base._volume_tick = tickdata->base->tick_volume;
	m_tickP.rawdata.base._trade_date = tickdata->base->nTradeDay;
	m_tickP.rawdata.base._time = tickdata->base->nTime;

	m_tickP.depth.tickdata = tickdata;
	m_tickP.depth.first = tickdata;
	m_tickP.depth.min_block = 0;


	bundle->info->dd.bundle->triger->Begin(bundle,&m_tickP.depth,history_flag);
	m_dia.sys_tick->children->each((int (*)(E15_Object *,void *))call_tick_handler, &m_tickP);
	bundle->info->dd.bundle->triger->End(bundle, &m_tickP.depth,history_flag);
}

void DiaFactoryHelper::OnTick(E15_DiaBundle * bundle,const E15_DepthMinBlock * min_block,int history_flag )
{
	MarketDepthMinuteInfo minute;
	MarketDepthFull depth_buffer;
	depth_buffer.minute = &minute;

	MarketDepthFull * depth = min_block->At(&depth_buffer,min_block->items.item_cnt - 1);
	if( !depth )
		return;

	if( bundle->info->first[2].uuid == 0 )
		bundle->info->first[2].uuid = depth->base->uuid;

	else if( depth->base->uuid < bundle->info->first[2].uuid )
	{
		//更古老的数据出现，则整个数据都需要重新更正
		do_ResetDiaBundle(bundle);
	}

	bundle->info->dd.history_flag = history_flag;
	bundle->info->dd.depth_info = &m_tickP.depth;

	m_tickP.bundle = bundle;
	if( depth->base->uuid < bundle->info->latest.uuid )
		return ;
	bundle->info->latest.uuid = depth->base->uuid ;

	m_tickP.rawdata.base._value = depth->base->nPrice;
	m_tickP.rawdata.base.uuid = depth->base->uuid;
	m_tickP.rawdata.base._volume_tick = depth->base->tick_volume;
	m_tickP.rawdata.base._trade_date = depth->base->nTradeDay;
	m_tickP.rawdata.base._time = depth->base->nTime;

	m_tickP.depth.first = min_block->At(&depth_buffer,0);
	m_tickP.depth.tickdata = depth;
	m_tickP.depth.min_block = min_block;
	
	bundle->info->dd.bundle->triger->Begin(bundle,&m_tickP.depth,history_flag);
	m_dia.sys_tick->children->each((int (*)(E15_Object *,void *))call_tick_handler, &m_tickP);
	bundle->info->dd.bundle->triger->End(bundle, &m_tickP.depth,history_flag);
}

int call_status_handler(DiaTypeRef * ref,tick_handler_param * p)
{
	if( ref->dia->localIndex >  p->bundle->info->cnt )
		return 0;
	if( ref->dia->disable  )
		return 0; //当前被禁止
	if( !p->bundle->info->handlers[ref->dia->localIndex] )
		return 0;

	p->bundle->info->handlers[ref->dia->localIndex]->m_pri->CallStatusHandler( p->bundle->info->handlers[ref->dia->localIndex], p->bundle->info, p->status, p->raw);
	return 0;
}

void DiaFactoryHelper::OnTradeStatus(E15_DiaBundle * bundle,const TradeStatus * status)
{
	if( bundle->info->full_depth->base == 0 )
		return;
	const MarketDepthFull * tickdata = bundle->info->full_depth;

	bundle->info->dd.history_flag = 0;


	m_tickP.bundle = bundle;
	bundle->info->latest.uuid = tickdata->base->uuid ;

	m_tickP.rawdata.base._value = tickdata->base->nPrice;
	m_tickP.rawdata.base.uuid = tickdata->base->uuid;
	m_tickP.rawdata.base._volume_tick = tickdata->base->tick_volume;
	m_tickP.rawdata.base._trade_date = tickdata->base->nTradeDay;
	m_tickP.rawdata.base._time = tickdata->base->nTime;

	m_tickP.depth.tickdata = tickdata;
	m_tickP.depth.first = tickdata;
	m_tickP.depth.min_block = 0;
	bundle->info->dd.depth_info = &m_tickP.depth;

	bundle->info->dd.bundle->triger->Begin(bundle,&m_tickP.depth,0);
	m_tickP.status = status;
	m_dia.sys_tick->children->each((int (*)(E15_Object *,void *))call_status_handler, &m_tickP);
	bundle->info->dd.bundle->triger->End(bundle, &m_tickP.depth,0);
}

void DiaFactoryHelper::OnHistory(E15_DiaBundle * bundle,const MarketDepthFull * tickdata)
{
	OnTick(bundle,tickdata,1);
}


int call_bar_min(DiaTypeRef * ref,tick_handler_param * p)
{
/*
	if( ref->dia->localIndex < p->bundle->info->dd.dt->localIndex )
		return 0;//每种线都不能用高级别的历史数据，避免重复和遗漏
*/
	//class和name相同的才使用
	if( ref->dia->disable  )
		return 0; //当前被禁止
	if( ref->dia->localIndex >  p->bundle->info->cnt )
		return 0;
	if( !p->bundle->info->handlers[ref->dia->localIndex] )
		return 0;
	if( p->bundle->info->dd.dt->bar_type > ref->dia->bar_type )
		return 0;//不能用日线驱动小时、分钟，也不能用小时驱动分钟。

	p->bundle->info->handlers[ref->dia->localIndex]->m_pri->CallBarHandler( p->bundle->info->handlers[ref->dia->localIndex], p->bundle->info,(DiaKlineData *) p->root, p->bundle->info->dd.dt);
	return 0;
}

void DiaFactoryHelper::OnHistory(E15_DiaBundle * bundle,const DiaKlineData * k,DiaType * dt)
{
	//对于1分钟数据，需要单独处理
	day_time.day = k->kdata.close_item.date;
	day_time.time = k->kdata.close_item.time;
	//if( day_time.uuid <= bundle->info->latest[dt->bar_type - bar_type[0]->bar_type].uuid )
	if( day_time.uuid <= bundle->info->latest.uuid )
		return ;

	bundle->info->latest.uuid = day_time.uuid;

	m_tick.base->nPrice = k->base._value;
	m_tick.base->nActionDay = k->base._date;
	m_tick.base->nTime = k->base._time;
	m_tick.base->nTradeDay = k->base._trade_date;
	m_tick.base->iTurnover = k->base._pv_total;
	m_tick.base->iVolume = k->base._volume_total;
	
	m_tick.base->tick_volume = k->base._volume_tick;
	m_tick.base->OpenInterest = k->base.OpenInterest;

	unsigned int sec = k->base._time / 1000;
	minute.minute = sec - sec % 100;

	bundle->info->dd.depth_info = &m_tickP.depth;

	bundle->info->dd.data = k;
	bundle->info->dd.dt = dt;

	m_tickP.rawdata.base._value = k->base._value;
	m_tickP.rawdata.base._date = k->kdata.close_item.date;
	m_tickP.rawdata.base._seq = k->kdata.close_item.time;

	m_tickP.root = k;
	m_tickP.bundle = bundle;

	m_tickP.depth.tickdata = &m_tick;
	m_tickP.depth.first = &m_tick;
	m_tickP.depth.min_block = 0;

	bundle->info->dd.history_flag = 1;
	bundle->triger->Begin(bundle, &m_tickP.depth,1);

	if( !m_tickP.min1 )
		m_tickP.min1 = m_dia.Peek(bar_min.class_name, bar_min.name, 1);


	m_dia.sys_tick->children->each((int (*)(E15_Object *,void *))call_bar_min, &m_tickP);
	bundle->triger->End(bundle, &m_tickP.depth, 1);
	bundle->info->dd.history_flag = 0;
}

void DiaFactoryHelper::MapBarType()
{
	int i;
	DiaType * dt;
	for (i=0;i< 5;i++)
	{
		dt = m_dia.Peek(bar_type_dt[i].class_name, bar_type_dt[i].name, bar_type_dt[i].param);
		if( dt )
			bar_type[i] = dt;
	}
}

void doInitDiaTypes(DiaTypeMap * dia,const char * path,E15_Value * json)
{
	dia->Clear();
	Dia_PluginConf cnf;
	cnf.InitPlugins(dia,path,json);

}

void InitDiaTypes(DiaTypeMap * dia,const char * path)
{
	//读取配置文件，
	dia->Clear();
	Dia_PluginConf cnf;
	cnf.InitPlugins(dia,path,0);
	dia->Print();
}

#include "dia_plugin_json.h"

void InitDiaTypes(DiaTypeMap * dia,E15_Value * json)
{
	E15_Value * dia_info = json->ValueS("dia");
	if( !dia_info )
		return ;

	dia->Clear();

	Dia_PluginJson jcnf;
	jcnf.InitPlugins(dia,dia_info);
}

void InitDiaByJson(DiaTypeMap * dia,E15_Value * json)
{
	InitDiaTypes(dia,json);
}

void InitDiaByJsonFile(DiaTypeMap * dia,const char * fn)
{
	E15_Value json;
	json.Load_JsonFile(fn);
	InitDiaTypes(dia,&json);
}