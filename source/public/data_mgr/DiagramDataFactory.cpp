#include <stdio.h>
#include <unistd.h>
#include <stdlib.h>
#include <string.h>

#include "E15_debug.h"
#include "data_mgr.h"
#include "E15_file.h"
#include "E15_zip.h"


DiagramDataFactory::DiagramDataFactory()
{
	m_data = new E15_Queue(0,0);
	m_info = 0;
}

DiagramDataFactory::~DiagramDataFactory()
{
	delete m_data;
}

DiagramDataHandler * DiagramDataFactory::GetDataHandler(int index)
{
	if( index == DiaType_Invalid )
		index = 1;
	return (DiagramDataHandler *)m_data->At(index- 1,0);
}

inline int is_drop_item(DiaDataBase * ref,DiaDataBase * data)
{
	if( data->uuid >= ref->uuid )
		return 1;
	return 0;
}


int DiagramDataFactory::LoadCacheData(const char * data,unsigned int len,int index ,int block_size)
{
	if( index == DiaType_Invalid )
		return 0;
	int cnt = 0;
	int ret = 0;

	DiagramDataHandler * h = (DiagramDataHandler *)m_data->At(index -1,0);
	if( !h )
		return 0;
	if( h->m_dt->type_index != (unsigned int)index )
		return 0;

	if( h->ext_len == 0 )
		h->ext_len = block_size - sizeof(DiaDataBase);
	if( h->ext_len != (block_size - sizeof(DiaDataBase) ) )
			return 0;

	DiagramDataItem * ref_item = (DiagramDataItem *) h->m_data->Tail(0);

	DiagramDataItem * tail = new DiagramDataItem(h->GetTagCount() );
	h->m_data->PutTail(tail);

	//一定是正向排列
	DiaDataBase * base = (DiaDataBase*)data;
	if( ref_item)
	{
		while( is_drop_item(base,&ref_item->base) )
		{
			len -= block_size;
			data += block_size;

			if( len <= 0 )
				break;

			base = (DiaDataBase*)data;
		}
	}

	//需要先抛弃比内存中早的数据 to be .....
	while( len >= (unsigned int)block_size )
	{
		const char * ptr = data+block_size *cnt;
		DiaDataBase * base = (DiaDataBase*)ptr;
		if( base->_date != 0 )
		{

			DiagramDataItem * item = new DiagramDataItem(h->GetTagCount() );
			item->base = *(DiaDataBase*)ptr;
			ret++;

			if( h->ext_len > 0 )
			{
				item->pri = new E15_String ;
				item->pri->Memcpy(ptr +sizeof(DiaDataBase) ,h->ext_len );
			}
			tail->AddBefore(item);
		}
		cnt++;
		if( len < (unsigned int)block_size )
			break;
		len -= block_size;

	}

	delete tail;

	return ret;
}



