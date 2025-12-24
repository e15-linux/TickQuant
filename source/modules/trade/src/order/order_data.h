#ifndef __Order_Data_H
#define __Order_Data_H

#include "E15_trade_api.h"
class Trader_OrderItem;

class E15_OrderDataObj : public E15_TIF_OrderData
{
public:
	E15_OrderDataObj();
	virtual ~E15_OrderDataObj();

public:
	virtual const char * SetRawDataBuffer(const char * data,int len);
	virtual E15_String * Msg() ;
	virtual E15_String * UserData() ;
	virtual E15_String * ExchangeID();
	virtual E15_String * OrderSysID() ;
	virtual E15_String * OrderRefS() ;

	virtual const char * SetInstrument(const char * id);

public:
	Trader_OrderItem * item;

private:
	E15_String msg;
	E15_String data;
	E15_String sys_id;
	E15_String ref;
	E15_String ins;
	E15_String raw;
	E15_String exchange;
};


#endif
