#ifndef __Distributed_Data_H
#define __Distributed_Data_H

#include <E15_string.h>
#include <E15_queue.h>
#include "store_engine.h"

#include "stock_history.h"

class DBHostInfo : public E15_QueueItem
{
public:
    union
	{
    	E15_StoreHistory * obj;
		E15_DiaStore* dia;
		E15_DepthStore* depth;
	}store;
    const char * db_name;
    DiaTypeMap dia_map;
    int index;

	E15_StoreEngine * engine;
public:
    DBHostInfo();
    virtual ~DBHostInfo();

};

class DBHostInfoRef : public E15_QueueItem
{
public:
	DBHostInfo  * db;
    unsigned int day_min;
    unsigned int day_max;
public:
	DBHostInfoRef();
	virtual ~DBHostInfoRef();
};

class DistributedInsInfo : public E15_QueueItem
{
public:
	InstrumentBaseInfo info;
	ProductBaseInfo * pinfo;
	unsigned long hash;
    E15_Queue * db_list; //对应的数据库列表（可以动态存在多个数据库中）//按日期排序
    DBHostInfoRef * db;
	E15_QIF_RateParams rate;
	E15_QIF_Margin     margin;
	E15_QIF_Charge     charge;
	// memset(&margin,0,sizeof(margin));
	// memset(&charge,0,sizeof(charge));
	// rate.margin = &margin;
	// rate.charge = &charge;

    DBHostInfoRef * PeekDB(unsigned int day);
public:
	DistributedInsInfo();
    virtual ~DistributedInsInfo();
};



class DBGroup : public E15_QueueItem
{
public:
	const char * gn;
	void AddDB(DBHostInfo * db);

	DBHostInfoRef * PeekDB(DistributedInsInfo * ins,unsigned int day);
public:
	DBGroup(int cnt);
	virtual ~DBGroup();
private:
	DBHostInfo ** db_list;
	int g_size;
	int g_cnt;
};

class DistributedProductInfo : public E15_QueueItem
{
public:
	ProductBaseInfo info;

    unsigned int day;
    E15_String exchange;
    E15_String name;
    E15_String dominant;
    E15_String minor;
    DBGroup * dg;
public:
    DistributedProductInfo();
    virtual ~DistributedProductInfo();
};

class DistributedDiaAlias : public E15_QueueItem
{
public:
	DistributedDiaAlias(int cnt);
	virtual ~DistributedDiaAlias();
public:
	DiaType **dt;
	DiaType **tt;
};


#endif
