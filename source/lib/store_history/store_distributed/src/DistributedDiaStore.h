#ifndef DISTRIBUTEDPLUGIN_DISTRIBUTEDDIASTORE_H
#define DISTRIBUTEDPLUGIN_DISTRIBUTEDDIASTORE_H


#include "stock_history.h"
#include "distributed_store.h"

class DistributedDiaStore : public E15_DiaStore
{
public:
    DistributedDiaStore(int readonly = 0);
    virtual ~DistributedDiaStore();


    virtual void Init( E15_Ini * ini , int market = E15_InstrumentType_Futures ,const char * market_name = 0);
    virtual void Init(int market = E15_InstrumentType_Futures, const char *ini_file = "../ini/store.ini",const char * market_name = 0);


    //mode : 0删除，1新增，2：修改
    virtual void * SaveData(E15_QIF_Instrument * ins,DiaType * dt,const char * data,int len,int mode,void * store_obj);
    virtual void * SaveTag(E15_QIF_Instrument * ins,DiaType * dt,DiaType * tt,const char * data,int len,int mode,void * store_obj) ;
	virtual void * SaveDiaZip(E15_QIF_Instrument * ins,DiaType * dt,const E15_StockDataUUID * uid,int dia_cnt,const E15_String * s,void * store_obj = 0);

    virtual void Flush(int force_all) ;

    //把数据和tag组合成一个包
    virtual int LoadDia(History_OnDia f,void * obj,E15_QIF_Instrument * ins,DiaType * dt,unsigned int date,unsigned int seq,int cnt,int direct); //dir > 0 ，后向，<0 前向
    //单独加载数据
    virtual int LoadData(History_OnDia f,void * obj,E15_QIF_Instrument * ins,DiaType * dt,unsigned int date,unsigned int seq,int cnt,int direct); //dir > 0 ，后向，<0 前向
    //单独加载tag
    virtual int LoadTag(History_OnDia f,void * obj,E15_QIF_Instrument * ins,DiaType * dt,DiaType * tt,unsigned int date,unsigned int seq,int cnt,int direct);//dir > 0 ，后向，<0 前向

    //把数据和tag组合成一个包,加载的是该数据类型下的所有tag,tag没有指定type_index,
    virtual int LoadDia(History_OnDia f,void * obj,E15_QIF_Instrument * ins,DiaType * dt,unsigned int date) ; //dir > 0 ，后向，<0 前向
    //单独加载数据
    virtual int LoadData(History_OnDia f,void * obj,E15_QIF_Instrument * ins,DiaType * dt,unsigned int date); //dir > 0 ，后向，<0 前向

    //单独加载tag
    virtual int LoadTag(History_OnDia f,void * obj,E15_QIF_Instrument * ins,DiaType * dt,DiaType * tt,unsigned int date);//dir > 0 ，后向，<0 前向

    //加载指定范围内的指定tag
    virtual int LoadTag(History_OnDia f,void * obj,E15_QIF_Instrument * ins,DiaType * dt,DiaType * tt,E15_StockDataUUID  begin,E15_StockDataUUID  end,unsigned int cnt  = 0) ;

    virtual int QueryInstrument(History_OnInstrument f,void * obj); //查询合约信息
    virtual int QueryDiaType(DiaTypeMap * m); //查询合约信息

    virtual int SaveDominant(unsigned int day,const char * product,const char * id,const char * minor = 0); //保存主力合约关系
    virtual int QueryDominant(DominantQueryParams * params); //查询主力合约列表

    virtual int LoadData(History_OnDia f,void * obj,E15_QIF_Instrument * ins,DiaType * dt,E15_StockDataUUID  begin,E15_StockDataUUID  end,unsigned int cnt  = 0);

    virtual int QueryProduct(History_OnProduct f,void * obj);

    virtual void SetZipMethod(const char * method = "zstd");
private:
    DistributedStore distributed;
    DBHostInfoRef *getHostDB( E15_QIF_Instrument * ins,unsigned int day,void * obj);
    DiaTypeMap dia;
    E15_Queue * dia_alias;
    int readonly;
    E15_String zip_method;
};


#endif
