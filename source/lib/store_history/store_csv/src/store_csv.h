#pragma once

#include "stock_history.h"
#include "E15_value.h"
#include "E15_tree.h"
#include "E15_ini.h"
#include "E15_stream.h"
#include "E15_queue.h"
#include "E15_zip.h"

#include "DiaTypeMap.h"

#include "E15_pool.h"

#include "csv_header.h"

#include "dia_base.h"
#include "zip_store_api.h"

class InstrumentInfo;

struct CsvWriteItem
{
	do_csv_write csv_write_val;
	const char * def_val;
};

struct CsvWriteInfo
{
	InstrumentInfo * sql;
	CsvWriteItem *m_csv_item;
	int m_out_cnt;
};

class DepthStore_CSV : public E15_DepthStore
{
public:
	DepthStore_CSV(int readonly);
	virtual ~DepthStore_CSV();

public:
	virtual void Init(E15_Ini * ini,int market,const char * market_name = 0);
	virtual void Init(int market , const char *root_dir ,const char * market_name = 0);

	//存储tick数据
	virtual void * SaveDepth(E15_QIF_Instrument * ins,const MarketDepthFull * depth,void * store_obj);

private:
	InstrumentInfo * GetTickSql(E15_QIF_Instrument * ins,unsigned int day,InstrumentInfo * sql);

	virtual void Flush(int force_all = 0); //强制写入,避免缓存问题

	virtual int QueryInstrument(History_OnInstrument f,void * obj) {return 0;};
	virtual int SaveDominant(unsigned int day,const char * product,const char * dominant,const char * minor) {return 0;}; //保存主力合约关系
	virtual int QueryDominant(DominantQueryParams * params) {return 0;};//查询主力合约列表
	virtual int QueryProduct(History_OnProduct f,void * obj) {return 0;};
	virtual int QueryDiaType(DiaTypeMap * map) {return 0;};//查询合约信息

	virtual void * SaveDepth(E15_QIF_Instrument * ins,E15_String *& buffer,void * store_obj = 0) {return 0;};
	virtual void * SaveDepthZip(E15_QIF_Instrument * ins,const E15_StockDataUUID * uid,int tick_cnt,const E15_String * s,const E15_String * k,void * store_obj = 0); //已经压缩完毕的数据;


	//指定时间点加载指定数量，可以是前向，也可以是后向
	virtual int LoadDepth(History_OnDepth f,void * obj,E15_QIF_Instrument * ins,unsigned int date,unsigned int time,int cnt,int direct) {return 0;}; //dir > 0 ，后向，<0 前向
	//按天加载,如果date = 0,加载最早的日期，date = -1,加载最新日期
	virtual int LoadDepth(History_OnDepth f,void * obj,E15_QIF_Instrument * ins,unsigned int date) {return 0;};
	//加载指定时间范围的数据,cnt = 0,不限制数量
	virtual int LoadDepth(History_OnDepth f,void * obj,E15_QIF_Instrument * ins,E15_StockDataUUID  begin,E15_StockDataUUID  end,unsigned int max_cnt = 0) {return 0;}; //dir > 0 ，后向，<0 前向
	//同时加载多个合约
	virtual int LoadDepth(History_OnDepth f,void * obj,E15_QIF_Instrument * ins_list[],int ins_cnt,E15_StockDataUUID  begin,E15_StockDataUUID  end) {return 0;}; //同时加载多个合约的数据,回测时有用

	virtual void SetZipMethod(const char * method = "zstd");
	virtual void SetDepthBlockType(E15_StoreHistoryDepthBlockType t = E15_StoreHistoryDepthBlockType_8K ){};
	virtual void UpdateDominant(unsigned int day_begin){};

private:
	E15_String m_main_dir;
	E15_Tree m_mangle; 	//表映射关系
	E15_Tree m_product; //产品信息
private:

	E15_Tree m_header;

	CsvWriteInfo m_out;

	E15_Stream * csv;
	int time_fmt;

	E15_Value csv_header;

};