int DiagramDataFactory::LoadCacheTag(const char * data,unsigned int len,int tag_index,int data_index ,int block_size)
{
	if( data_index == DiaType_Invalid )
		return 0;
	if( tag_index == DiaType_Invalid )
		return 0 ;

	int cnt = 0;

	DiagramDataHandler * h = (DiagramDataHandler *)m_data->At(data_index - 1,0);
	if( !h )
		return 0;
	DiagramDataItem * head = (DiagramDataItem * )h->m_data->Head(0);
	if( !head )
		return 0;

	if( tag_index > head->tag_cnt )
		return 0;

	DiagramDataHandler * tag_h = (DiagramDataHandler *)h->m_sub->At(tag_index - 1,0);

	if( tag_h->ext_len == 0 )
		tag_h->ext_len = block_size - sizeof(DiaTagBase) ;
	if( tag_h->ext_len != (block_size - sizeof(DiaTagBase)) )
		return 0;

	//找到初始的数据
	DiaTagBase * tag = (DiaTagBase*)data;
	while( head )
	{
		if( head->base._date > tag->_date )
			return 0;
		if( (head->base._date == tag->_date) && (head->base._seq >= tag->_seq ) )
			break;
		head = (DiagramDataItem * )head->Next();
	}

	if( !head )
		return 0;

	cnt = 0;

	while( len >= (unsigned int)block_size )
	{
		const char * ptr = data+block_size *cnt;

		DiaTagBase * tag = (DiaTagBase*)ptr;

		if( tag->_date != 0 )
		{
			if( tag->uuid == head->base.uuid )
			{
				if( !head->tags[tag_index - 1] )
				{
					head->tags[tag_index - 1] = new DiagramTag();
					if( tag_h->ext_len > 0 )
					{
						head->tags[tag_index - 1]->pri = new E15_String;
					}
				}
				head->tags[tag_index - 1]->base = *tag;
				if( head->tags[tag_index - 1]->pri )
				{
					head->tags[tag_index - 1]->pri->Memcpy(ptr + sizeof(DiaTagBase),tag_h->ext_len );
				}
			}
			else
			{
				//E15_Debug::Printf(0,"*** tag[%u:%u] != data[%u:%u] \n",tag->_date,tag->_seq,head->base._date,head->base._seq);

				if( (head->base._date == tag->_date) )
				{ //日期相同，只比较序号，序号小的需要更新到下一个数据
					if( head->base._seq > tag->_seq )
					{
						cnt++;
						len -= block_size;
						continue;
					}

					head = (DiagramDataItem * )head->Next();
					if( !head )
						return 1;
					continue;
				}

				//日期小的需要更新到下一个数据
				if( head->base._date >tag->_date )
				{
					cnt++;
					len -= block_size;
					continue;
				}
				//
				head = (DiagramDataItem * )head->Next();
				if( !head )
					return 1;
				continue;
			}
		}

		cnt++;
		len -= block_size;

		head = (DiagramDataItem * )head->Next();
		if( !head )
			return 1;
	}

	return 1;
}

int DiagramDataFactory::LoadHistoryData(HistoryRequest * req,const char * data,unsigned int len,int index,int more_data)//加载历史数据
{
	if( index == DiaType_Invalid )
		return 0;
	if( req->block_size == 0 )
		return 0;
	if(req->block_size > len )
		return 0;

	int cnt = 0;
	int ret = 0;

	DiagramDataHandler * h = (DiagramDataHandler *)m_data->At(index - 1,0);
	if( !h )
		return 0;
	if( h->m_dt->type_index != (unsigned int)index )
		return 0;

	h->m_history_over = !more_data;
	if( h->ext_len == 0 )
		h->ext_len = req->block_size - sizeof(DiaDataBase);
	if( h->ext_len != (req->block_size - sizeof(DiaDataBase) ) )
			return 0;


	//DiagramDataItem * ref_item = (DiagramDataItem *) h->m_data->Head(0);

	DiagramDataItem * head = new DiagramDataItem(h->GetTagCount() );
	h->m_data->PutHead(head);

	DiagramDataItem * first = (DiagramDataItem *)head->Next();
	//正向排列
	//需要先抛弃比内存中早的数据 to be .....
	while( len >= req->block_size )
	{
		const char * ptr = data+req->block_size *cnt;
		DiaDataBase * base = (DiaDataBase*)ptr;
		//if( base->_date != 0 )
		if( first && base->uuid >= first->base.uuid )
			 break;

		{
			DiagramDataItem * item = new DiagramDataItem(h->GetTagCount() );
			item->base = *(DiaDataBase*)ptr;
			ret++;

			if( h->ext_len > 0 )
			{
				item->pri = new E15_String ;
				item->pri->Memcpy(ptr +sizeof(DiaDataBase) ,h->ext_len );
			}
			head->AddBefore(item);
		}
		len -= req->block_size;
		cnt++;
	}

	delete head;

	return ret;
}

