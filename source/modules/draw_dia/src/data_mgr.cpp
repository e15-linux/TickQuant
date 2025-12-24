#include <stdio.h>

#include "data_mgr.h"
#include "stock_msg.h"
#include "E15_debug.h"

DiaDataGroup::DiaDataGroup()
{
	int i;
	for( i=0; i<10; i++)
	{
		datas[i] = 0;
	}
	next = 0;
}

DiaDataGroup::~DiaDataGroup()
{
	int i;
	for( i=0; i<10; i++)
	{
		delete datas[i];
		datas[i] = 0;
	}
	delete next;
}

void DiaDataGroup::Reset()
{
	int i;
	for( i=0; i<10; i++)
	{
		if( !datas[i] )
			continue;
		datas[i]->RemoveAll();
	}

	if( !next )
		return;
	next->Reset();
}


DiaDataFactory::DiaDataFactory()
{

}

DiaDataFactory::~DiaDataFactory()
{

}

void DiaDataFactory::Reset() //清理数据，避免内存占用太多
{
	group.Reset();
}


E15_Queue * DiaDataFactory::GetDataGroup(int offset)
{
	if( offset > 256)
		return 0;
	if( offset < 0 )
		return 0;
	DiaDataGroup * g = &group;
	while( offset > 9 )
	{
		if( !g->next )
			return 0;
		g = g->next;
		offset -= 10;
	}
	if( !g->datas[offset] )
		g->datas[offset] = new E15_Queue(0,0);
	return g->datas[offset];
}

inline DiaItem * do_find_dia_item(E15_Queue * q,unsigned long long uuid)
{
	DiaItem * dia = (DiaItem *)q->Tail(0);
	if( uuid == 0 )
		return dia;
	while( dia )
	{
		if( dia->id.uuid < uuid )
			break;
		if( dia->id.uuid == uuid )
		{
			return dia;
		}
		dia = (DiaItem *)dia->Pre();
	}
	return 0;
}


inline DiaItem * do_find_dia_item2(E15_Queue * q,unsigned long long uuid)
{
	DiaItem * dia = (DiaItem *)q->Tail(0);
	if( uuid == 0 )
		return dia;
	while( dia )
	{
		if( dia->id.uuid < uuid )
			break;
		if( dia->id.uuid == uuid )
		{
			return dia;
		}
		dia = (DiaItem *)dia->Pre();
	}
	return dia;
}

DiaItem * DiaDataFactory::GetData(unsigned int type_index,unsigned long long uuid,int mode,int & is_new)
{
	is_new = 0;
	int index = type_index - 1;
	E15_Queue * q = GetDataGroup(index);
	if( !q )
		return 0;
	DiaItem * dia = 0;
	if( mode == 0 )
	{
		//删除
		dia = do_find_dia_item(q,uuid);
		delete dia;
		return 0;
	}
	//删除或者增加
	if( mode == 2 )
	{
		//修改
		dia = do_find_dia_item(q,uuid);
		if( !dia || dia->id.uuid < uuid)
		{
			is_new = 1;
			DiaItem * dia2 = CreateDiaItem();
			if( !dia )
				q->PutTail(dia2);
			else
				dia->AddAfter(dia2);
			dia2->id.uuid = uuid;
			return dia2;
		}
		dia->content->Reset();
	}
	else
	{
		//新增
		DiaItem * tail = (DiaItem *)q->Tail(0);
		if( tail )
		{
			if( tail->id.uuid > uuid )
				return 0;
			if( tail->id.uuid == uuid )
			{
				dia = tail;
				dia->content->Reset();
			}
		}

		if( !dia )
		{
			is_new = 1;
			dia = CreateDiaItem();
			q->PutTail(dia);
			dia->id.uuid = uuid;
		}
	}
	return dia;
}

DiaItem * DiaDataFactory::GetTag(DiaType * tt,unsigned long long uuid,int mode)
{
	if( !tt->parent_index )
		return 0;
	int index = tt->parent_index - 1;
	E15_Queue * q = GetDataGroup(index);
	if( !q )
		return 0;

	DiaItem * dia = do_find_dia_item(q,uuid);
	if( !dia )
		return 0;

	if( mode == 0 )
	{
		dia->RemoveTag(tt->type_index);
		return 0;
	}

	return dia->GetTag(tt, uuid);
}

int DiaDataFactory::OnData(DiaItem * item,int history_flag)
{
	if( item->type->parent_index )
	{
		//仅仅是个tag
		DiaItem * ti = GetTag(item->type, item->id.uuid,item->mode);
		if( !ti )
			return 0;
		ti->content->Memcpy(item->content->c_str(), item->content->Length());
		ti->tag = (DiaTagBase*)ti->content->c_str();
		ti->ext = ti->content->c_str() + sizeof(DiaTagBase);
		ti->ext_len = ti->content->Length() - sizeof(DiaTagBase);
		return 1;
	}

	int is_new = 0;
	DiaItem * dia = GetData(item->type->type_index,item->id.uuid,item->mode,is_new);
	if( !dia )
		return 0;

	dia->content->Memcpy((const char *)item->content->c_str(),item->content->Length() );
	dia->data = (DiaDataBase*)dia->content->c_str();
	dia->ext = dia->content->c_str() + sizeof(DiaDataBase);
	dia->ext_len = dia->content->Length() - sizeof(DiaDataBase);

	if( !item->attach_tags )
		return 1;

	DiaItem * ti;
	DiaItem * tag = (DiaItem *)item->attach_tags->Head(0);
	while( tag )
	{
		ti = dia->GetTag(tag->type, item->id.uuid);
		if( ti )
		{
			ti->content->Memcpy(tag->content->c_str(), tag->content->Length());
			ti->tag = (DiaTagBase*)ti->content->c_str();
			ti->ext = ti->content->c_str() + sizeof(DiaTagBase);
			ti->ext_len = ti->content->Length() - sizeof(DiaTagBase);
		}
		tag = (DiaItem *)tag->Next();
	}
	return 1+is_new;
}


