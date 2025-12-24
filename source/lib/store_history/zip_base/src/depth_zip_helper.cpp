#include <string.h>

#include "depth_zip_helper.h"

inline const char * Buffer2Depth(const E15_String * s,MarketDepthFull * depth)
{
    const char * data = s->c_str();
    const char * ins_id = 0;
    MarketDepthData2 * depth2 = 0;
    int data_len = Decode_InstrumentPreData(data,s->Length(),&ins_id,(const char **)&depth2);
    int bid_ask_len = data_len - sizeof(MarketDepthData2);

    depth->bid_ask = 0;
    depth->bid_ask_cnt = 0;
    depth->base = &depth2->base;
    depth->fix = &depth2->fix;
    depth->minute = &depth2->minute;

    if( bid_ask_len > 0 )
    {
        depth->bid_ask_cnt = bid_ask_len / sizeof(MarketBidAsk);
        depth->bid_ask = (MarketBidAsk *)(s->tail(bid_ask_len) );
    }
    return ins_id;
}

int do_UnzipDepth_data(E15_Zip * unzip,E15_String * unzip_buffer,const char * data,int len)
{
    zip_store_header * ph = (zip_store_header*)data;

    unzip->unzip_start(unzip_buffer);
    unzip->unzip(data + sizeof(zip_store_header) + ph->insLen,len - (sizeof(zip_store_header) + ph->insLen));
    unzip->unzip_end();

    int unzip_len = unzip_buffer->Length() - sizeof(MarketDepthFix);  
    return unzip_len;
}

int do_UnzipDepth_data(E15_String * unzip_buffer,const char * data,int len)
{
    E15_Zip unzip;
    unzip.Method("zstd");
    return do_UnzipDepth_data(&unzip,unzip_buffer,data,len);
}


E15_DepthZipBlockApi::E15_DepthZipBlockApi()
{
    m_minute.uuid = 0;
    info = &block;
    block.minute_cnt = 0;
    block.depth_cnt = 0;

    block.minute = &m_minute;
    block.kinfo_data = &kzip_buffer;
    block.zip_data = &zip_buffer;
    
    kinfo = 0;
    last_minute = 0;
    rebuild = 1;

    header.zipType = zip.Method("zstd");
    //header.zipType = zip.Method("zlib");
    header.bid_ask_cnt = 0;
    header.insLen = 0;
    header.depthCnt = 0;
    header.minCnt = 0;    
}

E15_DepthZipBlockApi::~E15_DepthZipBlockApi()
{

}

int E15_DepthZipBlockApi::OnTick(const char * ins,const MarketDepthFull * depth_full,E15_QIF_Instrument * ins_obj)
{
    unsigned int minute = depth_full->minute->minute*1000;
    if ( minute == 0 && (depth_full->base->nTime - depth_full->base->nTime % 100000) != 0  )
    {
        minute = E15_StockZipHelper::CalcDepthMinuteTime(depth_full->base->nTime,ins_obj);
    }
    
    if( rebuild )
    {
        rebuild = 0;
        last_minute = minute;
        zip_buffer.Resize(sizeof(zip_store_header),0);
        zip_buffer.Strcat(ins);
        zip_buffer.Addch(0,1);
        header.bid_ask_cnt = depth_full->bid_ask_cnt;
        header.insLen = zip_buffer.Length() - sizeof(zip_store_header);
        header.depthCnt = 0;
        header.minCnt = 0;

        m_minute.day = depth_full->base->nActionDay;
        m_minute.time = minute;

        zip.zip_start(&zip_buffer);
        zip.zip( (const char *)depth_full->fix ,sizeof(MarketDepthFix));
        kinfo = 0;

        kinfo_buffer.Reset();
    }

    unsigned char bid_ask_cnt = header.bid_ask_cnt;
    
    zip.zip( (const char *)depth_full->base ,sizeof(MarketDepthBase2));
    if( bid_ask_cnt > 0 )
        zip.zip( (const char *)depth_full->bid_ask ,sizeof( bid_ask_cnt * sizeof(MarketBidAsk) ));

    header.depthCnt++;
    do
    {
        int new_k = 1;
        do
        {
            if( !kinfo  )
                break;
            if (kinfo->uuid.day != depth_full->base->nActionDay )
                break;
            if (kinfo->uuid.time != minute ) 
                break;
            
            new_k = 0;
            if( depth_full->base->nPrice > kinfo->data.max_item.price )
            {
				kinfo->data.max_item.price = depth_full->base->nPrice;
				kinfo->data.max_item.date = depth_full->base->nActionDay;
				kinfo->data.max_item.time = depth_full->base->nTime;
				kinfo->data.max_item.seq = depth_full->base->nTime;
            }
            if( depth_full->base->nPrice < kinfo->data.min_item.price )
            {
				kinfo->data.min_item.price = depth_full->base->nPrice;
				kinfo->data.min_item.date = depth_full->base->nActionDay;
				kinfo->data.min_item.time = depth_full->base->nTime;
				kinfo->data.min_item.seq = depth_full->base->nTime;
            }
        } while (0);

        if( !new_k )
            break;
        last_minute = minute;
        header.minCnt++;            
        kinfo = (DiaKlineInfo*) kinfo_buffer.Extend( sizeof(DiaKlineInfo) );
        if( !kinfo )
            return 0;

        kinfo->uuid.day = depth_full->base->nActionDay;
        kinfo->uuid.time = minute;
        
        kinfo->day_time.day = depth_full->base->nTradeDay;
        kinfo->day_time.time = depth_full->base->nTime;

        kinfo->data.open_item.price = depth_full->base->nPrice;
        kinfo->data.open_item.date = depth_full->base->nActionDay;
        kinfo->data.open_item.time = depth_full->base->nTime;
        kinfo->data.open_item.seq = depth_full->base->nTime;

        kinfo->data.max_item = kinfo->data.open_item;
        kinfo->data.min_item = kinfo->data.open_item;
    }while(0);

    kinfo->data.close_item.price = depth_full->base->nPrice;
    kinfo->data.close_item.date = depth_full->base->nActionDay;
    kinfo->data.close_item.time = depth_full->base->nTime;
    kinfo->data.close_item.seq = depth_full->base->nTime;

    kinfo->data.nVolume = depth_full->base->iVolume;		//总成交量
    kinfo->data.nTurnover = depth_full->base->iTurnover;		//总成交额
    kinfo->data.OpenInterest = depth_full->base->OpenInterest;	//持仓量

    return 0;
}