int DiagramDataFactory::LoadHistoryTag(HistoryRequest * req,const char * data,unsigned int len,int tag_index,int data_index,int more_data)//加载历史数据
{
	if( data_index == DiaType_Invalid )
		return 0;
	if( tag_index == 0 )
		return 0;

	E15_Debug::Printf(0,"\n\n########## LoadHistoryTag data=%d,tag=%d\n\n",data_index,tag_index);
	if( req->block_size == 0 )
		return 0;
	if(req->block_size > len )
		return 0;

	int cnt = 0;

	DiagramDataHandler * h = (DiagramDataHandler *)m_data->At(data_index - 1,0);
	if( !h )
		return 0;
	DiagramDataItem * head = (DiagramDataItem * )h->m_data->Head(0);
	if( !head )
		return 0;

	if( tag_index > head->tag_cnt )
		return 0;

	DiagramDataHandler * tag_h = (DiagramDataHandler *)h->m_sub->At(tag_index - 1,0);

	if( tag_h->ext_len == 0 )
		tag_h->ext_len = req->block_size - sizeof(DiaTagBase) ;
	if( tag_h->ext_len != (req->block_size - sizeof(DiaTagBase)) )
		return 0;

	//找到初始的数据

	while( head )
	{
		if( head->base.uuid >= req->uuid )
			break;
		head = (DiagramDataItem * )head->Next();
	}

	if( !head )
		return 0;

	cnt = 0;

	while( len >= req->block_size )
	{
		const char * ptr = data+req->block_size *cnt;

		DiaTagBase * tag = (DiaTagBase*)ptr;

		E15_Debug::Printf(0,"%s:%s:%d tag[%u:%u] ??? data[%u:%u] \n",
				tag_h->m_dt->class_name,tag_h->m_dt->name,tag_h->m_dt->param,
				tag->_date,tag->_seq,head->base._date,head->base._seq);
//		if( tag->_date != 0 )
		{

			if( tag->uuid == head->base.uuid )
			{
				if( !head->tags[tag_index - 1] )
				{
					head->tags[tag_index - 1] = new DiagramTag();
					if( tag_h->ext_len > 0 )
					{
						head->tags[tag_index - 1]->pri = new E15_String;
					}
				}
				head->tags[tag_index - 1]->base = *tag;
				if( head->tags[tag_index - 1]->pri )
				{
					head->tags[tag_index - 1]->pri->Memcpy(ptr + sizeof(DiaTagBase),tag_h->ext_len );
				}
			}
			else
			{
				//E15_Debug::Printf(0,"*** tag[%u:%u] != data[%u:%u] \n",tag->_date,tag->_seq,head->base._date,head->base._seq);

				if( (head->base._date == tag->_date) )
				{ //日期相同，只比较序号，序号小的需要更新到下一个数据
					if( head->base._seq > tag->_seq )
					{
						cnt++;
						len -= req->block_size;
						continue;
					}

					head = (DiagramDataItem * )head->Next();
					if( !head )
						return 1;
					continue;
				}

				//日期小的需要更新到下一个数据
				if( head->base._date >tag->_date )
				{
					cnt++;
					len -= req->block_size;
					continue;
				}
				//
				head = (DiagramDataItem * )head->Next();
				if( !head )
					return 1;
				continue;
			}
		}

		cnt++;
		len -= req->block_size;

		head = (DiagramDataItem * )head->Next();
		if( !head )
			return 1;
	}

	return 1;
}



int DiagramDataFactory::OnData(const MarketDepthFull * depth,int mode,int index,E15_String * vt) 	//网络实时发送的数据
{
	if (index == DiaType_Invalid )
		return 0;
	unsigned int len = vt->Length();
	if( len < sizeof(DiaDataBase) )
		return 0;

	const char * ptr = vt->c_str();
	DiaDataBase * base = (DiaDataBase*)ptr;

	int ext_len = len - sizeof(DiaDataBase);
	const char * ext = ptr + sizeof(DiaDataBase);

	int ret = OnData(depth,mode,index,base,ext,ext_len);
	return ret;
}

