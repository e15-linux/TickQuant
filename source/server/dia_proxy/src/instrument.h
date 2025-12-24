#ifndef __Instrument_H
#define __Instrument_H

#include "E15_map.h"
#include "E15_string.h"
#include "E15_queue.h"
#include "stock_data.h"
#include "E15_server.h"

class InstrumentInfo
{
public:
	E15_String      id;
	E15_String      name;
	E15_ContractInfo	*info;		//合约信息
	E15_Intmap 			*m_subscribe_hash; //订阅者列表

	E15_Id				 	m_diagram;

public:
	InstrumentInfo();
	virtual ~InstrumentInfo();
};

void del_instrument(void * obj);

#endif
