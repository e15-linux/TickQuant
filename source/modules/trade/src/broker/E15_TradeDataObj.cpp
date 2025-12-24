#include "E15_TradeDataObj.h"


TradeDataObj::TradeDataObj()
{
	ins = instrument.c_str();
	price = 0;
	amplification = 1;

	volume = 0;
	open_close = 0; // 0平仓，1开仓，
	close_today = 0; //平今标志
	direct = 0;
	is_query = 0; //是否查询的历史持仓交易信息
	day = 0;
	TradingTime = 0;
	nTradeID = 0;
	FrontID = 0;
	SessionID = 0;
	OrderRef = 0;
}

TradeDataObj::~TradeDataObj()
{

}

const char * TradeDataObj::SetRawData(const char * data,int len)
{
	raw.Memcpy(data, len);
	return raw.c_str();
}

E15_String * TradeDataObj::Msg()
{
	return &msg;
}

E15_String * TradeDataObj::UserData()
{
	return &user;
}

E15_String * TradeDataObj::OrderSysID()
{
	return &sys_id;
}


E15_String * TradeDataObj::TradeID()
{
	return &trade_id;
}


E15_String * TradeDataObj::OrderRefS()
{
	return &ref;
}


E15_String * TradeDataObj::ExchangeID()
{
	return &exchange_id;
}


const char * TradeDataObj::SetInstrument(const char * id)
{
	instrument.Strcpy(id);
	ins = instrument.c_str();
	return ins;
}

