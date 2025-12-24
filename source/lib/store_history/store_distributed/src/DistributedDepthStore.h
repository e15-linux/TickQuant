#ifndef DISTRIBUTEDPLUGIN_DISTRIBUTEDDEPTHSTORE_H
#define DISTRIBUTEDPLUGIN_DISTRIBUTEDDEPTHSTORE_H


#include "stock_history.h"
#include "distributed_store.h"

class DistributedDepthStore : public E15_DepthStore
{
public:
    DistributedDepthStore(int readonly = 0);
    virtual ~DistributedDepthStore();

    virtual void Init(E15_Ini * ini,int market = E15_InstrumentType_Futures,const char * market_name = 0);
    virtual void Init(int market = E15_InstrumentType_Futures, const char *ini_file = "../ini/store.ini",const char * market_name = 0);

    virtual void * SaveDepth(E15_QIF_Instrument * ins,const MarketDepthFull * depth,void * store_obj);
    virtual void * SaveDepth(E15_QIF_Instrument * ins,E15_String *& buffer,void * store_obj = 0) ;
	virtual void * SaveDepthZip(E15_QIF_Instrument * ins,const E15_StockDataUUID * uid,int tick_cnt,const E15_String * s,const E15_String * k,void * store_obj = 0);

    virtual void Flush(int force_all); //强制写入,避免缓存问题

    //指定时间点加载指定数量，可以是前向，也可以是后向
    virtual int LoadDepth(History_OnDepth f,void * obj,E15_QIF_Instrument * ins,unsigned int date,unsigned int time,int cnt,int direct) ; //dir > 0 ，后向，<0 前向
    //按天加载,如果date = 0,加载最早的日期，date = -1,加载最新日期
    virtual int LoadDepth(History_OnDepth f,void * obj,E15_QIF_Instrument * ins,unsigned int date);
    //加载指定时间范围的数据,cnt = 0,不限制数量
    virtual int LoadDepth(History_OnDepth f,void * obj,E15_QIF_Instrument * ins,E15_StockDataUUID  begin,E15_StockDataUUID  end,unsigned int cnt = 0); //dir > 0 ，后向，<0 前向

    virtual int LoadDepth(History_OnDepth f,void * obj,E15_QIF_Instrument * ins[],int ins_cnt,E15_StockDataUUID  begin,E15_StockDataUUID  end) ; //同时加载多个合约的数据,回测时有用

    virtual int LoadDepth(History_OnDepth f,void * obj,E15_InstrumentCache * ins_map,E15_StockDataUUID  *dt = 0); 
    virtual int QueryInstrument(History_OnInstrument f,void * obj);

    virtual int SaveDominant(unsigned int day,const char * product,const char * id,const char * minor = 0); //保存主力合约关系
    virtual int QueryDominant(DominantQueryParams * params) ; //查询主力合约列表

    virtual int QueryProduct(History_OnProduct f,void * obj);
    virtual void SetZipMethod(const char * method = "zstd");
    virtual void SetDepthBlockType(E15_StoreHistoryDepthBlockType t = E15_StoreHistoryDepthBlockType_8K ) ;
    virtual void UpdateDominant(unsigned int day_begin);
private:
    DistributedStore distributed;
    DBHostInfoRef *getHostDB( E15_QIF_Instrument * ins,unsigned int day,void * obj);

    int readonly;
    E15_String zip_method;
    E15_StoreHistoryDepthBlockType m_block_type;
};


#endif
