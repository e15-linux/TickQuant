#ifndef __Instrument_H
#define __Instrument_H

#include "E15_map.h"
#include "E15_string.h"
#include "E15_queue.h"
#include "stock_data.h"
#include "E15_server.h"
#include "data_mgr.h"

class E15_StockMsgCacheItem : public E15_QueueItem
{
public:
	E15_ServerCmd cmd;
	E15_String * json;

	E15_StockMsgCacheItem();
	virtual ~E15_StockMsgCacheItem();
};

class InstrumentInfo
{
public:
	E15_String      id;
	E15_String      name;
	E15_ContractInfo	*info;		//合约信息
	E15_Intmap 			*m_subscribe_hash; //订阅者列表

	E15_Id				 	m_diagram;
	E15_Value  m_vt;

	//缓存数据，避免历史记录与实时数据间出现断层
	DiagramDataFactory cache;

public:
	InstrumentInfo();
	virtual ~InstrumentInfo();
};

void del_instrument(void * obj);

#endif
