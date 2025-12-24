#pragma once

#include "E15_value.h"
#include "E15_tree.h"
#include "E15_ini.h"

#include "E15_queue.h"
#include "E15_zip.h"

#include "DiaTypeMap.h"

#include "E15_db_client.h"
#include "E15_pool.h"

#include "stock_history.h"

class InstrumentInfo;
typedef unsigned int (*CalcDatabaseDay)(unsigned int date );

class DepthStore_Mysql : public E15_DepthStore
{
public:
	DepthStore_Mysql(int readonly);
	virtual ~DepthStore_Mysql();

public:
	virtual void Init(E15_Ini * ini,int market,const char * market_name = 0);
	virtual void Init(int market , const char *root_dir,const char * market_name = 0);

	//存储tick数据
	virtual void * SaveDepth(E15_QIF_Instrument * ins,const MarketDepthFull * depth,void * store_obj);
	virtual void Flush(int force_all) ;
	virtual void KeepAlive();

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
	virtual void * SaveDepthZip(E15_QIF_Instrument * ins,const E15_StockDataUUID * uid,int tick_cnt,const E15_String * s ,const E15_String * k,void * store_obj = 0); //已经压缩完毕的数据;

	virtual void SetZipMethod(const char * method = "zstd");
	virtual void SetDepthBlockType(E15_StoreHistoryDepthBlockType t = E15_StoreHistoryDepthBlockType_8K );

	virtual void UpdateDominant(unsigned int day_begin);

private:
	int load_ins_map();
	int do_update_ins_map(unsigned int day);
	int LoadDepthBackward(InstrumentInfo * instrument,History_OnDepth f,void * obj,E15_QIF_Instrument * ins,unsigned int date,unsigned int time,int cnt);
	int LoadDepthForward(InstrumentInfo * instrument,History_OnDepth f,void * obj,E15_QIF_Instrument * ins,unsigned int date,unsigned int time,int cnt);
private:
	InstrumentInfo * GetTickSql(E15_QIF_Instrument * ins,unsigned int day,InstrumentInfo * sql);

private:
	int m_readonly;
	int m_market;
	E15_String m_main_dir;

	E15_Tree m_mangle; 	//表映射关系
	E15_Tree m_product; //产品信息
private:

	E15_DB_Client  *    m_db;

	E15_SqlCmd 		 * 		m_save_dominant;
	E15_SqlCmd 		 * 		m_save_cmd;

	int 					m_commit_cnt; //

	int InitTickDB(E15_Ini * ini);

	E15_String  m_db_prefix;
	unsigned int m_year_month;
	int check_db_change(unsigned int day );//每月更换库，避免单一库太大，提高读写速度
	E15_String  m_dbname_depth;

	unsigned int check_max_day(InstrumentInfo * instrument,unsigned int day);
	unsigned long max_db_day ;
private:
	E15_SqlCmd 		 * 		m_temp_cmd;

	E15_SqlCmd 		 * 		m_range_cmd;

	E15_SqlCmd 		 * 		m_backward_cmd;
	E15_SqlCmd 		 * 		m_forward_cmd;

	E15_SqlCmd 		 * 		m_cnt_cmd;


	E15_Pool * m_mangle_by_uuid; //逆映射

	int m_is_ok;

	unsigned int m_db_update;

	InstrumentInfo * FindIns(const char * id);

private:
	int m_period_x; //分库周期 100/ 10000
	int db_partition;

	int kinfo_only; //只保存分钟汇总数据，tick
	CalcDatabaseDay pre_db_day;
	CalcDatabaseDay next_db_day;
	E15_StoreHistoryDepthBlockType m_block_type;
};

class DiaStore_SaveCmd;
class DiaStore_ReadCmd;

class DiaStore_Mysql : public E15_DiaStore
{
public:
	DiaStore_Mysql(int readonly);
	virtual ~DiaStore_Mysql();

public:
	virtual void Init(E15_Ini * ini,int market,const char * market_name = 0);
	virtual void Init(int market , const char *root_dir,const char * market_name = 0 );

