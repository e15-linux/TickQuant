#ifndef __Dia_Zip_Helper_H
#define __Dia_Zip_Helper_H

#include "E15_zip.h"
#include "zip_store_api.h"

//对于分钟K，每小时一个缓存对象管理
class  KlineZipHelper : public E15_KlineZipApi
{
public:
    KlineZipHelper(E15_PeriodCalc period_func);
    virtual ~KlineZipHelper();

	virtual int CheckFinish(const E15_StockDataUUID * day_time,E15_QIF_Instrument * ins_obj = 0)  ;//
	virtual int OnDia(const char * ins,const char * data,int len,int mode) ;
    virtual int OnDia(const E15_String * s) ; //s为包含了合约名称()的原始tick数据

private:

    E15_StockDataUUID Period_Id;
    E15_String  * zip_buffer; //包含了合约名称()的压缩数据
    E15_KlineZipBlockInfo m_cache;

    E15_Zip m_zip;

    E15_StockDataUUID k_uuid;
    E15_PeriodCalc period_func;
    zip_store_header header;
};


#endif