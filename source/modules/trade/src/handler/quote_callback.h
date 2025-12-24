#ifndef __Quote_Callback_H
#define __Quote_Callback_H

#include "E15_dispatch.h"

#include "E15_trade_api.h"

class InstrumentCallbackHelper;
class QuoteTradeCallback;

class QuoteCallbackHelper : public E15_QuoteCallback
{
public:
	QuoteCallbackHelper(E15_Dispatch * dispatch,E15_Id * id,E15_Queue * cache);
	virtual ~QuoteCallbackHelper();

public:
	//合约是否忽略
	virtual void OnConnected();
	virtual void OnDisConnected();

	virtual void OnLogin(unsigned int trading_day,	unsigned int server_time);
	virtual void OnLogout() ;
	virtual void OnLoginFailed(int is_pwd_error) ;

	virtual E15_QIF_DepthData * CreateDepthData(const char * ins) ;
	virtual void OnDepthData(E15_QIF_DepthData * depth,int settlement = 0) ;
	virtual void OnDepthData(E15_Queue * ) ;
	virtual void Disable(int disable_flag);
public:

	E15_Queue * m_cache; //行情对象缓存，减少内存操作

private:
	E15_Dispatch * dispatch;
	E15_Id sender;
	E15_Id userid;

	int disable;
};

#endif
