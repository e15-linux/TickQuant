#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "E15_debug.h"
#include "E15_value.h"

#include "dia_pri.h"
#include "dia_base.h"
#include "dia_factory.h"


DiaData::DiaData()
{
	memset((char *)&base,0,sizeof(base));
}

DiaData::~DiaData()
{

}

void DiaData::Reset()
{
	memset((char *)&base,0,sizeof(base));
}

void DiaData::Dump(E15_String * buffer) const
{
	buffer->Memcat((const char *)&base,sizeof(base));
	DumpPrivate(buffer);
}

void DiaData::DumpPrivate(E15_String * buffer) const
{

}

void DiaData::ImportPrivate(const char * pri,long len)
{

}

const char *  DiaData::GetPrivate(long * len) const
{
	if( len )
		*len = 0;
	return 0;
}

DiaTag::DiaTag()
{
	base.uuid = 0;
    base._seq = 0;
    base._value = 0;
	base._type = 0;
	memset(base._value_arr,0,sizeof(base._value_arr));
}

DiaTag::~DiaTag()
{
}

short DiaTag::IsIndependent() const
{
	return 0;
}


void DiaTag::Dump(E15_String * buffer) const 
{
	buffer->Memcat((const char *)&base,sizeof(base));
	DumpPrivate(buffer);
}

void DiaTag::DumpPrivate(E15_String * buffer) const
{

}

void DiaTag::ImportPrivate(const char * pri,long len)
{

}

const char *  DiaTag::GetPrivate(long * len) const
{
	if( len )
		*len = 0;
	return 0;
}


DiaItem::DiaItem()
{
	type = 0;
	content = 0;
	mode = 0;
	attach_tags = 0;
	id.uuid = 0;
	trade = 0;
	mark = 0;
}

DiaItem::~DiaItem()
{
	delete trade;
	delete mark;
}


DiaItemObj::DiaItemObj()
{
	data = 0;
	type = 0;
	tags = 0;
	content = new E15_String;
}

DiaItemObj::~DiaItemObj()
{
	delete attach_tags;
	delete content;
	delete tags;
}

DiaItem * assign_tags(DiaItemGroup *& tags,DiaItem * tag,unsigned int tag_index)
{
	if( tag_index > 1024 )
		return tag;
	if( !tags )
		tags = new DiaItemGroup;

	DiaItemGroup * pos = tags;
	long offset = tag_index - 1;
	while( offset > 9 )
	{
		if( !pos->next )
			pos->next = new DiaItemGroup;
		pos = pos->next;
		offset -= 10;
	}
	if( pos->tags[offset] )
	{
		if( tag )
		{
			delete pos->tags[offset];
			pos->tags[offset] = tag;
		}
		return pos->tags[offset];
	}
	if( !tag )
		tag = new DiaItemObj;
	pos->tags[offset] = tag;
	return pos->tags[offset];
}



DiaItem * DiaItemObj::GetTag(DiaType * tt,long long uuid)
{
	DiaItemObj * cur = (DiaItemObj*)assign_tags(tags,0,tt->type_index);
	if( !cur )
		return 0;
	cur->type = tt;
	cur->id.uuid = uuid;

	if( !attach_tags )
		attach_tags = new E15_Queue(0,0);

	attach_tags->PutTail(cur);

	return cur;
}

DiaItem * DiaItemObj::PeekTag(unsigned int tag_index )
{
	if( !tags )
		return 0;
	long offset = tag_index - 1;
	while( offset > 9 )
	{
		if( !tags->next )
			return 0;
		tags = tags->next;
		offset -= 10;
	}
	return tags->tags[offset];
}

void DiaItemObj::RemoveTag(unsigned int tag_index)
{
	if( !tags )
		return ;
	long offset = tag_index - 1;
	while( offset > 9 )
	{
		if( !tags->next )
			return ;
		tags = tags->next;
		offset -= 10;
	}
	delete tags->tags[offset];
	tags->tags[offset] = 0;
}

DiaTradeItem * DiaItemObj::InsertTrade( DiaTradeItem * ti)
{
	if( !trade )
		trade = new E15_Queue(0,0);

	trade->PutTail(ti);
	return ti;
}

DiaMarkInfoItem * DiaItemObj::OnMarkInfo( DiaMarkInfo * info,E15_Value *& v)
{
	if( !mark )
		mark = new E15_Queue(0,0);

	DiaMarkInfoItem * old = (DiaMarkInfoItem*)mark->Head(0);
	while( old )
	{
		if( old->info.mark_uuid.uuid == info->mark_uuid.uuid )
			break;
		old = (DiaMarkInfoItem*)old->Next();
	}
	if( info->mode == 0 )
	{
//		E15_Debug::Printf(0,"[%u:%u] OnMarkInfo delete find [%u:%u] = %p\n",info->dia_seq.day,info->dia_seq.seq,info->mark_uuid.day,info->mark_uuid.seq,old);
		delete old;
		return 0;
	}

//	E15_Debug::Printf(0,"[%u:%u] OnMarkInfo(mode=%d) old=%p\n",info->dia_seq.day,info->dia_seq.seq,info->mode,old);
	//增加或修改
	if( !old )
	{
		old = new DiaMarkInfoItem;
		old->info = *info;
		mark->PutTail(old);
	}
	else
	{
		delete old->mark;
		old->mark = 0;
		old->info_text = 0;
	}

	old->mark = v;
	v = 0;
	
	old->first_item = old->mark->First(0);

	if( !old->first_item )
		return old;

	old->color = old->first_item->BaseS("color");
	E15_Value * text = old->first_item->ValueS("text");
	if( !text )
		return old;
	old->info_text = text->BytesS("msg",0);

	return old;
}

