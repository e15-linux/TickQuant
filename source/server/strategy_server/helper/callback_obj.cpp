#include "callback_obj.h"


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


void E15_DiaMapItem::OnData(DiaType * dt,const DiaData * data,int mode,int history_flag)
{
	DiaItem * di = GetItem(dt,data->base.uuid);
	di->mode = mode;

	if( di->mode == 0 )
		return ;
	if( !di->content )
		di->content = new E15_String ;
	else
		di->content->Reset();
	
	data->Dump(di->content);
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

void E15_DiaMapItem::OnData(DiaType * dt,unsigned long long uuid,E15_String * data,int mode,int history_flag)
{
	DiaItem * di = GetItem(dt,uuid);
	di->mode = mode;
	if( di->mode == 0 )
		return ;

	if( !di->content )
		di->content = new E15_String ;

	*di->content = *data;

	di->data = (DiaDataBase *)di->content->c_str();

	di->ext = di->content->c_str() + sizeof(DiaDataBase);
	di->ext_len = di->content->Length() - sizeof(DiaDataBase);
}

void E15_DiaMapItem::OnTag(DiaType * dt,DiaType * tt,unsigned long long uuid,E15_String * data,int mode,int history_flag)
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

	*ti->content = *data;

	ti->tag = (DiaTagBase *)ti->content->c_str();
	ti->ext = ti->content->c_str() + sizeof(DiaTagBase);
	ti->ext_len = ti->content->Length() - sizeof(DiaTagBase);
}




E15_DiaCallback::E15_DiaCallback()
{
	history_flag = 0;
	data = new E15_Queue(0,0);
	old = new E15_Queue(0,0);
	cur = 0;
}

E15_DiaCallback::~E15_DiaCallback()
{
	delete data;
	delete old;
}

void E15_DiaCallback::Clear()
{
	cur = 0;
	data->RemoveAll();
}

DiaItem * E15_DiaCallback::GetItem(DiaType * dt,unsigned long long uuid)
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

DiaItem * E15_DiaCallback::PeekItem(DiaType * dt,unsigned long long uuid)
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

InstrumentUserInfo::InstrumentUserInfo(E15_StrategyPluginObj * obj,E15_QIF_Instrument * ins)
{
	price = 0;

	bundle.dia = CreateDiaBundle();
	bundle.strategy = Create_E15_StrategyBundle(obj,ins);
}

InstrumentUserInfo::~InstrumentUserInfo()
{
	delete bundle.dia;
	delete bundle.strategy;
}

void Delete_InstrumentUserInfo(void * obj)
{
	delete (InstrumentUserInfo*)obj;
}
