//
// Created by zhu on 20-1-8.
//

#include <E15_debug.h>
#include <string.h>
#include "distributed_data.h"
#include "distributed_store.h"

#include "store_engine.h"

DistributedStore::DistributedStore()
{
	store_type = 0;
    db_list = new E15_Queue(0,0);
    db_group = new E15_Queue(0,0);
    ins_list = new E15_Queue(0,0);
    product_list = new E15_Queue(0,0);
	dg_default = 0;
}

DistributedStore::~DistributedStore()
{
    Flush(1);

    delete db_group;
    delete db_list;
    delete ins_list;
    delete product_list;

}

void DistributedStore::Init(const char * ini_file,int depth_dia,int readonly,const char * zip_method)
{
	read_only = readonly;
	store_type = depth_dia;
	load_db_conf(ini_file,zip_method);
	load_db_data();
}

int DistributedStore::GetDBCount()
{
	return db_list->Count();
}

void DistributedStore::load_db_conf(const char * ini_file,const char * zip_method)
{
	E15_Ini db_ini;
	db_ini.Read(ini_file);
	db_ini.SetSection("database.list");
	//初始化数据库
	const char * db_file;
	const char * db_name = db_ini.GetFirstKey();
	while( db_name )
	{
		db_file = db_ini.ReadString(db_name);
		CreateDB(db_name,db_file,zip_method);
		db_name = db_ini.GetNextKey();
	}

	//用来分配写入
	db_ini.SetSection("database.group");
	const char * gn = db_ini.GetFirstKey();
	const char * g_list;
	E15_StringArray sa;
	while( gn )
	{
		g_list = db_ini.ReadString(gn,0);
		init_group(gn,g_list);
		gn = db_ini.GetNextKey();
	}

	E15_TreeItem * ti;
	db_ini.SetSection("Distribute");
	gn = db_ini.ReadString("default", 0);
	if( gn )
	{
		ti = id_list.PeekItem(1, gn);
		if( ti && ti->user_obj )
			dg_default = (DBGroup * )ti->user_obj;
	}

	if( !dg_default )
		dg_default = (DBGroup * )db_group->Head(0);

	if( !dg_default )
	{
		E15_Debug::Printf(0, "没有可供写的数据组配置\n");
	}


	DistributedProductInfo *info;
	const char * product;
	const char * exchange;

	int cnt = db_ini.GetChildSectionCount(0);
	for( int i=0; i< cnt; i++ )
	{
		if( !dg_default )
			break;

		exchange = db_ini.GetChildSectionName(i);
		db_ini.ToChildSection(exchange);

		product = db_ini.GetFirstKey();
		while( product )
		{
			do
			{
				ti = id_list.GetItem(3, product);
				if( !ti )
					break;
				if( !ti->user_obj )
				{
					ti->user_obj = new DistributedProductInfo();
					product_list->PutTail( (DistributedProductInfo*)ti->user_obj);
					((DistributedProductInfo*)ti->user_obj)->info.id = ti->Path();
				}
				info = (DistributedProductInfo*)ti->user_obj;
				info->dg = dg_default;

				gn = db_ini.ReadString(product,0);
				if( !gn )
					break;
				ti = id_list.PeekItem(1, gn);
				if( !ti )
					break;
				if( !ti->user_obj )
					break;
				info->dg = (DBGroup*)ti->user_obj;
			}while(0);
			product = db_ini.GetNextKey();
		}

		db_ini.ToParentSection();
	}
}

void DistributedStore::init_group(const char * gn,const char * gl)
{
	E15_StringArray sa;
	if( !gl )
		return;
	sa.Split(gl, ',',1);
	int cnt = sa.Size();
	if( cnt < 1 )
		return;

	int i;
	E15_TreeItem * ti;
	const char * db_name;

	ti = id_list.GetItem(1, gn);
	if( ti->user_obj )
		return ;
	DBGroup * dg = new DBGroup(cnt);
	db_group->PutTail(dg);
	ti->user_obj = dg;
	dg->gn = ti->Path();
	int index = 0;
	for( i=0; i< cnt; i++)
	{
		db_name = sa.At(i)->c_str();
		ti = id_list.PeekItem(0,db_name);
		if( !ti )
			continue;
		if( !ti->user_obj )
			continue;
		DBHostInfo  *hostInfo = (DBHostInfo  *)ti->user_obj;

		dg->AddDB(hostInfo);
		index++;
	}
}


struct OnInstrumentCallback
{
	E15_Tree * id_list;
	E15_Queue * ins_list;
	E15_Queue * product_list;
	DBHostInfo * db;
	const char * type;
};


void DistributedStore::load_db_data()
{
	OnInstrumentCallback cb;
	cb.id_list = &id_list;
	cb.ins_list = ins_list;
	cb.product_list = product_list;
	DBHostInfo * db = (DBHostInfo*)db_list->Head(0);

	if( store_type )
		cb.type = "dia";
	else
		cb.type = "depth";
	while( db )
	{
		cb.db = db;
		if( db->store.obj )
		{
			if( store_type )
			{
				db->store.dia->QueryProduct(OnProduct,&cb);
				db->store.dia->QueryInstrument(OnInstrument,&cb);
				db->store.dia->QueryDiaType(&db->dia_map);
			}
			else
			{
				db->store.depth->QueryProduct(OnProduct,&cb);
				db->store.depth->QueryInstrument(OnInstrument,&cb);
			}
		}
		db = (DBHostInfo*)db->Next();
	}
}

