#ifndef __Distributed_Store_H
#define __Distributed_Store_H

#include "E15_tree.h"
#include "DiaTypeMap.h"

#include "stock_history.h"
#include "distributed_data.h"


class DistributedStore
{
public:
	DistributedStore();
	~DistributedStore();

	void Init(const char * ini_file,int type,int readonly,const char * zip_method);
	int GetDBCount();
public:
	void UpdateDominant(unsigned int day_begin);
	int SaveDominant(unsigned int day, const char *product, const char *id, const char *minor);
	DBHostInfoRef *getHostDB(E15_QIF_Instrument * ins,unsigned int day);
	int QueryDiaType(DiaTypeMap * m);
	int QueryDominant(DominantQueryParams * params);
	int QueryInstrument(History_OnInstrument f, void *obj);
	int QueryProduct(History_OnProduct f,void * obj);
	void Flush(int force_all);

	DBHostInfoRef *peekHostDB(E15_QIF_Instrument * ins,unsigned int day);
	void eachDB( int (*)(DBHostInfo* db,void * param),void * obj );
private:
	void load_db_conf(const char * ini_file,const char * zip_method);
	void load_db_data();

	E15_Tree 	id_list;
	E15_Queue * ins_list;	//合约列表
	E15_Queue * db_group; 	//数据库分组
	E15_Queue * db_list;	//数据库列表
	E15_Queue * product_list;	//产品列表

	int store_type;
	int read_only;
private:

	DBGroup * dg_default;

	DBHostInfo * CreateDB(const char * db_name,const char * db_file,const char * zip_method);
	void init_group(const char * gn,const char * gl);

public:
	static int OnProduct(void * obj,const ProductBaseInfo * p);
	static int OnInstrument(void *obj, const InstrumentBaseInfo * info ,const ProductBaseInfo * p, unsigned int mangle_id);
};


#endif 
