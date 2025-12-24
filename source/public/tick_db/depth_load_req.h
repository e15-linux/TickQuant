#ifndef __Depth_Loader_Req_H
#define __Depth_Loader_Req_H

#include "E15_queue.h"
#include "dia_base.h"

class DepthLoaderCache : public E15_QueueItem
{
public:
	E15_Queue * data;
	int ret;	//加载到的数据数量

public:
	DepthLoaderCache();
	~DepthLoaderCache();
};

class DepthLoaderParam : public E15_Object
{
public:
	E15_QIF_Instrument * ins;//需要加载的合约信息
	E15_StockDataUUID uuid; //加载的起始id;
	unsigned int day_finish; //最后一天

	E15_Queue * cache_ok;//双缓冲，2个DepthLoaderCache对象
	E15_Queue * cache_free;

	DepthLoaderCache * current;
	int is_loading;
	
	void * owner;

	DepthLoaderParam();
	virtual ~DepthLoaderParam();
	//当前交易日
	unsigned int tradingDay;
	//当前参考交易量
	long long iVolume;
	int report_msg_id;
};

//
typedef void (*fDepthLoaderReport)(DepthLoaderParam *loader,void * obj);

#endif