DBHostInfo * DistributedStore::CreateDB(const char * db_name,const char * db_file,const char * zip_method)
{
	if( !db_file )
		return 0;
	E15_TreeItem * ti = id_list.GetItem(0,db_name);
	if( ti->user_obj )
		return (DBHostInfo  *)ti->user_obj;

    DBHostInfo  *db = new DBHostInfo;
    ti->user_obj = db;
    db->engine->InitStore(db_file);
    if( store_type )
    {
    	db->store.dia = db->engine->CreateDia(read_only);
		db->store.dia->SetZipMethod(zip_method);
    	E15_Debug::Printf(0, "DistributedStore::CreateDB  dia,read_only = %d,obj=%p\n",read_only,db->store.dia);
    }
    else
    {
    	db->store.depth = db->engine->CreateDepth(read_only);
		db->store.depth->SetZipMethod(zip_method);
    	E15_Debug::Printf(0, "DistributedStore::CreateDB  depth,read_only = %d,obj=%p\n",read_only,db->store.depth);
    }
    db->index = db_list->Count();
    db_list->PutTail(db);
    return db;
}

DBHostInfoRef *DistributedStore::peekHostDB(E15_QIF_Instrument * ins,unsigned int day)
{
	E15_TreeItem * ti = id_list.PeekItem(2,ins->nick_id);
	if( !ti )
		return 0;
	if( !ti->user_obj )
		return 0;
	DistributedInsInfo *item = (DistributedInsInfo *)ti->user_obj;
	return item->PeekDB(day);
}

DBHostInfoRef* DistributedStore::getHostDB(E15_QIF_Instrument * ins,unsigned int day)
{
	E15_TreeItem * ti = id_list.GetItem(2,ins->nick_id);
	DistributedInsInfo *item = (DistributedInsInfo *)ti->user_obj;
	if( !ti->user_obj )
    {
		item = new DistributedInsInfo;
		item->info.id = ti->Path();
		item->info.nick_id = item->info.id;
		item->info.day_min = day;
		item->info.day_max = day;
		item->hash = E15_Key::HashString(ins->nick_id);
		ti->user_obj = item;

		ins_list->PutTail(item);
    }

	if( !item->pinfo || item->pinfo->magnification == 0 )
	{
		ti = id_list.GetItem(3, ins->product->id);
		if( !ti )
			return 0;
		DistributedProductInfo *info = (DistributedProductInfo*)ti->user_obj;
		if(!info)
		{
			info = new DistributedProductInfo();
			ti->user_obj = info;
			info->dg = dg_default;
			product_list->PutTail(info);
			info->info.id = ti->Path();
		}
		if( info->info.magnification == 0 )
		{
			info->exchange.Strcpy(ins->product->base.exchange);
			info->name.Strcpy(ins->product->base.name);
			info->info.exchange = info->exchange.c_str();
			info->info.nick_exchange = info->info.exchange;
			info->info.name = info->name.c_str();
			info->info.magnification = ins->product->base.magnification;
			info->info.price_tick = ins->product->base.price_tick;
			info->info.Multiple = ins->product->base.Multiple;
			info->info.type = ins->product->base.type;
		}
		item->pinfo = &info->info;
	}

	if( item->db )
		return item->db;

	//新合约或者第一次写入，需要判断当前使用哪个库进行写入
	ti = id_list.GetItem(3, ins->product->id);
	if( !ti )
		return 0;
	DistributedProductInfo *info = (DistributedProductInfo*)ti->user_obj;
	if(!info)
	{
		info = new DistributedProductInfo();
		ti->user_obj = info;
		info->dg = dg_default;
		product_list->PutTail(info);
	}
	DistributedProductInfo * product = (DistributedProductInfo*)ti->user_obj;
	if( !product->dg )
		return 0;
	item->db = product->dg->PeekDB(item,day);
	return item->db;
}

void DistributedStore::Flush(int force_all)
{
	DBHostInfo * db = (DBHostInfo *)db_list->Head(0);
	while( db )
	{
		if( db->store.obj )
		{
			if( store_type )
				db->store.dia->Flush(force_all);
			else
				db->store.depth->Flush(force_all);
		}
		db = (DBHostInfo *)db->Next();
	}
}


int sort_db_by_day(E15_Object * obj1,E15_Object * obj2,void * param)
{
	if( ((DBHostInfoRef*)obj2)->day_max == ((DBHostInfoRef*)obj1)->day_max )
		return 0;
	if( ((DBHostInfoRef*)obj2)->day_max > ((DBHostInfoRef*)obj1)->day_max )
		return 1;
	return -1;
}