int E15_DepthZipBlockApi::OnTick(const E15_String * s,E15_QIF_Instrument * ins_obj) //s为包含了合约名称(InstrumentID_MaxLength)的原始tick数据
{
    MarketDepthFull depth;
    const char * id = Buffer2Depth(s,&depth);
    return OnTick(id,&depth,ins_obj);
}

int E15_DepthZipBlockApi::CheckFinish(const E15_StockDataUUID * day_time,E15_QIF_Instrument * ins_obj )
{
    if( header.depthCnt < 1)
        return 0;    
    if( !doCheckFinish(day_time,ins_obj))
        return 0;

    rebuild = 1;
    zip.zip_end();
    zip_store_header * pheader = (zip_store_header*)zip_buffer.c_str();
    *pheader = header;

    kzip_buffer.Memcpy(zip_buffer.c_str(), sizeof(zip_store_header)+ header.insLen);

    zip.zip_start(&kzip_buffer);
    zip.zip(kinfo_buffer.c_str(),kinfo_buffer.Length());
    zip.zip_end();

    block.depth_cnt = header.depthCnt;

    header.depthCnt = 0;

    return 1;
}
int E15_DepthZipBlockApi::doCheckFinish(const E15_StockDataUUID * day_time,E15_QIF_Instrument * ins_obj )
{
    if( !day_time )
        return 1;
    //非同1小时，结束
    //同1分钟，未结束
    //非同1分钟，如果当前压缩缓冲区大于7K+128,结束
    if( m_minute.uuid == 0 )
        return 0;
    unsigned int minute = E15_StockZipHelper::CalcDepthMinuteTime(day_time->time,ins_obj);
    if( minute == last_minute )
        return 0;

    if( m_minute.day != day_time->day )
        return 1;
    unsigned int hour = minute /10000;
    if( hour != (m_minute.time/10000))
        return 1;

    if( header.depthCnt > 800 )
        return 1;
    if( zip_buffer.Length() > (1024*7 + 128) )
        return 1;
        
    return 0;
}


DepthMinZipApi::DepthMinZipApi()
{

}

DepthMinZipApi::~DepthMinZipApi()
{
    
}

int DepthMinZipApi::doCheckFinish(const E15_StockDataUUID * dt,E15_QIF_Instrument * ins_obj)
{
    if( !dt )
        return 1;    
    do
    {
        if( info->minute->day != dt->day )
            break;
        unsigned int minute = E15_StockZipHelper::CalcDepthMinuteTime(dt->time,ins_obj);
        if( info->minute->time != minute )
            break;
        return 0;
    } while (0);
    
    return 1;
}


E15_DepthZipApi * E15_StockZipHelper::CreateDepthZipApi_Minute() //以分钟为单位压缩存储
{
    return new DepthMinZipApi;
}

E15_DepthZipApi * E15_StockZipHelper::CreateDepthZipApi_8K() //为了最高限度压缩存储,以8K字节为单位来存储
{
    return new E15_DepthZipBlockApi;
}

