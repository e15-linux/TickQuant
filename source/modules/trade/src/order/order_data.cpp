#include "order_data.h"

E15_OrderDataObj::E15_OrderDataObj()
{
	item = 0;
	callback = 0;
}

E15_OrderDataObj::~E15_OrderDataObj()
{

}


const char * E15_OrderDataObj::SetRawDataBuffer(const char * data,int len)
{
	raw.Memcpy(data, len);
	return raw.c_str();
}

E15_String * E15_OrderDataObj::Msg()
{
	return &msg;
}

E15_String * E15_OrderDataObj::UserData()
{
	return &data;
}

E15_String * E15_OrderDataObj::ExchangeID()
{
	return &exchange;
}

E15_String * E15_OrderDataObj::OrderSysID()
{
	return &sys_id;
}

E15_String * E15_OrderDataObj::OrderRefS()
{
	return &ref;
}

const char * E15_OrderDataObj::SetInstrument(const char * id)
{
	ins.Strcpy(id);
	return ins.c_str();
}
