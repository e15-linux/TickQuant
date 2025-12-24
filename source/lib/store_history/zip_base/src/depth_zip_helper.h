#ifndef __Depth_Zip_Helper_H
#define __Depth_Zip_Helper_H

#include "E15_zip.h"
#include "zip_store_api.h"

class E15_DepthZipBlockApi : public E15_DepthZipApi
{
public:
    E15_DepthZipBlockApi();
    virtual ~E15_DepthZipBlockApi();

	virtual int OnTick(const char * ins,const MarketDepthFull * depth,E15_QIF_Instrument * ins_obj = 0) ;
    virtual int OnTick(const E15_String * s,E15_QIF_Instrument * ins_obj = 0) ; //s为包含了合约名称()的原始tick数据
	virtual int CheckFinish(const E15_StockDataUUID * day_time,E15_QIF_Instrument * ins_obj = 0) ;//
protected:
    virtual int doCheckFinish(const E15_StockDataUUID * day_time,E15_QIF_Instrument * ins_obj = 0);

    E15_StockDataUUID m_minute; //时间戳,日期yyyymmdd+分钟hhmi00
    unsigned int last_minute;

    E15_Zip zip;
    E15_String  zip_buffer; //包含了合约名称的压缩数据
    E15_String  kzip_buffer;

    DiaKlineInfo *kinfo;
    E15_String  kinfo_buffer;

    E15_DepthZipBlockInfo block;
    zip_store_header header;
    int rebuild;
};


class DepthMinZipApi : public E15_DepthZipBlockApi
{
public:
    DepthMinZipApi();
    virtual ~DepthMinZipApi();
    
    virtual int doCheckFinish(const E15_StockDataUUID * day_time,E15_QIF_Instrument * ins_obj = 0);
};

#endif