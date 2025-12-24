//
// Created by zhu on 20-1-8.
//

#include <E15_debug.h>
#include "DistributedDiaStore.h"
extern "C"
{
	E15_Stock_History_API E15_DiaStore * Create_E15_DiaStore(int readonly);
};


E15_DiaStore * Create_E15_DiaStore(int readonly)
{
    return new DistributedDiaStore(readonly);
}

DistributedDiaStore::DistributedDiaStore(int _readonly)
{
    readonly = _readonly;
    zip_method = "zlib";
	dia_alias = new E15_Queue(0,0);

}

DistributedDiaStore::~DistributedDiaStore()
{
	distributed.Flush(1);
	delete dia_alias;

}

void DistributedDiaStore::Init(E15_Ini *ini, int market,const char * market_name )
{
	distributed.Init("../ini/db.ini", 1, readonly,zip_method.c_str());
}

void DistributedDiaStore::Init(int market, const char *ini_file,const char * market_name )
{
	distributed.Init("../ini/db.ini", 1, readonly,zip_method.c_str());
}

DBHostInfoRef * DistributedDiaStore::getHostDB(E15_QIF_Instrument * ins,unsigned int day,void * obj)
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

void * DistributedDiaStore::SaveData(E15_QIF_Instrument * ins, DiaType *dt,  const char *data, int len,int mode,void * store_obj)
{
	DBHostInfoRef* ref  = getHostDB(ins,((DiaDataBase*)data)->_date,store_obj);
	if( !ref )
		return 0;
	DistributedDiaAlias * alias = 0;
	if( !dt->alias )
	{
		dt->alias = dia.Insert(dt->class_name, dt->name, dt->param);
		if( !dt->alias )
			return ref;
	}
	alias = (DistributedDiaAlias*)dt->alias->user_obj;
	if( !dt->alias->user_obj )
	{
		alias = new DistributedDiaAlias(distributed.GetDBCount());
		dt->alias->user_obj = alias;
		dia_alias->PutTail(alias);
	}


	DiaType *dt_alias = alias->dt[ref->db->index];
	if( !dt_alias )
	{
		dt_alias = ref->db->dia_map.Insert(dt->class_name, dt->name, dt->param);
		alias->dt[ref->db->index] = dt_alias;
	}

    ref->db->store.dia->SaveData(ins,dt_alias,data,len,mode);
    return ref;

}

void * DistributedDiaStore::SaveTag(E15_QIF_Instrument * ins, DiaType *dt, DiaType *tt, const char *data,int len, int mode,void * store_obj)
{
	DBHostInfoRef* ref  = getHostDB(ins,((DiaTagBase*)data)->_date,store_obj);
	if( !ref )
		return 0;

	DistributedDiaAlias * alias = 0;
	if( !dt->alias )
	{
		dt->alias = dia.Insert(dt->class_name, dt->name, dt->param);
		if( !dt->alias )
			return ref;
	}
	alias = (DistributedDiaAlias*)dt->alias->user_obj;
	if( !dt->alias->user_obj )
	{
		alias = new DistributedDiaAlias(distributed.GetDBCount());
		dt->alias->user_obj = alias;
		dia_alias->PutTail(alias);
	}

	DiaType *dt_alias = alias->dt[ref->db->index];
	if( !dt_alias )
	{
		dt_alias = ref->db->dia_map.Insert(dt->class_name, dt->name, dt->param);
		alias->dt[ref->db->index] = dt_alias;
	}

	DiaType *tt_alias = alias->dt[ref->db->index];
	if( !tt_alias )
	{
		tt_alias = ref->db->dia_map.Insert(tt->class_name, tt->name, tt->param,dt_alias->type_index);
		alias->tt[ref->db->index] = tt_alias;
	}


	ref->db->store.dia->SaveTag(ins,dt_alias,tt_alias,data,len,mode);
    return ref;
}

void * DistributedDiaStore::SaveDiaZip(E15_QIF_Instrument * ins,DiaType * dt,const E15_StockDataUUID * uid,int dia_cnt,const E15_String * s,void * store_obj)
{
	DBHostInfoRef* ref  = getHostDB(ins,uid->day,store_obj);
	if( !ref )
		return 0;
	DistributedDiaAlias * alias = 0;
	if( !dt->alias )
	{
		dt->alias = dia.Insert(dt->class_name, dt->name, dt->param);
		if( !dt->alias )
			return ref;
	}
	alias = (DistributedDiaAlias*)dt->alias->user_obj;
	if( !dt->alias->user_obj )
	{
		alias = new DistributedDiaAlias(distributed.GetDBCount());
		dt->alias->user_obj = alias;
		dia_alias->PutTail(alias);
	}


	DiaType *dt_alias = alias->dt[ref->db->index];
	if( !dt_alias )
	{
		dt_alias = ref->db->dia_map.Insert(dt->class_name, dt->name, dt->param);
		alias->dt[ref->db->index] = dt_alias;
	}

    ref->db->store.dia->SaveDiaZip(ins,dt_alias,uid,dia_cnt,s,(void *)0);
    return ref;
}

