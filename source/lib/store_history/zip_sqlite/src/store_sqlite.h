#pragma once

#include <unistd.h>
#include <sys/time.h>

#include "E15_value.h"
#include "E15_tree.h"
#include "E15_zip.h"

#include "DiaTypeMap.h"
#include "stock_history.h"
#include "zip_store_api.h"

class E15_DB_Client;
class E15_SqlCmd;
class InstrumentInfo;

typedef unsigned int (*CalcDatabaseDay)(unsigned int date );

E15_TreeItem *  Create_InstrumentInfo();

class DepthStore_DB;
class DepthStore_sqlite : public E15_DepthStore
{
public:
	DepthStore_sqlite(int readonly = 0);
	virtual ~DepthStore_sqlite();

public:
	virtual void Init(E15_Ini * ini,int market,const char * market_name = 0);
	virtual void Init(int market , const char *root_dir,const char * market_name = 0 );

	//存储tick数据
	virtual void * SaveDepth(E15_QIF_Instrument * ins,const MarketDepthFull * depth,void * store_obj);
	virtual void Flush(int force_all) ;

	//指定时间点加载指定数量，可以是前向，也可以是后向
	virtual int LoadDepth(History_OnDepth f,void * obj,E15_QIF_Instrument * ins,unsigned int date,unsigned int time,int cnt,int direct); //dir > 0 ，后向，<0 前向
	//按天加载,如果date = 0,加载最早的日期，date = -1,加载最新日期
	virtual int LoadDepth(History_OnDepth f,void * obj,E15_QIF_Instrument * ins,unsigned int date); //dir > 0 ，后向，<0 前向
	virtual int LoadDepth(History_OnDepth f,void * obj,E15_QIF_Instrument * ins,E15_StockDataUUID  begin,E15_StockDataUUID  end,unsigned int max_cnt);

	virtual int LoadDepth(History_OnDepth f,void * obj,E15_QIF_Instrument * ins_list[],int ins_cnt,E15_StockDataUUID  begin,E15_StockDataUUID  end); //同时加载多个合约的数据,回测时有用
	virtual int LoadDepth(History_OnDepth f,void * obj,E15_InstrumentCache * ins_map,E15_StockDataUUID  *dt = 0);

	virtual int QueryInstrument(History_OnInstrument f,void * obj) ; //查询合约信息

	virtual int SaveDominant(unsigned int day,const char * product,const char * dominant,const char * minor) ; //保存主力合约关系
	virtual int QueryDominant(DominantQueryParams * params) ; //查询主力合约列表
	virtual int QueryProduct(History_OnProduct f,void * obj);

	virtual void * SaveDepth(E15_QIF_Instrument * ins,E15_String *& buffer,void * store_obj = 0);
	virtual void * SaveDepthZip(E15_QIF_Instrument * ins,const E15_StockDataUUID * uid,int tick_cnt,const E15_String * s ,const E15_String * k ,void * store_obj = 0); //已经压缩完毕的数据;

	virtual void SetZipMethod(const char * method = "zstd");
	virtual void SetDepthBlockType(E15_StoreHistoryDepthBlockType t = E15_StoreHistoryDepthBlockType_8K );

	virtual void UpdateDominant(unsigned int day_begin);
private:

	int load_ins_map();
	int reload_ins_map();

	int LoadDepthBackward(InstrumentInfo * instrument,History_OnDepth f,void * obj,E15_QIF_Instrument * ins,unsigned int date,unsigned int time,int cnt);
	int LoadDepthForward(InstrumentInfo * instrument,History_OnDepth f,void * obj,E15_QIF_Instrument * ins,unsigned int date,unsigned int time,int cnt);

	unsigned int calculate_specific_date(E15_QIF_Instrument * ins, unsigned int date);

	
private:
	InstrumentInfo * WriteGetTickSql(E15_QIF_Instrument * ins,unsigned int day,InstrumentInfo * sql);
	InstrumentInfo * FindIns(const char * id);
private:
	int m_readonly;
	E15_ExchangeId m_market;

	E15_String m_main_dir;
	unsigned int m_last_month;

	DepthStore_DB * m_db_read;
	DepthStore_DB * m_db_write;
	E15_Tree m_mangle; //表映射关系
	E15_Tree m_product; //表映射关系

	int commit_cnt;

	E15_StoreHistoryDepthBlockType  m_block_type;

	CalcDatabaseDay pre_db_day;
	CalcDatabaseDay next_db_day;
	unsigned int m_period_x ; 

	DayRange day_range;
};

class DiaStore_DB;
struct DiaTypeID;

class DiaStore_sqlite : public E15_DiaStore
{
public:
	DiaStore_sqlite(int readonly = 0);
	virtual ~DiaStore_sqlite();

public:
	virtual void Init(E15_Ini * ini,int market,const char * market_name = 0);
	virtual void Init(int market , const char *root_dir,const char * market_name = 0 );

	virtual void Flush(int force_all) ;

