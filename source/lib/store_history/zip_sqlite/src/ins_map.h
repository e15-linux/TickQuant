#pragma once

#include "E15_tree.h"
#include "E15_db_client.h"
#include "stock_history.h"
#include "dia_base.h"
#include "zip_store_api.h"

class E15_SqlCmd;


class ProductInfo : public E15_TreeItem
{
public:
	ProductBaseInfo info;
	int write_db;
public:

	E15_String exch_buf;
	E15_String name_buf;

	ProductInfo();
	virtual ~ProductInfo();
};

struct DiaTypeID
{
	union
	{
		struct
		{
			unsigned short type_index;
			unsigned short parent_index;
		};
		unsigned int id;
	};
};

class InstrumentInfo : public E15_TreeItem
{
public:
	unsigned int  uuid;
	InstrumentBaseInfo info;
	//写的sql简单，固定，所以初始化一次
	E15_SqlCmd 	*cmd[2]; //0 master write , 1 slave write
	ProductInfo * product;
	int update_product;	//更新新表的内容

//	E15_QIF_Instrument * ins;

	unsigned int update_day;

	E15_DepthZipApi *zip_depth;

	DiaTypeID		min_did;

	E15_KlineZipApi *zip_k_hour;
	E15_KlineZipApi *zip_k_min;
	DiaTypeID		 hour_did;

	E15_QIF_RateParams rate;
	E15_QIF_Margin     margin;
	E15_QIF_Charge     charge;
	// memset(&margin,0,sizeof(margin));
	// memset(&charge,0,sizeof(charge));
	// rate.margin = &margin;
	// rate.charge = &charge;
public:
	InstrumentInfo();
	virtual ~InstrumentInfo();
};


struct CreateMangleParams
{
	int nRet ;
	E15_DB_Client * db;
	E15_SqlCmd * cmd;
	const char * sql;
	int master_slave;
	unsigned long day;
};




//E15_TreeItem *  Create_InstrumentInfo();
E15_TreeItem *  Create_ProductInfo();

int do_init_save_stmt(InstrumentInfo * ti,CreateMangleParams * p);
int do_close_stmt(InstrumentInfo * ti,int * p);
int do_save_insmap(InstrumentInfo * ti,E15_SqlCmd * cmd );

int do_save_productmap(ProductInfo * ti, E15_SqlCmd * p );

void do_load_ins_map(const char * dbfile,E15_Tree * mangle ,E15_Tree * product,DayRange * dr);
void do_load_pro_map(const char * dbfile,E15_Tree * mangle );

int do_create_mangle(InstrumentInfo * ti,CreateMangleParams * p );

int do_save_dia_map(DiaType * obj,DiaType *parent,CreateMangleParams * p);

struct CreateQueryParams
{
	int market;
	void * obj;
	union
	{
		History_OnInstrument OnInstrument;
		int (*OnDiaType)(void * obj,int market,DiaType * dt);
	};
	int cnt;
};

int do_QueryInstrument(InstrumentInfo * ti,CreateQueryParams * p);
int do_QueryDiaType(DiaType * dt,CreateQueryParams * p);
void update_ins_date(InstrumentInfo *  sql,E15_SqlCmd * cmd);

struct ProductCB
{
	void * obj;
	History_OnProduct f;
	unsigned int day;
	int cnt;
};

int do_product_qry(ProductInfo * obj,ProductCB * p);
InstrumentInfo * do_get_sql_obj(E15_Tree * tree,const char * id,InstrumentInfo * sql);