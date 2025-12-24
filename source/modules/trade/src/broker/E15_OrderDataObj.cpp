#include "E15_OrderDataObj.h"

OrderDataObj::OrderDataObj()
{
	ins = instrument.c_str();
	status = 0;
	price = 0;
	amplification = 0;

	FrontID = 0;
	SessionID = 0;
	OrderRef = 0;

	VolumeTotalOriginal = 0;
	VolumeTraded = 0;
	submit_status = 0;
	flags = 0;

	order_day = 0;
	order_time = 0;
}

OrderDataObj::~OrderDataObj()
{

}

const char * OrderDataObj::SetRawDataBuffer(const char * data,int len)
{
	raw.Memcpy(data, len);
	return raw.c_str();
}

E15_String * OrderDataObj::Msg()
{
	return &msg;
}

E15_String * OrderDataObj::UserData()
{
	return &user;
}

E15_String * OrderDataObj::ExchangeID()
{
	return &exchange;
}

E15_String * OrderDataObj::OrderSysID()
{
	return &sys_id;
}

E15_String * OrderDataObj::OrderRefS()
{
	return &ref;
}

const char * OrderDataObj::SetInstrument(const char * id)
{
	instrument.Strcpy(id);
	ins = instrument.c_str();
	return ins;
}