int DiagramDataFactory::OnData(const MarketDepthFull * depth,int mode,int index,DiaDataBase * base,const char * ext_data,int len) 	//网络实时发送的数据
{
	if( index == DiaType_Invalid)
		return 0;
	DiagramDataHandler * h = (DiagramDataHandler *)m_data->At(index - 1,0);
	if( !h )
		return 0;
	if( h->m_dt->type_index != (unsigned int)index )
		return 0;

	if( mode == 1 ) //0 删除，1新增，2修改
	{
		DiagramDataItem * tail = h->PeekDataItem(-1);
		//E15_Debug::Printf(0,"DiagramDataFactory::OnData(%s:%s%d  @[%u:%u])\n",h->m_dt->class_name,h->m_dt->name,h->m_dt->param,base->_date,base->_seq);
		if( tail )
		{
			if( tail->base.uuid >= base->uuid) //新增数据日期太旧，抛弃
				return 0;
		}

		DiagramDataItem * data = new DiagramDataItem(h->GetTagCount() );
		data->base = *base;
		if( len > 0 )
		{
			h->ext_len = len;
			data->pri = new E15_String;
			data->pri->Memcpy(ext_data, h->ext_len);
		}

		h->m_data->PutTail(data);

		return h->m_data->Count(); //新增后，可能需要写文件了
	}

	DiagramDataItem * data = h->FindData(base->_date,base->_seq);
	if( !data )
	{
		if( mode == 0 )
			return h->m_data->Count(); //不存在

		if( h->m_data->Count() > 0 )
			return h->m_data->Count();
		//增加,第一个
		data = new DiagramDataItem(h->GetTagCount() );
		data->base = *base;
		if( len > 0 )
		{
			h->ext_len = len ;
			data->pri = new E15_String;
			data->pri->Memcpy(ext_data, h->ext_len);
		}

		h->m_data->PutHead(data);

		return h->m_data->Count();

	}

	if( mode == 0 )
	{
		delete data;

		return h->m_data->Count();
	}

	data->base = *base;
	if( len > 0  )
	{
		if( !data->pri )
			data->pri = new E15_String;
		data->pri->Memcpy(ext_data, len);
	}

	return h->m_data->Count();

}

int DiagramDataFactory::OnTag(const MarketDepthFull * depth,int mode,int data_index,int tag_index,E15_String * vt)		//网络实时发送的数据
{
	const char * ptr = vt->c_str();
	DiaTagBase * base = (DiaTagBase*)ptr;
	const char * ext_data = ptr + sizeof(DiaTagBase);
	int ext_len = vt->Length() - sizeof(DiaTagBase);

	int ret = OnTag(depth,mode,data_index,tag_index,base,ext_data,ext_len);

	return ret;

}


inline int is_old_item(DiaTagBase * base,DiagramDataItem * item)
{
	if( base->uuid < item->base.uuid )
		return 1;

	return 0;
}