DiaItem * DiaItemObj::Dup() const
{
	DiaItem * ret = new DiaItemObj;
	ret->type = type;
	ret->mode = mode;
	ret->id.uuid = id.uuid;
	*ret->content = *content;
	ret->data = (DiaDataBase *)ret->content->c_str();

	int ext_offset = content->Length() - ext_len;
	if( ext_offset < 0  )
		ext_offset = 0;
	ret->ext = ret->content->c_str() + ext_offset;
	ret->ext_len = ext_len;
	
	do
	{
		if( !attach_tags )
			break;
		DiaItemObj * a = (DiaItemObj *)attach_tags->Head(0);
		if( !a )
			break;
		DiaItemObj * b;
		ret->attach_tags = new E15_Queue(0,0);
		while( a )
		{
			b = (DiaItemObj *)assign_tags(((DiaItemObj*)ret)->tags,a->Dup(),a->type->type_index);
			ret->attach_tags->PutTail(b);
			a = (DiaItemObj *)a->Next();
		}
	} while (0);
	
	do
	{
		if( !trade )
			break;
		DiaTradeItem * t = (DiaTradeItem *)trade->Head(0);
		if( !t )
			break;
		if( !ret->trade )
			ret->trade = new E15_Queue(0,0);
		while( t )
		{
			ret->trade->PutTail(t->Dup() );
			t = (DiaTradeItem *)t->Next();
		}
	} while (0);

	return ret;
}


void E15_DiaBundleObj::SetData(void * _data,void (*fd)(void *))
{
	data = _data;
	del_func = fd;
}

E15_DiaBundleObj::E15_DiaBundleObj()
{
	data = 0;
	del_func = 0;
	history = 0;
}

E15_DiaBundleObj::~E15_DiaBundleObj()
{
	if( del_func && data )
		del_func(data);
}


DiaItem * CreateDiaItem()
{
	return new DiaItemObj;
}

E15_dia_base_API E15_DiaBundle * CreateDiaBundle()
{
	return new E15_DiaBundleObj;
}

void del_InstrumentDiaInfo(void * p)
{
	delete (InstrumentDiaInfo*)p;
}

InstrumentDiaInfo::InstrumentDiaInfo()
{
	handlers = 0;
	cnt = 0;
	depth_buffer = 0;
	latest.uuid = 0;
	for( int i=0; i< 5;i++)
	{
		//latest[i].uuid = 0;
		first[i].uuid = 0;
	}
	minute.minute = 0;
	minute.reserve = 0;
	
	full_depth_buffer.base = 0;
	full_depth_buffer.bid_ask = 0;
	full_depth_buffer.bid_ask_cnt = 0;
	full_depth_buffer.fix = 0;
	full_depth_buffer.minute = &minute;

	full_depth = &full_depth_buffer;
	
}

InstrumentDiaInfo::~InstrumentDiaInfo()
{
	delete [] handlers;
	delete depth_buffer;
}

void InstrumentDiaInfo::Reset()
{
	if( !handlers)
		return;

	for( unsigned int i=0; i< cnt;i++)
	{
		if( handlers[i] )
			handlers[i]->Reset();
	}
}

void InstrumentDiaInfo::Init(E15_ContractInfo * info)
{

}

DiaTradeItem::DiaTradeItem()
{
	memset(&info,0,sizeof(info));
	tips = new E15_String;	//描述信息
	price = new E15_String;
}


DiaTradeItem::~DiaTradeItem()
{
	delete tips;	//描述信息
	delete price;
}

DiaTradeItem * DiaTradeItem::Dup()
{
	DiaTradeItem * nt = new DiaTradeItem;

	nt->info = info;
	*nt->tips = *tips;	//描述信息
	*nt->price = *price;
	return nt;
}


DiaMarkInfoItem::DiaMarkInfoItem()
{
	mark = 0;
	info_text = 0;
	first_item = 0;
	color = 0;
}

DiaMarkInfoItem::~DiaMarkInfoItem()
{
	delete mark;
}

DiaMarkInfoItem * DiaMarkInfoItem::Dup()
{
	DiaMarkInfoItem * nt = new DiaMarkInfoItem;

	nt->info = info;
	nt->mark = new E15_Value ;
	*nt->mark = *mark;
	nt->color = color;

	nt->first_item = nt->mark->First(0);
	if( !nt->first_item )
		return nt;
	

	E15_Value * text = nt->first_item->ValueS("text");
	if( !text )
		return nt;
	nt->info_text = text->BytesS("msg",0);

	return nt;
}