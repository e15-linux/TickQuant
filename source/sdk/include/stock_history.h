#ifndef __Stock_History_H
#define __Stock_History_H


#ifdef E15_Stock_History_export
        #ifndef E15_Stock_History_API
                #ifdef WIN32
                        #define E15_Stock_History_API __declspec(dllexport)
                #else
                        #define E15_Stock_History_API __attribute__((visibility("default")))
                #endif
        #endif
#else
        #ifndef E15_Stock_History_API
                #ifdef WIN32
                        #define E15_Stock_History_API __declspec(dllimport)
                #else
                        #define E15_Stock_History_API
                #endif
        #endif
#endif


#include "stock_data.h"
#include "E15_string.h"
#include "E15_ini.h"

#include "instrument_mgr.h"
#include "DiaTypeMap.h"

typedef struct StockHistoryData
{
	E15_StockDataUUID uid;	//对应的时间/序号
	const char * data;		//原始数据
	int len;				//数据长度
	int minute_cnt;			//包含的分钟数量
	int item_cnt; //包含的基本元素个数（n tick/ n kline）
	const char * kinfo; //新版本的数据，提供该数据，便于快速查询
	int kinfo_len;
	short zip_flag;		//是否压缩格式的数据
}StockHistoryData;


typedef int (*History_OnDepth)(void * obj,E15_QIF_Instrument * ins,const StockHistoryData * data);
typedef int (*History_OnDia)(void * obj,E15_QIF_Instrument * ins,DiaType * dt,DiaType * tt, const StockHistoryData * data);

typedef int (*History_OnInstrument)(void * obj,const InstrumentBaseInfo * info,const ProductBaseInfo * pro,unsigned int  mangle_id);
typedef int (*History_OnDominant)(void * obj,unsigned int day,const char * product,const char * dominant,const char * minor);
typedef int (*History_OnDiaType)(void * obj,int market,DiaType * dt);
typedef int (*History_OnProduct)(void * obj,const ProductBaseInfo * p);

enum E15_StoreHistoryDepthBlockType
{
	E15_StoreHistoryDepthBlockType_OldMinute,//兼容老格式
	E15_StoreHistoryDepthBlockType_Minute,	//新格式，为了缓存，便于当日数据的存取
	E15_StoreHistoryDepthBlockType_8K
};

typedef struct DominantQueryParams
{
	History_OnDominant cb_func;
	void * cb_data;
	DayRange range;
	const char * product; //当product == NULL,表示查询所有，否则查询指定品种
}DominantQueryParams;

class E15_Stock_History_API E15_StoreHistory
{
public:
	E15_StoreHistory(int readonly = 0){};
	virtual ~E15_StoreHistory(){};

	virtual void Init(E15_Ini * ini,int market = E15_InstrumentType_Futures,const char * market_name = 0) = 0;
	virtual void Init(int market = E15_InstrumentType_Futures, const char *ini_file = "../ini/store.ini",const char * market_name = 0)  = 0;

	virtual void Flush(int force_all = 0) = 0; //强制写入,避免缓存问题
	virtual void KeepAlive() {}; //数据库激活,避免数据库长时间无操作后断开

	virtual int QueryInstrument(History_OnInstrument f,void * obj) = 0;
	virtual int SaveDominant(unsigned int day,const char * product,const char * dominant,const char * minor) = 0; //保存主力合约关系
	virtual int QueryDominant(DominantQueryParams * params) = 0; //查询主力合约列表

	virtual int QueryProduct(History_OnProduct f,void * obj) = 0;
	virtual int QueryDiaType(DiaTypeMap * map) = 0; //查询合约信息

	virtual void * SaveDepth(E15_QIF_Instrument * ins,const MarketDepthFull * depth,void * store_obj = 0) = 0;
	virtual void * SaveDepth(E15_QIF_Instrument * ins,E15_String *& buffer,void * store_obj = 0)  = 0 ;
	virtual void * SaveDepthZip(E15_QIF_Instrument * ins,const E15_StockDataUUID * uid,int tick_cnt,const E15_String * s,const E15_String * k ,void * store_obj = 0) = 0; //已经压缩完毕的数据;

	virtual void * SaveData(E15_QIF_Instrument * ins,DiaType * dt,const char * data,int len,int mode,void * store_obj = 0) = 0;
	virtual void * SaveTag(E15_QIF_Instrument * ins,DiaType * dt,DiaType * tt,const char * data,int len,int mode,void * store_obj = 0) = 0;
	virtual void * SaveDiaZip(E15_QIF_Instrument * ins,DiaType * dt,const E15_StockDataUUID * uid,int dia_cnt,const E15_String * s,void * store_obj = 0) = 0;
	virtual void SetZipMethod(const char * method = "zstd") = 0;
	virtual void SetDepthBlockType(E15_StoreHistoryDepthBlockType t = E15_StoreHistoryDepthBlockType_8K ) = 0;
	virtual void UpdateDominant(unsigned int day_begin = 0) = 0;
};


class E15_Stock_History_API E15_DepthStore : public E15_StoreHistory
{
public:
	E15_DepthStore(int readonly = 0){};
	virtual ~E15_DepthStore(){};