int DistributedStore::OnProduct(void * obj,const ProductBaseInfo * p)
{
	OnInstrumentCallback * cb = (OnInstrumentCallback*)obj;
    E15_TreeItem * ti = cb->id_list->GetItem(3,p->id);

    DistributedProductInfo *info = (DistributedProductInfo*)ti->user_obj;
    if(!info)
    {
		info = new DistributedProductInfo();

		ti->user_obj = info;
		cb->product_list->PutTail(info);
    }
    if( info->info.magnification == 0 )
    {
		info->exchange.Strcpy(p->exchange);
		info->name.Strcpy(p->name);
		info->info.exchange = info->exchange.c_str();
		info->info.nick_exchange = info->info.exchange;
		info->info.name = info->name.c_str();
		info->info.magnification = p->magnification;
		info->info.price_tick = p->price_tick;
		info->info.Multiple = p->Multiple;
		info->info.type = p->type;

		info->info.id = ti->Path();
    }
	return 0;
}
//查询合约列表
int DistributedStore::OnInstrument(void * obj, const InstrumentBaseInfo * info,const ProductBaseInfo * p,unsigned int  mangle_id)
{
    OnInstrumentCallback * cb = (OnInstrumentCallback*)obj;

    E15_TreeItem * ti = cb->id_list->GetItem(2,info->nick_id);
    DistributedInsInfo *item = (DistributedInsInfo *)ti->user_obj;

    if( !ti->user_obj )
    {
		item =  new DistributedInsInfo;
		item->info.id = ti->Path();
		item->info.nick_id = item->info.id;
		item->info.day_min = info->day_min;
		item->info.day_max = info->day_max;

		item->hash = E15_Key::HashString(info->nick_id);
		cb->ins_list->PutTail(item);
		DBHostInfoRef * ref = new DBHostInfoRef;
		ref->day_max = info->day_max;
		ref->day_min = info->day_min;

		ref->db = cb->db;
		item->db_list->PutTail(ref);
		ti->user_obj = item;

		if( item->db_list->Count() > 1 )
			item->db_list->QSort(sort_db_by_day, 0);

		if( p )
		{
			E15_TreeItem * ti = cb->id_list->PeekItem(3,p->id);
			if( ti && ti->user_obj )
			{
				DistributedProductInfo * pro = (DistributedProductInfo*)ti->user_obj;
				item->pinfo = &pro->info;
			}
		}
    }
    else
    {
    	if( info->day_min > 0 && info->day_min < item->info.day_min )
    		item->info.day_min = info->day_min;
    	if( info->day_max > item->info.day_max )
    		item->info.day_max = info->day_max;
    }
    return 0;
}

 int DistributedStore::QueryInstrument(History_OnInstrument f, void *obj)
{
	DistributedInsInfo * pi = (DistributedInsInfo * )ins_list->Head(0);
    while( pi )
    {
    	f(obj,&pi->info,pi->pinfo,0);
    	pi = (DistributedInsInfo * )pi->Next();
    }
    return ins_list->Count();
}

int DistributedStore::QueryDiaType(DiaTypeMap * m)
{
	DBHostInfo * db = (DBHostInfo *)db_list->Head(0);
	while( db )
	{
		m->Clone(&db->dia_map,1);
		db = (DBHostInfo *)db->Next();
	}

	return m->CountAll();
}

int DistributedStore::QueryDominant(DominantQueryParams * params)
{
	int ret =0;
    DBHostInfo *db = ( DBHostInfo*) db_list->Head(0);
    while( db )
    {
        if( store_type )
        	ret += db->store.dia->QueryDominant(params);
        else
        	ret += db->store.depth->QueryDominant(params);
    	db = ( DBHostInfo*)db->Next();
    }
	return 1;
}

void DistributedStore::eachDB( int (*f)(DBHostInfo* db,void * param),void * obj )
{
	db_list->each((int (*)(E15_Object *,void *))f,obj);

}

int DistributedStore::SaveDominant(unsigned int day, const char *product, const char *id, const char *minor)
{
    DBHostInfo* db = (DBHostInfo*)db_list->Head(0);
    while( db )
    {
    	if( db->store.obj )
    	{
    		if( store_type )
    			db->store.dia->SaveDominant(day,product,id,minor);
    		else
    			db->store.depth->SaveDominant(day,product,id,minor);
    	}
    	db = (DBHostInfo*)db->Next();
    }
    return 1;
}

int DistributedStore::QueryProduct(History_OnProduct f,void * obj)
{
	DistributedProductInfo * p =(DistributedProductInfo *) product_list->Head(0);
	while( p )
	{
		f(obj,&p->info);
		p = (DistributedProductInfo *)p->Next();
	}

	return product_list->Count();
}

void DistributedStore::UpdateDominant(unsigned int day_begin)
{
    DBHostInfo* db = (DBHostInfo*)db_list->Head(0);
    while( db )
    {
    	if( db->store.obj )
    	{
    		if( store_type == 0 )
    			db->store.depth->UpdateDominant(day_begin);
    	}
    	db = (DBHostInfo*)db->Next();
    }
}