int DiagramDataFactory::OnTag(const MarketDepthFull * depth,int mode,int data_index,int tag_index,DiaTagBase * base,const char * ext_data,int len)		//网络实时发送的数据
{
	if( data_index  == DiaType_Invalid )
		return 0;

	if( tag_index == DiaType_Invalid )
		return 0;

	DiagramDataHandler * h = (DiagramDataHandler *)m_data->At(data_index - 1,0);
	if( !h )
		return 0;
	if( !h->m_sub )
		return 0;
	if( h->m_dt->type_index != (unsigned int )data_index )
		return 0;

	if( (unsigned int )tag_index > h->m_sub->Count() )
		return 0;


	DiagramDataHandler * tag_h = (DiagramDataHandler *)h->m_sub->At(tag_index - 1,0);

	DiagramDataItem * data = h->FindData(base->_date,base->_seq);
	if( !data )
		return 0;

	if( mode == 0 && data->tags[tag_index - 1])
	{
		data->tags[tag_index - 1]->base._date = 0; //做一个无效标记即可

		return 1;
	}

	DiagramTag * tag = 0;
	if( mode == 2 && data->tags[tag_index - 1])
	{
		tag  = data->tags[tag_index - 1];

		tag->base = *base;
		if( len > 0 )
		{
			tag_h->ext_len = len ;
			tag->pri->Memcpy(ext_data, tag_h->ext_len);
		}
		return 1;
	}

	//新增

	if( data->tags[tag_index - 1] )
		tag = data->tags[tag_index - 1];
	else
	{
		tag = new DiagramTag;

		if( len > 0 )
		{
			if( !tag->pri)
				tag->pri = new E15_String;
		}
		data->tags[tag_index - 1] = tag;
	}


	tag->base = *base;
	if( len > 0 )
	{
		tag_h->ext_len = len ;
		tag->pri->Memcpy(ext_data, tag_h->ext_len );
	}
	return 1;
}


int factory_on_tag(DiaType * tt, DiaType * parent,DiagramDataHandler * h)
{
	if( tt->type_index == 0 )
		return 0;
	E15_Queue * sub = h->GetSub();

	DiagramDataHandler * tags = (DiagramDataHandler *)sub->At(tt->type_index - 1,0);
	if( !tags || (tags->m_dt->type_index != tt->type_index) )
	{
		tags = new DiagramDataHandler;
		sub->InsertAt(tags,tt->type_index);
	}

	tags->m_dt = tt;

	return 0;
}


int factory_on_data(DiaType * dt, DiaType * parent,DiagramDataFactory * factory)
{
	if( dt->type_index == DiaType_Invalid )
		return 0;

	if( dt->parent_index != DiaType_Invalid)
		return 0;
	DiagramDataHandler * h = (DiagramDataHandler *)factory->m_data->At(dt->type_index - 1,0);
	if( !h || (h->m_dt->type_index != dt->type_index) )
	{
		h = new DiagramDataHandler;
		factory->m_data->InsertAt(h,dt->type_index - 1);
	}

	h->m_dt = dt;

	g_data_tag_info.Each(dt->type_index,(int (*)(DiaType * ,DiaType * ,void * ))factory_on_tag,h);

	return 0;
}


void DiagramDataFactory::Init(DiaTypeMap * dm)
{
	dm->Each( (int (*)(DiaType * ,DiaType * ,void *) ) factory_on_data , this);
}

void DiagramDataFactory::Reset() //清理数据，避免内存占用太多
{

}

E15_Queue *	DiagramDataHandler::PeekSub()
{
	return m_sub;
}

E15_Queue *	DiagramDataHandler::GetSub()
{
	if( !m_sub )
		m_sub = new E15_Queue(0,0);

	return m_sub;


}


DiagramDataHandler::DiagramDataHandler()
{
	m_data = new E15_Queue(0,0);
	m_sub = 0;

	m_history_over = 0;
	ext_len = 0;

}

DiagramDataHandler::~DiagramDataHandler()
{
	delete m_data;
	delete m_sub;

}

inline int is_need_data(DiagramDataItem * data,unsigned int  date,unsigned int seq)
{
	if( date != data->base._date )
	{
		if( data->base._date < date  )
			return -1;
		return 0;
	}
	if( seq != data->base._seq )
	{
		if(data->base._seq < seq )
			return -1;
		return 0;
	}
	return 1;
}

DiagramDataItem * DiagramDataHandler::FindData(unsigned int  date,unsigned int seq)
{
	DiagramDataItem * data = (DiagramDataItem * )m_data->Tail(0);
	int ret = 0;
	while( data )
	{
		ret = is_need_data(data,date,seq);
		if( ret > 0 )
			return data;
		if( ret < 0 )
			return 0;
		data = (DiagramDataItem * )data->Pre();
	}
	return 0;
}



