#ifndef __Kline_Loader_Req_H
#define __Kline_Loader_Req_H

#include "E15_queue.h"
#include "dia_base.h"

class KlineLoaderCache : public E15_QueueItem
{
public:
	E15_Queue * data;
	int ret;	//加载到的数据数量

public:
	KlineLoaderCache();
	~KlineLoaderCache();
};

class KlineLoaderParam : public E15_Object
{
public:
	E15_QIF_Instrument * ins;//需要加载的合约信息
	E15_StockDataUUID uuid; //加载的起始id;
	unsigned int day_finish; //最后一天

	E15_Queue * cache_ok;//双缓冲，2个KlineLoaderCache对象
	E15_Queue * cache_free;

	KlineLoaderCache * current;
	int is_loading;
	E15_KlineZipCache * min_cache; //需要缓存的数据

	void * owner;

	KlineLoaderParam();
	virtual ~KlineLoaderParam();
};

//
typedef void (*fKlineLoaderReport)(KlineLoaderParam *loader,void * obj);

#endif