	//mode: 0-删除 1-新增 2-修改
	virtual void * SaveData(E15_QIF_Instrument * ins, DiaType * dt, const char * data,int len,int mode,void * store_obj);
	virtual void * SaveTag(E15_QIF_Instrument * ins, DiaType * dt, DiaType * tt, const char * data,int len,int mode,void * store_obj);

	//把数据和tag组合成一个包
	virtual int LoadDia(History_OnDia f,void * obj,E15_QIF_Instrument * ins,DiaType * dt,unsigned int date,unsigned int seq,int cnt,int direct); //dir > 0 ，后向，<0 前向
	virtual int LoadDia(History_OnDia f,void * obj,E15_QIF_Instrument * ins,DiaType * dt,unsigned int date); //dir > 0 ，后向，<0 前向
	//单独加载数据
	virtual int LoadData(History_OnDia f,void * obj,E15_QIF_Instrument * ins,DiaType * dt,unsigned int date,unsigned int seq,int cnt,int direct); //dir > 0 ，后向，<0 前向
	//单独加载tag

	//把数据和tag组合成一个包
	
	//单独加载数据
	virtual int LoadData(History_OnDia f,void * obj,E15_QIF_Instrument * ins,DiaType * dt,unsigned int date); //dir > 0 ，后向，<0 前向
	virtual int LoadData(History_OnDia f,void * obj,E15_QIF_Instrument * ins,DiaType * dt,E15_StockDataUUID  begin,E15_StockDataUUID  end,unsigned int cnt  = 0);

	//单独加载tag
	virtual int LoadTag(History_OnDia f,void * obj,E15_QIF_Instrument * ins,DiaType * dt,DiaType * tt,unsigned int date);//dir > 0 ，后向，<0 前向
	virtual int LoadTag(History_OnDia f,void * obj,E15_QIF_Instrument * ins,DiaType * dt,DiaType * tt,unsigned int date,unsigned int seq,int cnt,int direct);//dir > 0 ，后向，<0 前向

	//加载指定范围内的指定tag
	virtual int LoadTag(History_OnDia f,void * obj,E15_QIF_Instrument * ins,DiaType * dt,DiaType * tt,E15_StockDataUUID  begin,E15_StockDataUUID  end,unsigned int max_cnt);

	virtual int QueryInstrument(History_OnInstrument f,void * obj) ; //查询合约信息
	virtual int QueryDiaType(DiaTypeMap * map) ; //查询合约信息

	virtual int SaveDominant(unsigned int day,const char * product,const char * dominant,const char * minor) ; //保存主力合约关系
	virtual int QueryProduct(History_OnProduct f,void * obj);

	virtual void * SaveDiaZip(E15_QIF_Instrument * ins,DiaType * dt,const E15_StockDataUUID * uid,int dia_cnt,const E15_String * s,void * store_obj = 0);

	virtual void SetZipMethod(const char * method = "zstd");
	virtual int QueryDominant(DominantQueryParams * params) ; //查询主力合约列表
private:

	void read_db_change(unsigned int day );
	DiaStore_DB * write_db_change(unsigned int day );

	void load_dia_map(const char * db_name);

	int LoadDiaBackward(InstrumentInfo * instrument,int flag, History_OnDia f,void * obj,E15_QIF_Instrument * ins,DiaType * dt,
				  unsigned int date,unsigned int seq,int cnt);
	int LoadDiaForward(InstrumentInfo * instrument,int flag, History_OnDia f,void * obj,E15_QIF_Instrument * ins,DiaType * dt,
				  unsigned int date,unsigned int seq,int cnt);


	unsigned int calculate_specific_date(E15_QIF_Instrument * ins, unsigned int date);
	int load_dia_data(int flag, History_OnDia f,void * obj,E15_QIF_Instrument * ins,DiaType * dt,
					  unsigned int date,unsigned int seq,int cnt,int direct);
	int load_dia_data(int flag, History_OnDia f,void * obj,E15_QIF_Instrument * ins,DiaType * dt, unsigned int date);

private:
	InstrumentInfo * GetDiaSql(DiaStore_DB * db,E15_QIF_Instrument * ins,unsigned int day,InstrumentInfo * sql );

	DiaType *LocalDiaDataType(DiaType * dt,DiaStore_DB * db = 0);

	int reload_ins_map();
	InstrumentInfo * FindIns(const char * id);
private:
	int m_readonly;
	E15_ExchangeId m_market;
	E15_String m_main_dir;
	unsigned int m_last_year;

	E15_DB_Client * m_db_read;

	DiaStore_DB * m_master;
	DiaStore_DB * m_slave;

	DiaTypeMap m_dia; //图表信息描述
	E15_Tree m_mangle; //表映射关系
	E15_Tree m_product;

	unsigned int m_max_year;

private:

	E15_Zip m_zip;

	friend void do_flush_dia_k(InstrumentInfo * sql,DiaStore_sqlite * obj,E15_KlineZipApi * k,DiaTypeID * did);
	//int do_flush_dia_zip(InstrumentInfo * sql,DiaStore_sqlite * obj);
};
