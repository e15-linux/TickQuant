#ifndef __User_Api_Msg_H
#define __User_Api_Msg_H

#include "E15_object.h"
#include "E15_string_array.h"
#include "E15_value.h"

class E15_QIF_Instrument;

class E15_TradeUser;
class UserApiEvent : public E15_Object
{
public:
	E15_TradeUser * user;
	E15_Id id; //操作对象的ID(撤单时可用)
	E15_QIF_Instrument * ins;
	//开仓用参数
	long long order_price;	//开仓价，
	int direct;	//开仓方向
	int volume;	//交易量
	int mode;	//挂单 or 不成即撤
	//其他参数
	union
	{
		E15_Object * obj;
		E15_String * s;
		E15_StringArray * sa;
		E15_Value *vt;
	};

public:
	UserApiEvent();
	virtual ~UserApiEvent();
};

#endif
