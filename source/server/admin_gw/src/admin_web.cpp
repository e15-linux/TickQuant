#include <string.h>

#include "E15_stream.h"
#include "E15_debug.h"
#include "stock_msg.h"
#include "admin_server.h"

#include "admin_utils.h"
#include "price_info.h"
#include "position.h"

#include "E15_http_embed.h"

extern E15_HttpEmbed * g_http;

int do_send_pos_to_web(StrategyAdminItem * obj,AppItem * web_ue);
int do_notify_strategy_info(StrategyAdminItem * obj,AppItem * web_ue);

void TradeAdminServer::OnOpenWeb(E15_Id * web_id)
{
	AppItem * ue = GetWeb(web_id);

	cmd.receiver.id = ue->id.id;

	cmd.cmd = Stock_Msg_InstrumentList;
	//E15_String * s = new E15_String;
	E15_Value * v = new E15_Value;
	*v = m_ins_json;
	g_http->SelfData(&cmd,v);

	//策略服务器列表
	if( strategy_server_info_v.Count() > 0 )
	{
		cmd.cmd = Stock_Msg_StrategyList;
		//E15_String * s = new E15_String;
		E15_Value * v = new E15_Value;
		*v = strategy_server_info_v;
		g_http->SelfData(&cmd,v);
	}

	//交易服务器信息
	{
		cmd.cmd = 3;
		cmd.status = 1;
		E15_Value * v = new E15_Value;
		*v = m_trader_info;
		g_http->SelfData(&cmd,v);
	}

	//账户信息
	if( m_account_cache.Length() > 0 )
	{
		cmd.cmd = Trade_Msg_ListUser;
		cmd.status = 1;
		E15_Value * v = new E15_Value;
		*v = m_account_json;
		g_http->SelfData(&cmd,v);
	}

//	m_strategy->each((int (*)(E15_Object * ,void *))do_notify_strategy_info,ue);

	m_strategy->each((int (*)(E15_Object * ,void *))do_send_pos_to_web,ue);
}

void TradeAdminServer::OnCloseWeb(E15_Id * web_id)
{
	AppItem * ue = 0;
	ue = RemoveWeb(web_id);
	delete ue;
}

AppItem * TradeAdminServer::GetWeb(E15_Id * web_id)
{
	AppItem * ue = 0;
	E15_TreeItem * ti = web_hash.GetItem2(0,(const char *)&web_id->id,sizeof(web_id->id));
	if( ti->user_obj  )
	{
		ue = (AppItem*)ti->user_obj;
	}
	else
	{
		ue = new AppItem;
		ti->user_obj = ue;
		ue->id.id = web_id->id;
		ue->is_web = 1;		
		m_ue->PutTail(ue);
	}
	return ue;
}

AppItem * TradeAdminServer::FindWeb(E15_Id * web_id)
{
	AppItem * ue = 0;
	E15_TreeItem * ti = web_hash.PeekItem2(0,(const char *)&web_id->id,sizeof(web_id->id));
	do
	{
		if( !ti )
			break;
		ue = (AppItem*)ti->user_obj;
	} while (0);
	return ue;
}

AppItem * TradeAdminServer::RemoveWeb(E15_Id * web_id)
{
	AppItem * ue = 0;
	E15_TreeItem * ti = web_hash.RemoveNode(0,(const char *)&web_id->id,sizeof(web_id->id));
	do
	{
		if( !ti )
			break;
		ue = (AppItem*)ti->user_obj;
		delete ti;
	} while (0);
	return ue;
}


void TradeAdminServer::do_web_request(E15_ServiceInfo * info,E15_ServiceCmd * cmd,E15_Object * o)
{
	E15_TreeItem * ti = web_hash.PeekItem2(0,(const char *)&cmd->sender,sizeof(cmd->sender));
	if( !ti )
		return;
	if( !ti->user_obj )
		return;
	AppItem * ue = (AppItem*)ti->user_obj;
	do_ue_request( ue, info,cmd, (E15_String *)o);

}