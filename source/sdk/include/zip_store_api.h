#ifndef __Zip_Store_Api_H
#define __Zip_Store_Api_H

#include "dia_base.h"
#include "E15_queue.h"

#ifdef E15_Stock_zip_store_export
        #ifndef E15_Stock_zip_store_API
                #ifdef WIN32
                        #define E15_Stock_zip_store_API __declspec(dllexport)
                #else
                        #define E15_Stock_zip_store_API __attribute__((visibility("default")))
                #endif
        #endif
#else
        #ifndef E15_Stock_zip_store_API
                #ifdef WIN32
                        #define E15_Stock_zip_store_API __declspec(dllimport)
                #else
                        #define E15_Stock_zip_store_API
                #endif
        #endif
#endif

typedef E15_StockDataUUID * (*E15_PeriodCalc)(const E15_StockDataUUID * uuid,E15_StockDataUUID * period);

class E15_Stock_zip_store_API E15_DepthZipBlock : public E15_QueueItem
{
public:
	union 
	{
		E15_StockDataUUID uid;	//对应的时间/序号
		E15_StockDataUUID minute;	//对应的时间/序号
	};

	short item_cnt; //包含的基本元素个数（n tick/ n kline）
	short min_cnt;
	E15_String depth;
	E15_String kinfo;
	E15_Queue * unzip_items;

public:
	E15_DepthZipBlock()
	{
		unzip_items = 0;
	}
	~E15_DepthZipBlock()
	{
		delete unzip_items;
	}
};

struct E15_DepthZipBlockInfo
{
	const E15_StockDataUUID *minute;//开始的分钟
	const E15_String * zip_data; //包含了合约名称()的压缩数据
	const E15_String * kinfo_data; //包含了合约名称()的压缩数据
	unsigned short   minute_cnt;	//分钟数
	unsigned short   depth_cnt;		//总tick数
};

typedef int (*on_unzip_depth)(const char *ins_id,MarketDepthFull * depth,void * cbdata);
typedef int (*on_unzip_kinfo)(const char *ins_id,const DiaKlineInfo * kinfo,void * cbdata);

class E15_Stock_zip_store_API E15_DepthZipApi : public E15_QueueItem
{
public:
	virtual int CheckFinish(const E15_StockDataUUID * day_time,E15_QIF_Instrument * ins_obj = 0) = 0 ;//
	virtual int OnTick(const char * ins,const MarketDepthFull * depth,E15_QIF_Instrument * ins_obj = 0) = 0;
    virtual int OnTick(const E15_String * s,E15_QIF_Instrument * ins_obj = 0) = 0; //s为包含了合约名称()的原始tick数据

	const E15_DepthZipBlockInfo * info;

public:
	E15_DepthZipApi(){info = 0;};
	virtual ~E15_DepthZipApi(){};
};

typedef int (*on_unzip_dia)(const char *ins_id,const DiaDataBase * kbase,const DiaKline * kinfo,void * cb);

struct E15_KlineZipBlockInfo
{
	const E15_StockDataUUID *dt;//开始的时间戳
	const E15_String * zip_data; //包含了合约名称()的压缩数据
	const E15_String * kinfo_data; //包含了合约名称()的压缩数据
	unsigned short   dia_cnt;		//dia数量
};

class E15_Stock_zip_store_API E15_KlineZipApi : public E15_QueueItem
{
public:
	virtual int CheckFinish(const E15_StockDataUUID * day_time,E15_QIF_Instrument * ins_obj = 0) = 0 ;//
	virtual int OnDia(const char * ins,const char * data,int len,int mode) = 0;
    virtual int OnDia(const E15_String * s) = 0; //s为包含了合约名称()的原始tick数据
	//方便存储和传输
	const E15_KlineZipBlockInfo * info;

public:
	E15_KlineZipApi(){info = 0;};
	virtual ~E15_KlineZipApi(){};
};


class E15_Zip ;

class E15_Stock_zip_store_API E15_StockZipHelper
{
public:
	static E15_StockDataUUID * E15_PeriodMinute(const E15_StockDataUUID * uuid,E15_StockDataUUID * period);
	static E15_StockDataUUID * E15_PeriodHour(const E15_StockDataUUID * uuid,E15_StockDataUUID * period);
	static E15_StockDataUUID * E15_PeriodDay(const E15_StockDataUUID * uuid,E15_StockDataUUID * period);

	static E15_KlineZipApi * CreateKlineZipApi(E15_PeriodCalc period_func);

	static E15_DepthZipApi * CreateDepthZipApi_Minute() ;//以分钟为单位压缩存储
	static E15_DepthZipApi * CreateDepthZipApi_8K() ;//为了最高限度压缩存储,以8K字节为单位来存储

	static int UnzipDepthLast(MarketDepthFull * depth,const char * data,int len,E15_String * buffer);
	static int UnzipDepth(void * cbdata,on_unzip_depth call_func,const char * data,int len,E15_String * buffer = 0);
	static int UnzipKinfo(void * cbdata,on_unzip_kinfo call_func,const char * kinfo_data,int kinfo_len);
	static int UnzipDia(void * cbdata,on_unzip_dia call_func,const char * data,int len);

	static int UnzipDepthLast(E15_Zip * zip,MarketDepthFull * depth,const char * data,int len,E15_String * buffer);
	static int UnzipDepth(E15_Zip * zip,void * cbdata,on_unzip_depth call_func,const char * data,int len,E15_String * buffer = 0);
	static int UnzipKinfo(E15_Zip * zip,void * cbdata,on_unzip_kinfo call_func,const char * kinfo_data,int kinfo_len);
	static int UnzipDia(E15_Zip * zip,void * cbdata,on_unzip_dia call_func,const char * data,int len);	

	static int ZipDepthMinuteCnt(const char * data,int len);

	static int CalcDepthMinuteTime(unsigned int nTime,E15_QIF_Instrument * ins_obj = 0);
};

#endif
