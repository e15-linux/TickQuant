#include <stdio.h>
#include <unistd.h>

#include "data_history.h"
#include "data_server.h"
#include "instrument_mgr.h"
#include "ins_handler.h"
#include "ins.h"
#include "zip_store_api.h"

int Data_Histor_on_unzip_depth(const char *ins_id,MarketDepthFull * depth,HistoryCallbackParam * cp)
{
	cp->index++;
	depth->minute->minute = cp->bundle->ins->product->Minute(depth->base->nTime);
	cp->h->OnHistory(cp->bundle,depth);
	return 0;
}

int cb_OnDepth(HistoryCallbackParam * cp,E15_QIF_Instrument * ins,const StockHistoryData * data)
{
	if( !data->zip_flag)
		return 0;
	//需要解压缩
	//void * cbdata,on_unzip_depth call_func,const char * data,int len
	E15_StockZipHelper::UnzipDepth(cp,(on_unzip_depth)Data_Histor_on_unzip_depth,data->data,data->len);
	return 0;
}

void DiagramDataHistory::LoadDepth(DiaOnHistoryData * h,E15_DiaBundle * bundle,E15_StockDataUUID a)
{
	return ;
	if( !g_server->m_store->m_depth )
		return ;
	if( !g_server->m_store->m_depth[m_index] )
		return ;
	E15_DepthStore * ds = g_server->m_store->m_depth[m_index];
	HistoryCallbackParam cp;
	cp.bundle = bundle;
	cp.h = h;
	cp.data_type = 0;
	cp.tag_type = 0;
	cp.index = 0;
	cp.zip.Method("zstd");

	E15_StockDataUUID b;
	b.day = -1;
	b.time = -1;
	ds->LoadDepth((History_OnDepth)cb_OnDepth,&cp,bundle->ins,a,b);
}


struct DataHistory_Callback
{
	HistoryCallbackParam * p;
	DiaType * dt;
};


int DataHistory_on_unzip_dia(const char *ins_id,const DiaDataBase * kbase,const DiaKline * kinfo,DataHistory_Callback * cb)
{
	cb->p->k.base = *kbase;
	cb->p->k.kdata = *kinfo;
	cb->p->h->OnHistory(cb->p->bundle,&cb->p->k,(DiaType*)cb->dt->user_obj );
	cb->p->index++;
	return 0;
}

int cb_OnDia(HistoryCallbackParam * cp,E15_QIF_Instrument * ins,DiaType * dt,DiaType * tt, const StockHistoryData * data)
{
	if( cp->qi )
	{
		HistoryDiaCache * cache = new HistoryDiaCache ;
		cache->data.Memcpy(data->data,data->len);
		cache->item_cnt = data->item_cnt;
		cache->zip_flag = data->zip_flag;
		cp->qi->AddBefore(cache);
		return 0;
	}

	if( !dt->user_obj )
		return 0;

	if( !data->zip_flag )
	{
		cp->k.base = *(DiaDataBase *)data->data;
		cp->k.ImportPrivate(data->data + sizeof(DiaDataBase), data->len - sizeof(DiaDataBase) );
		cp->h->OnHistory(cp->bundle,&cp->k,(DiaType*)dt->user_obj );
		cp->index++;
		return 0;
	}

	DataHistory_Callback cb;
	cb.p = cp;
	cb.dt = dt;
	E15_StockZipHelper::UnzipDia(&cp->zip,&cb,(on_unzip_dia )DataHistory_on_unzip_dia,data->data ,data->len );
	return 0;
}


void DiagramDataHistory::LoadBar(DiaOnHistoryData * h,E15_DiaBundle * bundle,DiaType * data,long cnt)
{
	return ;
	if( !g_server->m_store->m_dia[m_index] )
		return ;
	DiaType * dt = m_cache->Insert(data->class_name,data->name,data->param,0 );

	HistoryCallbackParam cp;
	cp.h = h;
	cp.bundle = bundle;
	cp.data_type = data;
	cp.tag_type = 0;
	cp.index = 0;
	cp.q = 0;
	cp.qi = 0;

	dt->user_obj = data;

	g_server->m_store->m_dia[m_index]->LoadData((History_OnDia)cb_OnDia,&cp,bundle->ins,dt,-1,-1 ,cnt,-1); //前向，不需要tag


}


DiagramDataHistory::DiagramDataHistory(int idx)
{
	m_index = idx;
	m_cache = new DiaTypeMap;
}

DiagramDataHistory::~DiagramDataHistory()
{
	delete m_cache;
}



