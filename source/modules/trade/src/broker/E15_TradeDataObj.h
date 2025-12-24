#ifndef __E15_TradeDataObj_H
#define __E15_TradeDataObj_H

#include "E15_trade_api.h"

class TradeDataObj : public E15_TIF_TradeData
{
public:
	TradeDataObj();
	virtual ~TradeDataObj();

	virtual const char * SetRawData(const char * data,int len);
	virtual E15_String * Msg();
	virtual E15_String * UserData();
	virtual E15_String * OrderSysID();
	virtual E15_String * TradeID() ;
	virtual E15_String * OrderRefS();
	virtual E15_String * ExchangeID();
	virtual const char * SetInstrument(const char * id);

private:
	E15_String raw;
	E15_String msg;
	E15_String user;
	E15_String sys_id;
	E15_String ref;
	E15_String instrument;
	E15_String trade_id;
	E15_String exchange_id;

};

#endif
