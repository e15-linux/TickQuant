#include <string.h>

#include "quote_callback.h"
#include "broker_msg.h"
#include "instrument_mgr.h"

QuoteCallbackHelper::QuoteCallbackHelper(E15_Dispatch * dp,E15_Id * id,E15_Queue * cache)
{
	m_cache = cache;

	sender.h = E15_Broker_Msg_Category_Quote;
	sender.l = 0;
	userid.id = id->id;

	dispatch = dp;

	disable = 0;
}

QuoteCallbackHelper::~QuoteCallbackHelper()
{
}


void QuoteCallbackHelper::OnConnected()
{
	dispatch->Push(&sender, &userid, E15_Broker_Quote_Msg_Connected, 0, 0, 0);
}

void QuoteCallbackHelper::OnDisConnected()
{
	dispatch->Push(&sender, &userid, E15_Broker_Quote_Msg_DisConnected, 0, 0, 0);
}

void QuoteCallbackHelper::OnLogin(unsigned int trading_day,	unsigned int server_time)
{
	E15_String * s = new E15_String;
	s->Write(trading_day);
	s->Write(server_time);

	dispatch->Push(&sender, &userid, E15_Broker_Quote_Msg_LoginOk, trading_day, s);
}

void QuoteCallbackHelper::OnLogout()
{
	dispatch->Push(&sender, &userid, E15_Broker_Quote_Msg_Logout, 0, 0, 0);
}

void QuoteCallbackHelper::OnLoginFailed(int is_pwd_error)
{
	dispatch->Push(&sender, &userid, E15_Broker_Quote_Msg_LoginFailed, is_pwd_error, 0, 0);
}

E15_QIF_DepthData * QuoteCallbackHelper::CreateDepthData(const char * ins)
{
	if( disable )
		return 0;

	E15_QIF_DepthData * ret = (E15_QIF_DepthData *)m_cache->RemoveHead(0);
	if( !ret )
		ret = Create_E15_QIF_DepthData(ins);
	else
	{
		ret->SetIns(ins);
	}
	return ret;
}

void QuoteCallbackHelper::OnDepthData(E15_QIF_DepthData * depth ,int settltment )
{
	dispatch->Push(&sender, &userid, E15_Broker_Quote_Msg_Depth, settltment, depth);
}

void QuoteCallbackHelper::OnDepthData(E15_Queue * list)
{
	dispatch->Push(&sender, &userid, E15_Broker_Quote_Msg_DepthArray, 0, list);
}

void QuoteCallbackHelper::Disable(int flag)
{
	disable = flag;
}