	virtual void Flush(int force_all) ;
	virtual void KeepAlive();

	//mode: 0-删除 1-新增 2-修改
	virtual void * SaveData(E15_QIF_Instrument * ins, DiaType * dt, const char * data,int len,int mode,void * store_obj);
	virtual void * SaveTag(E15_QIF_Instrument * ins, DiaType * dt, DiaType * tt, const char * data,int len,int mode,void * store_obj);

	//把数据和tag组合成一个包
	virtual int LoadDia(History_OnDia f,void * obj,E15_QIF_Instrument * ins,DiaType * dt,unsigned int date,unsigned int seq,int cnt,int direct); //dir > 0 ，后向，<0 前向
	//单独加载数据
	virtual int LoadData(History_OnDia f,void * obj,E15_QIF_Instrument * ins,DiaType * dt,unsigned int date,unsigned int seq,int cnt,int direct); //dir > 0 ，后向，<0 前向
	//单独加载tag

	//把数据和tag组合成一个包
	virtual int LoadDia(History_OnDia f,void * obj,E15_QIF_Instrument * ins,DiaType * dt,unsigned int date); //dir > 0 ，后向，<0 前向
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
	virtual int QueryDominant(DominantQueryParams * params); //查询主力合约列表
	virtual int QueryProduct(History_OnProduct f,void * obj);

	virtual void * SaveDiaZip(E15_QIF_Instrument * ins,DiaType * dt,const E15_StockDataUUID * uid,int dia_cnt,const E15_String * s,void * store_obj = 0);

	virtual void SetZipMethod(const char * method = "zstd");
	
private:

	void load_dia_map();

	int LoadDiaBackward(InstrumentInfo * instrument,int flag, History_OnDia f,void * obj,E15_QIF_Instrument * ins,DiaType * dt,
				  unsigned int date,unsigned int seq,int cnt);
	int LoadDiaForward(InstrumentInfo * instrument,int flag, History_OnDia f,void * obj,E15_QIF_Instrument * ins,DiaType * dt,
				  unsigned int date,unsigned int seq,int cnt);

	unsigned int calculate_specific_date(E15_QIF_Instrument * ins, unsigned int date);
	int load_dia_data(int flag, History_OnDia f,void * obj,E15_QIF_Instrument * ins,DiaType * dt,unsigned int date,unsigned int seq,int cnt,int direct);
	int load_dia_data(int flag, History_OnDia f,void * obj,E15_QIF_Instrument * ins,DiaType * dt, unsigned int date);

private:
	InstrumentInfo * GetDiaSql(E15_QIF_Instrument * ins,unsigned int day,void * store_obj);
	DiaType *LocalDiaDataType(DiaType * dt);

private:
	int m_readonly;
	int m_market;
	E15_String m_main_dir;
	unsigned int m_last_month;
	unsigned int m_last_year;

	DiaTypeMap m_dia; //图表信息描述
	E15_Tree m_mangle; //表映射关系
	E15_Tree m_product; //产品信息
private:

	E15_DB_Client  *    m_db_data;

	DiaStore_SaveCmd		* m_save_current; //最新的库
	DiaStore_SaveCmd		* m_save_old;	 //旧库（避免在跨年数据时引起数据库频繁切换造成效率低下）

	unsigned long 			  m_commit_cnt;
	DiaStore_SaveCmd		* m_save;

	int InitDiaDB(E15_Ini * ini);
	void read_db_change(unsigned int day );
	DiaStore_SaveCmd * write_db_change(unsigned int day );
	void reset_db_cmd();


	E15_String  m_db_prefix;
	E15_String  m_dbname_mapinfo;
	E15_String  m_dbname_dia;

	unsigned int m_year;
	unsigned int m_db_max;

	E15_SqlCmd 		 * 		m_temp_cmd;
	DiaStore_ReadCmd *      m_read;

private:

	int doCommit(DiaStore_SaveCmd * sd);
	int check_max_day(InstrumentInfo * instrument,unsigned int day);

	InstrumentInfo * FindIns(const char * id);
	int reload_db_data();

private:

	E15_Zip m_zip;
};

