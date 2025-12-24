#include <stdio.h>
#include <unistd.h>
#include <stdlib.h>
#include <time.h>

#include "E15_debug.h"
#include "E15_system.h"
#include "E15_ini.h"

#include "data_store.h"
#include "DiaTypeMap.h"
#include "stock_data.h"

#include "ins.h"

class Data_StoreCache : public E15_TreeItem
{
public:
	DiaTypeMap map; //不同类型分开存放

	E15_Queue * data; //Data_StoreParams *data;

public:
	Data_StoreCache(){data = new E15_Queue(0,0);};
	virtual ~Data_StoreCache(){delete data;};
};


E15_TreeItem * Create_Data_StoreCache()
{
	return new Data_StoreCache;
}


Data_StoreHandler::Data_StoreHandler()
{
	m_store = 0;
	m_depth = 0;
	m_dia = 0;
	m_dia_cnt = 0;
}

Data_StoreHandler::~Data_StoreHandler()
{
	if( m_store)
		doFlush();

	int i;
	for( i =0; i< m_dia_cnt; i++)
		delete m_dia[i];
	delete [] m_dia;

	for( i =0; i< m_dia_cnt; i++)
		delete m_depth[i];
	delete [] m_depth;

	delete m_store;

}

void Data_StoreHandler::InitStore(const char * ini_file,int save_dia ,int thread_cnt )
{
	if ( m_dia_cnt > 0 )
		return ;
	m_dia_cnt = thread_cnt;
	if( m_dia_cnt < 1 )
		m_dia_cnt = 1;

	m_dia = new E15_DiaStore *[m_dia_cnt];
	m_engine.InitStore(ini_file);

	int i;
	for( i =0; i< m_dia_cnt; i++)
	{
		m_dia[i] = m_engine.CreateDia(1);
	}

	m_depth = new E15_DepthStore *[m_dia_cnt];
	for( i =0; i< m_dia_cnt; i++)
	{
		m_depth[i] = m_engine.CreateDepth(1);
	}

	if( !save_dia )
		return ;

	//写数据用
	m_store = m_engine.CreateDia(0);
}

void do_write_dia(Data_StoreParams * p ,E15_DiaStore * store )
{
	if( p->buffer->Length() < (long)sizeof(DiaDataBase) )
		return ;
	int len = p->buffer->Length();
	const char * data = p->buffer->c_str();
	DiaInstrumentObjs * iobj = (DiaInstrumentObjs *)p->ins->data;
	iobj->store_obj =  store->SaveData(p->ins,p->data,data,len,p->mode , iobj->store_obj );
}

long Data_StoreHandler::OnMessage(E15_Msg * msg)
{
	if( !m_store )
		return 0;

	if( msg->msg == 0 )
	{
		doFlush();
		return 0; //定时器消息，刷新存储
	}
	if( msg->msg == 2 )
	{
		Data_StoreParams * w = (Data_StoreParams*)msg->params;
		//可以时适当做缓存操作，减少数据库写操作次数(产生新的data,mode = 1,删除，0立即写入，mode = 2,则可以缓存10)
		do_write_dia(w,m_store);

	}
	return 0;
}

/*int do_flush(Data_StoreCache * cache,E15_DiaStore * store)
{
	Data_StoreParams * p = (Data_StoreParams *)cache->data->Head(0);
	while( p )
	{
		do_write_dia(p,store);
		p = (Data_StoreParams *)p->Next();
	}
	return 0;
}*/

void Data_StoreHandler::doFlush()
{
	m_store->Flush();
}

Data_StoreParams::Data_StoreParams()
{
	ins = 0;
	buffer = new E15_String;
	data = 0;
	flag = 0;
}

Data_StoreParams::~Data_StoreParams()
{
	delete buffer;
}
