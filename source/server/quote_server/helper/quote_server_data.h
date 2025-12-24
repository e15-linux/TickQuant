#ifndef __Quote_Server_Data_H
#define __Quote_Server_Data_H

#include "E15_queue.h"
#include "E15_map.h"
#include "E15_thread.h"
#include "stock_data.h"

#include "E15_service.h"

#include "instrument_mgr.h"

class QuoteSubscriberUser : public E15_QueueItem
{
public:
	E15_Id  id;			//用户网络id
	E15_Strmap * map;	//用户个性订阅

	int all_flag;
	QuoteSubscriberUser();
	virtual ~QuoteSubscriberUser();
};

class SpeedRef : public E15_QueueItem
{
public:
	E15_QIF_Instrument * ins;
};

class SpeedItem : public E15_QueueItem
{
public:
	long long open;
	long long close;
	E15_StockDataUUID dt;
};

class InstrumentQuoteInfo
{
public:
	E15_Intmap * map;	//订阅者网络id 的 Hash表;
	//其他数据也在这里存储
	E15_Queue * m_speed_cache;
	SpeedItem * a;
	SpeedItem * b;
	long long diff;
	double    speed;
	long volume;

	void * store_obj;
	void * store_obj_bak;
	InstrumentQuoteInfo();
	virtual ~InstrumentQuoteInfo();
};

void Del_InstrumentQuoteInfo(void *);

class InstrumentInitEvt : public E15_Object
{
public:
	const E15_QIF_Instrument * trade_ins;
	E15_Event * e;
	const E15_QIF_DepthData * depth;
	E15_QIF_Instrument * ins;

public:
	InstrumentInitEvt();
	virtual ~InstrumentInitEvt();
};

class DepthEvt : public E15_Object
{
public:
	E15_QIF_Instrument * ins;
	E15_String * depth;

public:
	DepthEvt();
	virtual ~DepthEvt();
};

class E15_HttpEmbed;

struct Depth_Notify_Params
{
	E15_Service * server;
	E15_String * data;
	E15_ServiceCmd cmd;
	E15_HttpEmbed * http;
};


#endif
