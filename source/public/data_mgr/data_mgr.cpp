#include <stdio.h>

#include "data_mgr.h"
#include "stock_msg.h"


DiagramTag::DiagramTag()
{
	pri = 0;
}

DiagramTag::~DiagramTag()
{
	delete pri;
}


DiagramDataItem::DiagramDataItem(int cnt)
{
	pri = 0;

	tags = 0;
	tag_cnt = cnt;
	if( tag_cnt > 0 )
	{
		tags = new DiagramTag*[tag_cnt];
		int i;
		for( i=0; i< tag_cnt; i++)
		{
			tags[i] = 0;
		}
	}
    m_buys = 0;
}

DiagramDataItem::~DiagramDataItem()
{
	if( tags )
	{
		int i;
		for( i=0; i< tag_cnt; i++)
		{
			delete tags[i];
		}

		delete [] tags;
	}
	delete pri;
}

DiagramTag * DiagramDataItem::PeekTag(int index)
{
	if( !tags )
		return 0;
	if( !tags[index - 1] )
		return 0;
	if( tags[index - 1]->base._date == 0 )
		return 0;
	return tags[index - 1]; //这里没有判断越界的情况，所有调用者有保证不越界的责任
}

DiagramDataMgr::DiagramDataMgr(int create_factory  )
{
	dia_init = 0;
	bundle = CreateDiaBundle();
	dirty = 0;

	factory = 0;
	if(create_factory )
	{
		CreateFactory();
	}
	m_params = 0;
	volume = 0;
	speed = 0;

}

DiagramDataMgr::~DiagramDataMgr()
{
	delete factory;
	delete m_params;
	delete bundle;

}

void DiagramDataMgr::CreateFactory()
{
	if( factory )
		return;

	factory = new DiagramDataFactory();
	factory->m_info = info;

	factory->Init(&g_data_tag_info);
}

E15_InstrumentCache 	* g_market_data = 0;


DiagramDataMgr * DiagramDataMgr_PeekData(int market,const char * id) //仅仅查找是否存在
{
	E15_QIF_Instrument * stock = g_market_data->PeekInstrument(id);
	if( !stock )
		return 0;

	return (DiagramDataMgr *)stock->data;
}

void Delete_Mgr(void *p)
{
    delete (DiagramDataMgr*)p;
}


void DiagramDataMgr_doDel(void *obj)
{
	delete (DiagramDataMgr *)obj;
}


void DiagramDataMgr_RemoveAll()
{
	g_market_data->RemoveAll();
}


