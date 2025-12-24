#ifndef __E15_OrderDataObj_H
#define __E15_OrderDataObj_H

#include "E15_trade_api.h"

class OrderDataObj : public E15_TIF_OrderData
{
public:
	OrderDataObj();
	virtual ~OrderDataObj();

	virtual const char * SetRawDataBuffer(const char * data,int len);
	virtual E15_String * Msg();
	virtual E15_String * UserData();
	virtual E15_String * ExchangeID();
	virtual E15_String * OrderSysID();
	virtual E15_String * OrderRefS();
	virtual const char * SetInstrument(const char * id);

private:
	E15_String raw;
	E15_String msg;
	E15_String user;
	E15_String exchange;
	E15_String sys_id;
	E15_String ref;
	E15_String instrument;

};


#endif