int DiaDataFactory::OnData(DiaType * dt,E15_String * content,int mode,int history_flag)
{
	DiaDataBase * db = (DiaDataBase*)content->c_str();
	int is_new = 0;
	DiaItem * dia = GetData(dt->type_index,db->uuid,mode,is_new);
	if( !dia )
		return 0;
	dia->content->Memcpy(content->c_str(), content->Length());
	dia->data = (DiaDataBase *)dia->content->c_str();
	dia->ext = dia->content->c_str() + sizeof(DiaDataBase);
	dia->ext_len = dia->content->Length() - sizeof(DiaDataBase);
	return 1 + is_new;
}

int DiaDataFactory::OnTag(DiaType * dt,DiaType * tt,E15_String * content,int mode,int history_flag)
{
	DiaTagBase * tb = (DiaTagBase*)content->c_str();
	DiaItem * ti = GetTag(tt,tb->uuid,mode);
	if( !ti )
		return 0;

	ti->content->Memcpy(content->c_str(), content->Length());
	ti->tag = (DiaTagBase*)ti->content->c_str();
	ti->ext = ti->content->c_str() + sizeof(DiaTagBase);
	ti->ext_len = ti->content->Length() - sizeof(DiaTagBase);
	return 1;
}

const char * l_trade_dir[] = 
{
	"卖",
	"--",
	"买",
	"--"
};

const char * l_trade_type[] = 
{
	"平",
	"开",
};

const char * l_trade_flag_open[] = 
{
	"↘",//卖开
	"-",
	"↗",//买开
};

const char * l_trade_flag_close[] = 
{
	"↖",//买平，平空
	"-",
	"↙",//卖平，平多
};


int DiaDataFactory::OnTrade(E15_QIF_Instrument * ins,DiaTradeItem *& ti)
{
	//主数据的类型上绘制买卖点
	int index = ti->info.dia_type - 1;
	E15_Queue * q = GetDataGroup(index);
	if( !q )
		return 0;

	DiaItem * dia = do_find_dia_item(q,ti->info.dia_seq.uuid);
	if( !dia )
		return 0;

	DiaTradeItem * old = 0;
	if( dia->trade )
		old = (DiaTradeItem*)dia->trade->Head(0);

	while( old )
	{
		do
		{
			if( old->info.open_close != ti->info.open_close )
				break;
			if( old->info.taskId.id_arr[0] != ti->info.taskId.id_arr[0] )
				break;
			if( old->info.taskId.id_arr[1] != ti->info.taskId.id_arr[1] )
				break;
			if( old->info.taskId.id_arr[2] != ti->info.taskId.id_arr[2] )
				break;
			return 0;
		} while ( 0 );
		old = (DiaTradeItem*)old->Next();
	}

	if( ti->info.open_close )
	{
		ti->tips->Sprintf("[%u:%08u] %s%s(%d)@ ",
				ti->info.datetime.day, ti->info.datetime.time , 
				l_trade_dir[ (ti->info.direct+1) & 0x3],l_trade_type[ti->info.open_close&0x1],
				ti->info.volume);
		ti->price->Sprintf("%s",l_trade_flag_open[(ti->info.direct+1) & 0x3]);
	}
	else
	{
		//平仓
		ti->tips->Sprintf("[%u:%08u] %s%s(%d)@ ",
				ti->info.datetime.day, ti->info.datetime.time , 
				l_trade_dir[ (-ti->info.direct+1) & 0x3],l_trade_type[ti->info.open_close&0x1],
				ti->info.volume);
			ti->price->Sprintf("%s",l_trade_flag_close[(ti->info.direct+1) & 0x3]);
	}
	
	ti->price->AppendPrice(ti->info.price,ins->info->product->magnification,ins->info->product->rounded);
	ti->tips->AppendPrice(ti->info.price,ins->info->product->magnification,ins->info->product->rounded);

	E15_Debug::Printf(0,"%s 级别(%d) %s\n",ins->nick_id,ti->info.dia_type,ti->tips->c_str());
	E15_Debug::Log(0,"%s 级别(%d) %s\n",ins->nick_id,ti->info.dia_type,ti->tips->c_str());

	dia->InsertTrade(ti);
	ti = 0;
	return 1;
}

int DiaDataFactory::OnMarkInfo(E15_QIF_Instrument * ins,DiaMarkInfo * info,E15_Value *& v)
{
	int index = info->dia_type -1;
	E15_Queue * q = GetDataGroup(index);
	if( !q )
		return 0;

	DiaItem * dia = do_find_dia_item(q,info->dia_seq.uuid);
	if( !dia )
		return 0;

	DiaMarkInfoItem * ret = dia->OnMarkInfo(info,v);
	if( info->mode == 0 )
		return 1;
	if( !ret )
		return 0;
	return 1;
}