DiagramDataItem * DiagramDataHandler::PeekDataItem(int offset)
{
	return (DiagramDataItem *)m_data->At(offset,0);
}

int DiagramDataHandler::GetTagCount()
{
	if( !m_sub )
		return 0;
	return m_sub->Count();
}

E15_Queue * DiagramDataHandler::PeekData()
{
	return m_data;
}

DiaType * DiagramDataHandler::GetDataType()
{
	return m_dt;
}

DiaType * DiagramDataHandler::GetTagType(int index)
{
	if( index < 1 )
		return 0;
	if( !m_sub )
		return 0;

	DiagramDataHandler * h = (DiagramDataHandler *)m_sub->At(index - 1,0);
	if( !h )
		return 0;
	if( h->m_dt->type_index != (unsigned int )index )
		return 0;
	return h->m_dt;
}



DiaType * DiagramDataHandler::DataType()
{
	return m_dt;
}

void DiagramDataHandler::BuildHistoryReq(E15_String * req) //请求的历史数据格式
{
	E15_Value vt;
	E15_Value * data = &vt;//.InsertTableI(m_dt->type_index);

	data->SetSS("class",m_dt->class_name);
	data->SetSS("name",m_dt->name);
	data->SetSI("param",m_dt->param);
	data->SetSI("di",m_dt->type_index);

	E15_Debug::Printf(0,"BuildHistoryReq %s:%s:%d \n",m_dt->class_name,m_dt->name,m_dt->param);

	if( m_sub && m_sub->Count() > 0)
	{
		E15_Value * tags = data->InsertS("tags");
		DiagramDataHandler * h = (DiagramDataHandler *)m_sub->Head(0);
		while(h )
		{
			E15_Value * tag = tags->InsertI(h->m_dt->type_index);
			tag->SetSS("class",h->m_dt->class_name);
			tag->SetSS("name",h->m_dt->name);
			tag->SetSI("param",h->m_dt->param);
			tag->SetSI("di",h->m_dt->type_index);

			E15_Debug::Printf(0,"BuildHistoryReq %s:%s:%d\n",h->m_dt->class_name,h->m_dt->name,h->m_dt->param);

			h = (DiagramDataHandler *)h->Next();
		}
	}

	vt.Dump(req);

}

int DiagramDataHandler::SaveData(E15_Zip * zip)
{
	DiagramDataItem * di = (DiagramDataItem *)m_data->Head(0);
	if( !di )
		return 0;
	int ret = sizeof(di->base);
	if( di->pri)
		ret += di->pri->Length();

	while(di)
	{
		zip->zip((const char *)&di->base,sizeof(di->base));
		if(di->pri)
			zip->zip(di->pri->c_str(),di->pri->Length());

		di = (DiagramDataItem *)di->Next();
	}
	return ret;
}

int DiagramDataHandler::SaveTag(int index,E15_Zip * zip)
{
	DiagramDataItem * di = (DiagramDataItem *)m_data->Head(0);
	if( !di )
		return 0;
	int ret = 0;
	while(di)
	{
		if( di->tags[index] && (di->tags[index]->base._date != 0 ) )
		{
			zip->zip((const char *)&di->tags[index]->base,sizeof(di->tags[index]->base));
			if(di->tags[index]->pri)
			{
				zip->zip(di->tags[index]->pri->c_str(),di->tags[index]->pri->Length());
			}
			if( ret == 0 )
			{
				ret = sizeof(di->tags[index]->base);
				if(di->tags[index]->pri)
					ret += di->tags[index]->pri->Length();
			}
		}
		di = (DiagramDataItem *)di->Next();
	}
	return ret;
}

DiaTypeMap g_data_tag_info;