int E15_StockZipHelper::ZipDepthMinuteCnt(const char * data,int len)
{
    if( len < 0 )
        return 0;
    if( data[0] > 10 )
        return 1;
    zip_store_header * ph = (zip_store_header*)data;
    return ph->minCnt;
}

//老格式
int UnzipDepthOld(E15_Zip * zip,void * cbdata,on_unzip_depth call_func,const char * data,int len,E15_String * buffer)
{
    if( len < 5 )
         return 0;
    int cnt = 0;
    const char * ins = data;
    data += InstrumentID_MaxLength;
    E15_f_ReadVal(data,cnt);
    if( cnt < 1 )
        return 0;
 
    MarketDepthFull depth;
    E15_String unzip_buffer;
    MarketDepthMinuteInfo minute;
    minute.minute = 0;
    minute.reserve = 0;
    depth.minute = &minute;

    if( !buffer )
        buffer = &unzip_buffer;
    else
        buffer->Reset();

    zip->unzip_start(buffer);
    zip->unzip(data,len - InstrumentID_MaxLength - sizeof(cnt));
    zip->unzip_end();

    long unzip_len = buffer->Length();
    if( unzip_len < (sizeof(MarketDepthFix) + cnt * sizeof(MarketDepthBase2)) )
        return 0;//有问题

    const char * ptr = buffer->c_str();
    MarketDepthFix * fix = (MarketDepthFix *)ptr;
    MarketDepthBase2 *  base = (MarketDepthBase2 *)(ptr + sizeof(MarketDepthFix) );
    MarketBidAsk *  bid_ask = (MarketBidAsk *)(ptr + sizeof(MarketDepthFix) + cnt * sizeof(MarketDepthBase2)  ) ;
    int bid_ask_cnt = (unzip_len - (sizeof(MarketDepthFix) + cnt * sizeof(MarketDepthBase2))) / (cnt * sizeof(MarketBidAsk));

    depth.fix = fix;
    depth.bid_ask_cnt = bid_ask_cnt;
    depth.bid_ask = 0;
    //(MarketDepthMinuteInfo *)(ptr + sizeof(MarketDepthFix) + cnt * sizeof(MarketDepthBase2)  ) ;


    for( int i= 0; i< cnt; i++ )
    {
        depth.base = base;
        if( bid_ask_cnt > 0 )
            depth.bid_ask = bid_ask+ bid_ask_cnt*i;
        unsigned int sec = base->nTime / 1000;
        minute.minute = sec - sec % 100;
        call_func(ins,&depth,cbdata);

        base++;
    }
    return cnt;
}


int E15_StockZipHelper::UnzipDepth(E15_Zip * zip,void * cbdata,on_unzip_depth call_func,const char * data,int len,E15_String * buffer)
{
    if( data[0] > 10 )
    {
        return UnzipDepthOld(zip,cbdata,call_func,data,len,buffer);
    }
    E15_String unzip_buffer;
    if( !buffer )
        buffer = &unzip_buffer;
    else
        buffer->Reset();
    
    zip_store_header * ph = (zip_store_header*)data;
    int unzip_len = do_UnzipDepth_data(zip, buffer,data,len);
    const char * ins = data + sizeof(zip_store_header);

    MarketDepthMinuteInfo minute;
    MarketDepthFull depth;
    depth.bid_ask = 0;
    depth.bid_ask_cnt = ph->bid_ask_cnt;
    depth.minute = &minute;
    minute.reserve = 0;

    const char * ptr = buffer->c_str();
    depth.fix = (MarketDepthFix*)ptr;
    ptr += sizeof(MarketDepthFix);
    
    while(unzip_len >= sizeof(MarketDepthBase2) )
    {
        depth.base = (MarketDepthBase2*)ptr;
        if( ph->bid_ask_cnt > 0 )
        {
            depth.bid_ask = (MarketBidAsk*)(ptr + sizeof(MarketDepthBase2));
        }

        unsigned int sec = depth.base->nTime / 1000;
        minute.minute = sec - sec % 100;
        unzip_len -= (sizeof(MarketDepthBase2) + depth.bid_ask_cnt * sizeof(MarketBidAsk));
        ptr += (sizeof(MarketDepthBase2) + depth.bid_ask_cnt * sizeof(MarketBidAsk) );
        call_func(ins,&depth,cbdata);
    }
    return ph->depthCnt;
}