void DistributedDiaStore::Flush(int force_all)
{
	distributed.Flush(force_all);
}

int DistributedDiaStore::LoadDia(History_OnDia f, void *obj, E15_QIF_Instrument * ins, DiaType *dt, unsigned int date)
{
	DBHostInfoRef * ref = distributed.peekHostDB(ins, date);
	if( !ref )
		return 0;
	return ref->db->store.dia->LoadDia(f,obj,ins,dt,date);

}
int DistributedDiaStore::LoadDia(History_OnDia f, void *obj, E15_QIF_Instrument * ins, DiaType *dt, unsigned int date,
                                        unsigned int seq, int cnt, int direct) {
	DBHostInfoRef * ref = distributed.peekHostDB(ins, date);
	if( !ref )
		return 0;
	return ref->db->store.dia->LoadDia(f,obj,ins,dt,date,seq,cnt,direct);
}

int DistributedDiaStore::LoadData(History_OnDia f, void *obj, E15_QIF_Instrument * ins, DiaType *dt, unsigned int date,
                                            unsigned int seq, int cnt, int direct) {
	DBHostInfoRef * ref = distributed.peekHostDB(ins, date);
	if( !ref )
		return 0;
	return ref->db->store.dia->LoadData(f,obj,ins ,dt,date,seq,cnt,direct);
}

int DistributedDiaStore::LoadData(History_OnDia f, void *obj, E15_QIF_Instrument * ins, DiaType *dt,unsigned int date)
{
	DBHostInfoRef * ref = distributed.peekHostDB(ins, date);
	if( !ref )
		return 0;
	return ref->db->store.dia->LoadData(f,obj,ins,dt,date);
}
int DistributedDiaStore::LoadTag(History_OnDia f, void *obj, E15_QIF_Instrument * ins, DiaType *dt, DiaType *tt,unsigned int date)
{
	DBHostInfoRef * ref = distributed.peekHostDB(ins, date);
	if( !ref )
		return 0;
	return ref->db->store.dia->LoadTag(f,obj,ins ,dt,tt,date);
}

int DistributedDiaStore::LoadTag(History_OnDia f, void *obj,E15_QIF_Instrument * ins, DiaType *dt, DiaType *tt,unsigned int date, unsigned int seq, int cnt, int direct)
{
	DBHostInfoRef * ref = distributed.peekHostDB(ins, date);
	if( !ref )
		return 0;
	return ref->db->store.dia->LoadTag(f,obj,ins,dt,tt,date,seq,cnt,direct);
}

int DistributedDiaStore::LoadTag(History_OnDia f, void *obj, E15_QIF_Instrument * ins, DiaType *dt, DiaType *tt,
                                           E15_StockDataUUID begin, E15_StockDataUUID end, unsigned int cnt)
{
	DBHostInfoRef * ref = distributed.peekHostDB(ins, end.day);
	if( !ref )
		return 0;
	return ref->db->store.dia->LoadTag(f,obj,ins,dt,tt,begin,end,cnt);
}

struct OnInstrumentCallback
{
	E15_Tree * id_list;
	DBHostInfo * db;
};



int DistributedDiaStore::QueryInstrument(History_OnInstrument f, void *obj)
{
	return distributed.QueryInstrument(f, obj);
}

int DistributedDiaStore::QueryDiaType(DiaTypeMap * m)
{
	return distributed.QueryDiaType(m);
}

int DistributedDiaStore::QueryDominant(DominantQueryParams * params)
{
	return distributed.QueryDominant(params);
}

int DistributedDiaStore::SaveDominant(unsigned int day, const char *product, const char *id, const char *minor)
{
	return distributed.SaveDominant(day, product, id, minor);
}

int DistributedDiaStore::LoadData(History_OnDia f, void *obj,E15_QIF_Instrument * ins, DiaType *dt,
                                            E15_StockDataUUID begin, E15_StockDataUUID end, unsigned int cnt)
{
	DBHostInfoRef * ref = distributed.peekHostDB(ins, end.day);
	if( !ref )
		return 0;
	return ref->db->store.dia->LoadData(f,obj,ins,dt->alias,begin,end,cnt);
}

int DistributedDiaStore::QueryProduct(History_OnProduct f,void * obj)
{
	return distributed.QueryProduct(f, obj);
}

void DistributedDiaStore::SetZipMethod(const char * method )
{
	zip_method = method;
}