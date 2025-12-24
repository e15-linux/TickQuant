//
// Created by zhu on 19-7-2.
//

#include <E15_debug.h>
#include <stock_data.h>
#include "DistributedDepthStore.h"

extern "C"
{
E15_Stock_History_API E15_DepthStore * Create_E15_DepthStore(int readonly);
};


E15_DepthStore * Create_E15_DepthStore(int readonly)
{
    return new DistributedDepthStore(readonly);
}

DistributedDepthStore::DistributedDepthStore(int ro)
{
	m_block_type = E15_StoreHistoryDepthBlockType_8K;
	readonly = ro;

}

DistributedDepthStore::~DistributedDepthStore()
{
	distributed.Flush(1);
}

void DistributedDepthStore::Init(E15_Ini *ini, int market,const char * market_name )
{
	distributed.Init("../ini/db.ini", 0, readonly,zip_method.c_str());
}

void DistributedDepthStore::Init(int market, const char *ini_file,const char * market_name )
{
	distributed.Init("../ini/db.ini", 0, readonly,zip_method.c_str());
}

DBHostInfoRef * DistributedDepthStore::getHostDB(E15_QIF_Instrument * ins,unsigned int day,void * obj)
{
	DBHostInfoRef * ref = (DBHostInfoRef*)obj;
	if( !ref )
	{
		ref = distributed.getHostDB(ins,day);
		if( !ref )
			return ref;
	}

	if( day > ref->day_max )
		ref->day_max = day;
	return ref;
}

void * DistributedDepthStore::SaveDepth(E15_QIF_Instrument * ins,const MarketDepthFull *depth,void * store_obj)
{
	DBHostInfoRef* ref  = getHostDB(ins,depth->base->nActionDay,store_obj);
	if( !ref )
		return 0;
    ref->db->store.depth->SaveDepth(ins,depth);
    return ref;
}

void * DistributedDepthStore::SaveDepth(E15_QIF_Instrument * ins,E15_String *& buffer,void * store_obj ) 
{
	MarketDepthData2 * depth = 0;
	Decode_InstrumentPreData(buffer->c_str(),buffer->Length(),0,(const char **)&depth);
	if( !depth )
		return 0;
	DBHostInfoRef* ref  = getHostDB(ins,depth->base.nActionDay,store_obj);
	do
	{
		if( !ref )
			break;
		ref->db->store.depth->SaveDepth(ins,buffer);
	} while (0);
	
	delete buffer;
	buffer = 0;
    return ref;
}

void * DistributedDepthStore::SaveDepthZip(E15_QIF_Instrument * ins,const E15_StockDataUUID * uid,int tick_cnt,const E15_String * s,const E15_String * k,void * store_obj)
{
	DBHostInfoRef* ref  = getHostDB(ins,uid->day,store_obj);
	if( !ref )
		return 0;
    ref->db->store.depth->SaveDepthZip(ins,uid,tick_cnt,s,k,(void *)0);
    return ref;
}

void DistributedDepthStore::Flush(int force_all)
{
	distributed.Flush(force_all);
}

int DistributedDepthStore::LoadDepth(History_OnDepth f, void *obj,E15_QIF_Instrument * ins, unsigned int date)
{
	DBHostInfoRef * ref = distributed.peekHostDB(ins, date);
	if( !ref )
		return 0;
    return ref->db->store.depth->LoadDepth(f,obj,ins,date);
}

int DistributedDepthStore::LoadDepth(History_OnDepth f, void *obj, E15_QIF_Instrument * ins, unsigned int date,
                                            unsigned int time, int cnt, int direct)
{
	DBHostInfoRef * ref = distributed.peekHostDB(ins, date);
	if( !ref )
		return 0;
    return ref->db->store.depth->LoadDepth(f,obj,ins,date,time,cnt,direct);
}

int DistributedDepthStore::LoadDepth(History_OnDepth f, void *obj, E15_QIF_Instrument * ins, E15_StockDataUUID begin,
                                            E15_StockDataUUID end, unsigned int cnt)
{
	DBHostInfoRef * ref = distributed.peekHostDB(ins, end.day);
	if( !ref )
		return 0;
    return ref->db->store.depth->LoadDepth(f,obj,ins,begin,end,cnt);
}

//加载多个合约
int DistributedDepthStore::LoadDepth(History_OnDepth f, void *obj, E15_QIF_Instrument * ins[],int ins_cnt, E15_StockDataUUID begin,
                                             E15_StockDataUUID end)
{
	int ret = 0;
	int cnt;
    for(int index = 0;index<ins_cnt;index++)
    {
    	DBHostInfoRef* ref = distributed.peekHostDB(ins[index], end.day);
        if(!ref)
            continue;
        cnt = ref->db->store.depth->LoadDepth(f, obj,ins[index], begin,end);
        if( cnt > 0 )
        	ret += cnt;
    }
    return ret;
}

struct loed_latest_depth_p
{
	History_OnDepth f;
	void * obj;
	E15_InstrumentCache * ins_map;
	E15_StockDataUUID  *dt ;
	int load_cnt;
};

int do_db_each(DBHostInfo* db,loed_latest_depth_p * p)
{
	int ret = db->store.depth->LoadDepth(p->f,p->obj,p->ins_map,p->dt);
	if( ret >  0 )
		p->load_cnt += ret;
	return 0;
}

int DistributedDepthStore::LoadDepth(History_OnDepth f,void * obj,E15_InstrumentCache * ins_map,E15_StockDataUUID  *dt )
{
	loed_latest_depth_p cp;
	cp.f = f;
	cp.obj = obj;
	cp.ins_map = ins_map;
	cp.dt = dt;
	cp.load_cnt = 0;
	distributed.eachDB( (int (*)(DBHostInfo*,void *))do_db_each,&cp);
	return cp.load_cnt;
}

int DistributedDepthStore::QueryDominant(DominantQueryParams * params)
{
	return distributed.QueryDominant(params);
}

//查询合约列表

int DistributedDepthStore::QueryInstrument(History_OnInstrument f, void *obj)
{
	return distributed.QueryInstrument(f, obj);
}

int DistributedDepthStore::SaveDominant(unsigned int day, const char *product, const char *id, const char *minor)
{
	return distributed.SaveDominant(day, product, id, minor);
}

int DistributedDepthStore::QueryProduct(History_OnProduct f,void * obj)
{
	return distributed.QueryProduct(f, obj);
}

void DistributedDepthStore::SetZipMethod(const char * method )
{
	zip_method = method;
}

void DistributedDepthStore::SetDepthBlockType(E15_StoreHistoryDepthBlockType t )
{
	m_block_type = t;//E15_StoreHistoryDepthBlockType_8K
}

void DistributedDepthStore::UpdateDominant(unsigned int day_begin)
{
	distributed.UpdateDominant(day_begin);
}