int UnzipDepthLastOld(E15_Zip * zip,MarketDepthFull * depth,const char * data,int len,E15_String * buffer)
{
    if( len < 5 )
         return 0;
    int cnt = 0;
    const char * ins = data;
    data += InstrumentID_MaxLength;
    E15_f_ReadVal(data,cnt);
    if( cnt < 1 )
        return 0;
 
    zip->unzip_start(buffer);
    zip->unzip(data,len - InstrumentID_MaxLength - sizeof(cnt));
    zip->unzip_end();

    long unzip_len = buffer->Length();
    if( unzip_len < (sizeof(MarketDepthFix) + cnt * sizeof(MarketDepthBase2)) )
        return 0;//有问题

    const char * ptr = buffer->c_str();
    MarketDepthFix * fix = (MarketDepthFix *)ptr;
    MarketDepthBase2 *  base = (MarketDepthBase2 *)(ptr + sizeof(MarketDepthFix) );
    MarketBidAsk *  bid_ask = (MarketBidAsk *)(ptr + sizeof(MarketDepthFix) + cnt * sizeof(MarketDepthBase2)  ) ;
    int bid_ask_cnt = (unzip_len - (sizeof(MarketDepthFix) + cnt * sizeof(MarketDepthBase2))) / (cnt * sizeof(MarketBidAsk));

    depth->fix = fix;
    depth->bid_ask_cnt = bid_ask_cnt;
    depth->base = &base[cnt -1];
    depth->bid_ask = 0;
    if( depth->bid_ask_cnt > 0 )
    {
        depth->bid_ask = bid_ask+ bid_ask_cnt*(cnt -1);
    }
    
    return cnt;
}


int E15_StockZipHelper::UnzipDepthLast(E15_Zip * zip,MarketDepthFull * depth,const char * data,int len,E15_String * unzip_buffer)
{
    if( data[0] > 10 )
    {
        return UnzipDepthLastOld(zip,depth,data,len,unzip_buffer);
    }

    zip_store_header * ph = (zip_store_header*)data;
    int unzip_len = do_UnzipDepth_data(zip, unzip_buffer,data,len);
    const char * ins = data + sizeof(zip_store_header);

    depth->bid_ask = 0;
    depth->bid_ask_cnt = ph->bid_ask_cnt;

    int depth_len = sizeof(MarketDepthBase2) ;
    if( ph->bid_ask_cnt > 0)
        depth_len += ph->bid_ask_cnt * sizeof(MarketBidAsk);

    if( unzip_len < depth_len  )
        return 0;
    const char * ptr = unzip_buffer->c_str();
    depth->fix = (MarketDepthFix*)ptr;

    ptr = unzip_buffer->tail(depth_len);
    depth->base = (MarketDepthBase2*)ptr;
    
    if( ph->bid_ask_cnt > 0 )
    {
        depth->bid_ask = (MarketBidAsk*)(ptr + sizeof(MarketDepthBase2));
    }
    return ph->depthCnt;
}

int E15_StockZipHelper::UnzipKinfo(E15_Zip * zip,void * cbdata,on_unzip_kinfo call_func,const char * data,int len)
{
    zip_store_header * ph = (zip_store_header*)data;
    E15_String unzip_buffer;
    zip->Method("zstd");
    zip->unzip_start(&unzip_buffer);
    zip->unzip(data + sizeof(zip_store_header) + ph->insLen,len - (sizeof(zip_store_header) + ph->insLen));
    zip->unzip_end();

    const char * ins = data + sizeof(zip_store_header);
    const char * ptr = unzip_buffer.c_str();
    int unzip_len = unzip_buffer.Length() ;

    if( unzip_len != (ph->minCnt*sizeof(DiaKlineInfo)) )
        return 0;

    DiaKlineInfo * ki;
    
    while(unzip_len >= sizeof(DiaKlineInfo) )
    {
        ki = (DiaKlineInfo*)ptr;
        unzip_len -= sizeof(DiaKlineInfo) ;
        ptr += sizeof(DiaKlineInfo);
        call_func(ins,ki,cbdata);
    }
    return ph->minCnt;
}



int E15_StockZipHelper::UnzipDepth(void * cbdata,on_unzip_depth call_func,const char * data,int len,E15_String * buffer)
{
    E15_Zip zip;
    zip.Method(2);
    return UnzipDepth(&zip,cbdata,call_func,data,len,buffer);
}

int E15_StockZipHelper::UnzipDepthLast(MarketDepthFull * depth,const char * data,int len,E15_String * buffer)
{
    E15_Zip zip;
    zip.Method(2);
    return UnzipDepthLast(&zip,depth,data,len,buffer);
}

int E15_StockZipHelper::UnzipKinfo(void * cbdata,on_unzip_kinfo call_func,const char * data,int len)
{
    E15_Zip zip;
    zip.Method(2);
    return UnzipKinfo(&zip,cbdata,call_func,data,len);
}

int E15_StockZipHelper::CalcDepthMinuteTime(unsigned int nTime,E15_QIF_Instrument * ins_obj)
{
    if( ins_obj )
    {
        return ins_obj->product->Minute(nTime)*1000;
    }
    unsigned int ms = Normalization_Time(nTime,0);

    //特殊时间的行情归属到特定的分钟
    unsigned int minute = (ms -  (ms % 100000));
    return minute;
}
