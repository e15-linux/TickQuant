#ifndef __Data_History_H
#define __Data_History_H

#include "E15_map.h"
#include "E15_queue.h"
#include "E15_string_array.h"
#include "E15_zip.h"

#include "DiaTypeMap.h"

#include "stock_history.h"

#include "dia_base.h"

class DiaDepthHandler;
class DiagramDataTriger;

struct HistoryCallbackParam
{
	E15_DiaBundle * bundle;
	DiaOnHistoryData * h;
	DiaType * data_type;
	DiaType * tag_type;
	E15_QueueItem * qi;
	E15_Queue * q;
	long index;
	DiaKlineData k;
	E15_String ext;

	E15_String zip_buffer;
	E15_Zip    zip;


};

class HistoryDiaCache : public E15_QueueItem
{
public:
	E15_String data;
	int zip_flag;
	int item_cnt;
	virtual ~HistoryDiaCache(){};
};

class DiaInstrumentObjs;
//当有新的数据产生时，写入数据库，同时发送给订阅者
class DiagramDataHistory : public  DiaHistory
{
public:

	virtual void LoadDepth(DiaOnHistoryData * h,E15_DiaBundle * bundle,E15_StockDataUUID a);
	virtual void LoadBar(DiaOnHistoryData * h,E15_DiaBundle * bundle,DiaType * dt,long cnt);
	int m_index;
	DiaTypeMap * m_cache; // 加载历史数据的缓存，避免重复加载

public:
	DiagramDataHistory(int idx);
	virtual ~DiagramDataHistory();
};

#endif
