#pragma once

#include "E15_tree.h"
#include "E15_db_client.h"
#include "stock_history.h"
#include "E15_pool.h"
#include "E15_stream.h"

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

class InstrumentInfo : public E15_TreeItem
{
public:
	unsigned int  uuid;
	InstrumentBaseInfo info;

	ProductInfo * product;
	int update_product;	//更新新表的内容

	E15_QIF_Instrument * ins;

	unsigned int update_day;//截止日期更新的时间

	E15_Stream *csv;
	int time_fmt;

	E15_Stream *csv_obj;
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




E15_TreeItem *  Create_InstrumentInfo();
E15_TreeItem *  Create_ProductInfo();
void do_load_ins_map(E15_SqlCmd * cmd,E15_Tree * mangle , E15_Tree * product ,E15_Pool * m_mangle_by_uuid = 0 );
void do_load_pro_map(E15_SqlCmd * cmd,E15_Tree * mangle );

void update_ins_day(E15_SqlCmd * cmd );

class InstrumentById : public E15_Object
{
public:
	InstrumentById(){info = 0;ins_id = 0;};
	virtual ~InstrumentById(){};

	InstrumentInfo * info;
	const char * ins_id;


};

struct CreateQueryParams
{
	int market;
	void * obj;
	union
	{
		History_OnInstrument  OnInstrument;
		int (*OnDiaType)(void * obj,int market,DiaType * dt);
	};
	int cnt;
};

int do_QueryInstrument(InstrumentInfo * ti,CreateQueryParams * p);
int do_QueryDiaType(DiaType * dt,CreateQueryParams * p);


int do_save_insmap(InstrumentInfo * ti, E15_SqlCmd * p );
int do_save_productmap(ProductInfo * ti, E15_SqlCmd * p );
int do_save_dia_map(DiaType * obj,E15_SqlCmd * p);

struct ProductCB
{
	void * obj;
	History_OnProduct f;
	int cnt;
};

int do_product_qry(ProductInfo * obj,ProductCB * p);

E15_Object * Create_InstrumentById(void * p);
