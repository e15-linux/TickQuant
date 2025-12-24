#include "E15_trade.h"
#include "callback_obj.h"
#include "gtk_draw.h"

#include "modules.h"


E15_DiaMapItem::E15_DiaMapItem()
{
	data = new E15_Queue(0,0);
	old = new E15_Queue(0,0);
	history_flag = 0;
	cur = 0;

}

E15_DiaMapItem::~E15_DiaMapItem()
{
	delete data;
	delete old;
}

DiaItem * E15_DiaMapItem::GetItem(DiaType * dt,unsigned long long uuid)
{
	do
	{
		if( !cur )
			break;
		if( cur->id.uuid != uuid )
			break;

		if( cur->type->type_index != dt->type_index)
			break;
		if( cur->type->parent_index != dt->parent_index )
			break;
		if( cur->type->param != dt->param )
			break;
		return cur;
	}while(0);

	cur = CreateDiaItem();

	cur->type = dt;

	cur->id.uuid = uuid;

	data->PutTail(cur);
	return cur;
}

DiaItem * E15_DiaMapItem::PeekItem(DiaType * dt,unsigned long long uuid)
{
	do
	{
		if( !cur )
			break;
		if( cur->id.uuid != uuid )
			break;
		if( cur->type->type_index != dt->type_index)
			break;
		if( cur->type->parent_index != dt->parent_index )
			break;
		if( cur->type->param != dt->param )
			break;
		return cur;
	}while(0);

	return 0;
}

void  E15_DiaMapItem::Clear()
{
	if( old )
		old->RemoveAll();
	if( data )
		data->RemoveAll();
	cur = 0;
}


void E15_DiaMapItem::OnData(DiaType * dt,const DiaData * p_data,int mode,int history_flag)
{
	DiaItem * di = GetItem(dt,p_data->base.uuid);
	di->mode = mode;

	if( di->mode == 0 )
		return ;
	if( !di->content )
		di->content = new E15_String ;
	else
		di->content->Reset();
	
	p_data->Dump(di->content);
	di->data = (DiaDataBase *)di->content->c_str();

	di->ext = di->content->c_str() + sizeof(DiaDataBase);
	di->ext_len = di->content->Length() - sizeof(DiaDataBase);
}

void E15_DiaMapItem::OnTag(DiaType * dt,DiaType * tt,const DiaTag * tag,int mode,int history_flag)
{
	DiaItem * di = PeekItem(dt,tag->base.uuid);
	DiaItem * ti = 0;
	if( !di )
	{
		//操作的是历史的数据
		ti = CreateDiaItem() ;
		old->PutTail(ti);
		ti->id.uuid = tag->base.uuid;
	}
	else
		ti = di->GetTag(tt,tag->base.uuid);

	ti->type = tt;

	ti->mode = mode ;

	if( mode == 0 )
		return ;
	if( !ti->content )
		ti->content = new E15_String ;
	else
		ti->content->Reset();
	tag->Dump(ti->content);

	ti->tag = (DiaTagBase *)ti->content->c_str();
	ti->ext = ti->content->c_str() + sizeof(DiaTagBase);
	ti->ext_len = ti->content->Length() - sizeof(DiaTagBase);
}

void E15_DiaMapItem::OnData(DiaType * dt,unsigned long long uuid,E15_String * p_data,int mode,int history_flag)
{
	DiaItem * di = GetItem(dt,uuid);
	di->mode = mode;
	if( di->mode == 0 )
		return ;

	if( !di->content )
		di->content = new E15_String ;

	*di->content = *p_data;

	di->data = (DiaDataBase *)di->content->c_str();

	di->ext = di->content->c_str() + sizeof(DiaDataBase);
	di->ext_len = di->content->Length() - sizeof(DiaDataBase);
}

void E15_DiaMapItem::OnTag(DiaType * dt,DiaType * tt,unsigned long long uuid,E15_String * p_data,int mode,int history_flag)
{
	DiaItem * di = PeekItem(dt,uuid);
	DiaItem * ti = 0;
	if( !di )
	{
		//操作的是历史的数据
		ti = CreateDiaItem() ;
		old->PutTail(ti);
		ti->id.uuid = uuid;
	}
	else
		ti = di->GetTag(tt,uuid);

	ti->type = tt;
	ti->mode = mode ;

	if( mode == 0 )
		return ;

	if( !ti->content )
		ti->content = new E15_String ;

	*ti->content = *p_data;

	ti->tag = (DiaTagBase *)ti->content->c_str();
	ti->ext = ti->content->c_str() + sizeof(DiaTagBase);
	ti->ext_len = ti->content->Length() - sizeof(DiaTagBase);
}


E15_DiaCallback::E15_DiaCallback()
{
	history_flag = 0;
	strategy = new E15_DiaMapItem;
	draw = new E15_DiaMapItem;
}

E15_DiaCallback::~E15_DiaCallback()
{
	delete strategy;
	delete draw;
}

void E15_DiaCallback::Clear()
{
	strategy->Clear();
	draw->Clear();
}


InstrumentUserInfo::InstrumentUserInfo()
{
	price = 0;
	dia.bundle = 0;
	dia_ins = 0;
	subcribe_ref = 0;
	is_in_treeview = 0;
	update_date = 0;
	strategy.bundle = 0;
	strategy.cb = 0;
}

InstrumentUserInfo::~InstrumentUserInfo()
{
	delete dia.bundle;
	delete strategy.bundle;
	delete strategy.cb;
}

void Delete_InstrumentUserInfo(void * obj)
{
	delete (InstrumentUserInfo*)obj;
}


StrategyCallbackInfo::StrategyCallbackInfo()
{
	bundle =0 ;
	cb = 0;
}

StrategyCallbackInfo::~StrategyCallbackInfo()
{
	delete bundle;
	delete cb;
}

InstrumentInitEvt::InstrumentInitEvt()
{
	trade_ins = 0;
	ins = 0;
}

InstrumentInitEvt::~InstrumentInitEvt()
{
}

DepthEvt::DepthEvt()
{
	ins = 0;
	depth = 0;
}

DepthEvt::~DepthEvt()
{
	delete depth;
}


DiaWndCallbackData::DiaWndCallbackData()
{
	dia = 0;
	dia_index = 0;
	drawing = new E15_DrawImage;
	drawing->owner = this;
	h_pos = 0;
	height = 0;
	widget = 0;
}

DiaWndCallbackData::~DiaWndCallbackData()
{
	g_modules.draw->DeleteItem(&draw_id);
	delete drawing;

}

void Delete_DiaWndCallbackData(DiaWndCallbackData*cbdata)
{
	delete cbdata;
}
