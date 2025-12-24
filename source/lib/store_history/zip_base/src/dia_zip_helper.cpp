#include <string.h>

#include "dia_zip_helper.h"

KlineZipHelper::KlineZipHelper(E15_PeriodCalc pfunc)
{
    zip_buffer = new E15_String;
    m_cache.zip_data = zip_buffer;
    m_cache.dt = &Period_Id;
    m_cache.dia_cnt = 0;
    info = &m_cache;

    header.zipType = m_zip.Method("zstd");
    m_zip.zip_start(zip_buffer);

    header.diaCnt = 0;
    header.insLen = 0;

    period_func = pfunc;
}

KlineZipHelper::~KlineZipHelper()
{
    delete zip_buffer;
}

int KlineZipHelper::OnDia(const char * ins_id,const char * data,int len,int mode)
{
    DiaDataBase * base = (DiaDataBase*)data;
    if( base->uuid <= k_uuid.uuid )
        return 0;    
    if( !k_uuid.uuid )
    {
        header.diaCnt = 0;
        zip_buffer->Resize(sizeof(zip_store_header));
        header.insLen = strlen(ins_id) + 1;
        zip_buffer->Memcat(ins_id,header.insLen);
        m_zip.zip_start(zip_buffer);
    }
    header.diaCnt++;
    m_zip.zip(data,len);    
    k_uuid.uuid = base->uuid;
    return 1;
}


int KlineZipHelper::OnDia(const E15_String * s)//s为包含了合约名称()的原始tick数据
{
    const char * data = s->c_str();
    const char * ins_id = 0;
    const char * data_ptr = 0;
    int data_len = Decode_InstrumentPreData(data,s->Length(),&ins_id,(const char **)&data_ptr);

    return OnDia(ins_id,data_ptr,data_len,1);
}

int KlineZipHelper::CheckFinish(const E15_StockDataUUID * dt,E15_QIF_Instrument * ins_obj )
{
    if( info->dt->uuid == 0 )
        return 0;
    if( header.diaCnt == 0)
        return 0;
    E15_StockDataUUID id;
    do
    {
        if( !dt )
            break;
        if( info->dt->day != dt->day )
            break;
        id.uuid = info->dt->uuid;
        if( period_func(dt,&id) )
            break;
        return 0;
    } while (0);

    k_uuid.uuid = 0;
    m_zip.zip_end();

    zip_store_header * ph = (zip_store_header*)zip_buffer->c_str();
    *ph = header;
    header.diaCnt = 0;
    return 1;
}

E15_StockDataUUID * E15_StockZipHelper::E15_PeriodMinute(const E15_StockDataUUID * uuid,E15_StockDataUUID * period)
{
    unsigned minute = E15_StockZipHelper::CalcDepthMinuteTime(uuid->time);
    if( period->day != uuid->day )
    {
        period->day = uuid->day;
        period->time = minute;
        return period;
    }

    if( period->time == minute )
        return 0;

    period->time = minute;
    return period;
}

E15_StockDataUUID * E15_StockZipHelper::E15_PeriodHour(const E15_StockDataUUID * uuid,E15_StockDataUUID * period)
{
    unsigned int minute = E15_StockZipHelper::CalcDepthMinuteTime(uuid->time);
    unsigned int hour = minute - minute % 10000000;
    if( period->day != uuid->day )
    {
        period->day = uuid->day;
        period->time = hour;
        return period;
    }

    if( period->time == hour)
        return 0;

    period->time = hour;
    return period;
}

E15_StockDataUUID * E15_StockZipHelper::E15_PeriodDay(const E15_StockDataUUID * uuid,E15_StockDataUUID * period)
{
    if( period->day != uuid->day )
    {
        period->day = uuid->day;
        period->time = 0;
        return period;
    }

    return 0;
}

E15_KlineZipApi * E15_StockZipHelper::CreateKlineZipApi(E15_PeriodCalc period_func)
{
    return new KlineZipHelper(period_func);
}

int E15_StockZipHelper::UnzipDia(E15_Zip * zip,void * cbdata,on_unzip_dia callback_func,const char * data,int len)
{
    if( len < sizeof(zip_store_header))
        return 0;
    zip_store_header * dh = (zip_store_header *)data;
    if( dh->diaCnt < 1)
        return 0;
    const char * ins_id = data + sizeof(zip_store_header);

    const char * zip_ptr = ins_id + dh->insLen ;
    int data_len = len - sizeof(zip_store_header) - (int)dh->insLen;

    E15_String unzip_buffer;
    zip->unzip_start(&unzip_buffer);
    zip->unzip(zip_ptr,data_len );
    zip->unzip_end();

    int item_len = unzip_buffer.Length() / dh->diaCnt;
    if( item_len < (sizeof(DiaDataBase) + sizeof(DiaKline) ) )
        return 0;

    DiaDataBase * kbase;
    DiaKline * kinfo;
    const char * pstr = unzip_buffer.c_str();
    for( int i=0; i< dh->diaCnt; i++ )
    {
        kbase = (DiaDataBase *)pstr;
        kinfo = (DiaKline * )(pstr + sizeof(DiaDataBase) );
        callback_func(ins_id,kbase,kinfo,cbdata);
        pstr += item_len;
    }
    return dh->diaCnt;
}

int E15_StockZipHelper::UnzipDia(void * cbdata,on_unzip_dia callback_func,const char * data,int len)
{
    E15_Zip zip;
    zip.Method(2);
    return UnzipDia(&zip,cbdata,callback_func,data,len);
}