	//指定时间点加载指定数量，可以是前向，也可以是后向
	virtual int LoadDepth(History_OnDepth f,void * obj,E15_QIF_Instrument * ins,unsigned int date,unsigned int time,int cnt,int direct) = 0; //dir > 0 ，后向，<0 前向
	//按天加载,如果date = 0,加载最早的日期，date = -1,加载最新日期
	virtual int LoadDepth(History_OnDepth f,void * obj,E15_QIF_Instrument * ins,unsigned int date) = 0;
	//加载指定时间范围的数据,cnt = 0,不限制数量
	virtual int LoadDepth(History_OnDepth f,void * obj,E15_QIF_Instrument * ins,E15_StockDataUUID  begin,E15_StockDataUUID  end,unsigned int max_cnt = 0) = 0; //dir > 0 ，后向，<0 前向
	//同时加载多个合约
	virtual int LoadDepth(History_OnDepth f,void * obj,E15_QIF_Instrument * ins_list[],int ins_cnt,E15_StockDataUUID  begin,E15_StockDataUUID  end) = 0; //同时加载多个合约的数据,回测时有用
	//加载指定时间戳的所有合约的tick,当dt = 0,加载每个合约的最新tick
	virtual int LoadDepth(History_OnDepth f,void * obj,E15_InstrumentCache * ins_map,E15_StockDataUUID  *dt = 0){return 0;}; 

	virtual int QueryDiaType(DiaTypeMap*) {return 0;}
	virtual void * SaveData(E15_QIF_Instrument * ins,DiaType * dt,const char * data,int len,int mode,void * store_obj = 0){return store_obj;};
	virtual void * SaveTag(E15_QIF_Instrument * ins,DiaType * dt,DiaType * tt,const char * data,int len,int mode,void * store_obj = 0) {return store_obj;};
	virtual void * SaveDiaZip(E15_QIF_Instrument * ins,DiaType * dt,const E15_StockDataUUID * uid,int dia_cnt,const E15_String * s,void * store_obj = 0){return store_obj;};
};


class E15_Stock_History_API E15_DiaStore : public E15_StoreHistory
{
public:
	E15_DiaStore(int readonly = 0){};
	virtual ~E15_DiaStore(){};

	//mode : 0删除，1新增，2：修改
	//单独加载数据
	virtual int LoadData(History_OnDia f,void * obj,E15_QIF_Instrument * ins,DiaType * dt,unsigned int date)  {return 0;}; //dir > 0 ，后向，<0 前向
	virtual int LoadData(History_OnDia f,void * obj,E15_QIF_Instrument * ins,DiaType * dt,unsigned int date,unsigned int seq,int cnt,int direct)  {return 0;}; //dir > 0 ，后向，<0 前向
	virtual int LoadData(History_OnDia f,void * obj,E15_QIF_Instrument * ins,DiaType * dt,E15_StockDataUUID  begin,E15_StockDataUUID  end,unsigned int cnt  = 0)  {return 0;};

	//单独加载tag
	virtual int LoadTag(History_OnDia f,void * obj,E15_QIF_Instrument * ins,DiaType * dt,DiaType * tt,unsigned int date)  {return 0;};//dir > 0 ，后向，<0 前向
	virtual int LoadTag(History_OnDia f,void * obj,E15_QIF_Instrument * ins,DiaType * dt,DiaType * tt,unsigned int date,unsigned int seq,int cnt,int direct) {return 0;};//dir > 0 ，后向，<0 前向
	virtual int LoadTag(History_OnDia f,void * obj,E15_QIF_Instrument * ins,DiaType * dt,DiaType * tt,E15_StockDataUUID  begin,E15_StockDataUUID  end,unsigned int cnt  = 0)  {return 0;};

	//把数据和tag组合成一个包
	virtual int LoadDia(History_OnDia f,void * obj,E15_QIF_Instrument * ins,DiaType * dt,unsigned int date,unsigned int seq,int cnt,int direct)  {return 0;}; //dir > 0 ，后向，<0 前向
	//把数据和tag组合成一个包,加载的是该数据类型下的所有tag,tag没有指定type_index,
	virtual int LoadDia(History_OnDia f,void * obj,E15_QIF_Instrument * ins,DiaType * dt,unsigned int date) {return 0;}; //dir > 0 ，后向，<0 前向
	virtual void SetDepthBlockType(E15_StoreHistoryDepthBlockType t = E15_StoreHistoryDepthBlockType_8K ){};
	virtual int QueryDominant(DominantQueryParams * params){return 0;};
protected:
	virtual void * SaveDepth(E15_QIF_Instrument * ins,const MarketDepthFull * depth,void * store_obj = 0) {return store_obj;};
	virtual void * SaveDepth(E15_QIF_Instrument * ins,E15_String *& buffer,void * store_obj = 0) {return store_obj;};
	virtual void * SaveDepthZip(E15_QIF_Instrument * ins,const E15_StockDataUUID * uid,int tick_cnt,const E15_String * s,const E15_String * k,void * store_obj = 0) {return store_obj;};
	virtual void UpdateDominant(unsigned int day_begin){};

};

extern "C"
{
	E15_Stock_History_API E15_DepthStore * Create_E15_DepthStore(int readonly);
	E15_Stock_History_API E15_DiaStore * Create_E15_DiaStore(int readonly);
};

#endif
