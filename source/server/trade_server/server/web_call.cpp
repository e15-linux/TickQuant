#include "trade_server.h"
#include "E15_http_embed.h"
#include "callback_obj.h"
#include "stock_modules.h"
#include "trade_limit.h"
#include "stock_msg.h"

#include "web_call.h"

extern E15_HttpEmbed * g_http ;

void E15_TradeServer::OnOpenWeb(E15_Id * web_id)
{
    E15_TreeItem * ti = web_hash.GetItem2(0,(const char *)&web_id->id,sizeof(web_id->id));
    ti->user_id = web_id->id;
	m_cmd.receiver.id = web_id->id;

    m_cmd.cmd = Stock_Msg_InstrumentList;
	//E15_String * s = new E15_String;
	E15_Value * v = new E15_Value;
	*v = m_ins_json;
	g_http->SelfData(&m_cmd,v);

    E15_TradeUserCallback * user = (E15_TradeUserCallback *)m_modules->users->Head(0);
	if( !user )
		return;

	m_cmd.cmd = Stock_Msg_StrategyList;
	v = new E15_Value;
	E15_Value * si = v->InsertAt(-1);
	*si = user->strategy_info;
	g_http->SelfData(&m_cmd,v);

	//账户信息
	m_cmd.cmd = Trade_Msg_ListUser;
	m_cmd.status = 1;
	v = new E15_Value;
	*v = m_account_json;
	g_http->SelfData(&m_cmd,v);

	v = new E15_Value;
    user->user->data->limit->Printf(m_modules->strategy_id, m_modules->cache, v );
	m_cmd.cmd = Trade_Msg_StrategeGetLimt;
	m_cmd.status = m_modules->strategy_id;
	g_http->SelfData(&m_cmd,v);

	do_notify_web(Trade_Msg_StrategeGetTradeInfo,0,&user->json_cache.task);
	do_notify_web(Trade_Msg_PositionInfo,0,&user->json_cache.position);	
}

void E15_TradeServer::OnCloseWeb(E15_Id * web_id)
{
    web_hash.Remove2(0,(const char *)&web_id->id,sizeof(web_id->id));
}


int web_json_users(E15_TradeUser* user,E15_Value * json)
{
	E15_Value * v = json->InsertAt(-1);

    v->InsertS("id")->SetData(user->data->info->account);
    v->InsertS("name")->SetData(user->data->info->username);
    v->InsertS("status")->SetData(user->data->info->status);

    double money[3];
    money[0] = user->data->info->Equity +  user->data->info->profit - user->data->info->charge + ((double)(user->data->info->PosProfit.settlement ))/user->data->info->magnification;
    money[1] = ((double)(user->data->info->PosProfit.total ))/user->data->info->magnification;
    money[2] = money[0] - (user->data->info->Margin/ 10000000000.0) - user->data->info->FrozenMoney;

    v->InsertS("m0")->SetData(user->data->info->capital);
    v->InsertS("m1")->SetData(money[0]);  
    v->InsertS("m2")->SetData(money[1]);
    v->InsertS("m3")->SetData(money[2]);
    v->InsertS("station")->SetData("----");

	return 0;
}

int web_json_users_cb(E15_TradeUserCallback* cb,E15_Value * json)
{
    web_json_users(cb->user,json);
    return 0;
}

typedef struct WebNotifyInfo
{
    E15_ServiceCmd cmd;
    union
    {
        void * o;
        E15_String * s;
        E15_Value * v;
    };

}WebNotifyInfo;

int web_do_notify_v(E15_TreeItem * obj,WebNotifyInfo * info,int isLast)
{
    info->cmd.receiver.id = obj->user_id;
    E15_Value * v = 0 ;
    if( info->v )
    {
        v = new E15_Value ;
        *v = *info->v;
    }
    g_http->SelfData(&info->cmd,v);
    return 0;
}

int web_do_notify_s(E15_TreeItem * obj,WebNotifyInfo * info,int isLast)
{
    info->cmd.receiver.id = obj->user_id;
    E15_String * s = 0;
    if( info->s )
    {
        s = new E15_String ;
        *s = *info->s;
    }

    g_http->SelfData(&info->cmd,s);
    return 0;
}

void E15_TradeServer::do_notify_web(long msgid,long submsg,E15_Value * v)
{
	WebNotifyInfo wni;
	wni.cmd.cmd = msgid;
    wni.cmd.status = submsg;
	wni.v = v;

	web_hash.Each(0,(int (*)(E15_TreeItem * ,void * ,int ))web_do_notify_v,&wni);
}

void E15_TradeServer::do_notify_web(long msgid,long submsg,E15_String * s)
{
	WebNotifyInfo wni;
	wni.cmd.cmd = msgid;
    wni.cmd.status = submsg;
	wni.s = s;
	web_hash.Each(0,(int (*)(E15_TreeItem * ,void * ,int ))web_do_notify_s,&wni);
}

void E15_TradeServer::do_notify_web(E15_ServiceCmd * cmd,E15_Value * v)
{
	WebNotifyInfo wni;
	wni.cmd = *cmd;
	wni.v = v;

	web_hash.Each(0,(int (*)(E15_TreeItem * ,void * ,int ))web_do_notify_v,&wni);
}

void E15_TradeServer::do_notify_web(E15_ServiceCmd * cmd,E15_String * s)
{
	WebNotifyInfo wni;
	wni.cmd = *cmd;
	wni.s = s;

	web_hash.Each(0,(int (*)(E15_TreeItem * ,void * ,int ))web_do_notify_s,&wni);
}

void E15_TradeServer::OnWebAdmin(E15_ServiceInfo * info,E15_ServiceCmd * cmd,E15_Object *  obj)
{
	switch (cmd->cmd)
	{
	case Trade_Msg_BatchReOrder: //批量重新开仓
		//BatchReOrder(ue,cmd->receiver.l,cmd->status,data->c_str(),data->Length());
		return;
	case Trade_Msg_StrategeCtrlS:
	case Trade_Msg_StrategeCtrlP:
        Admin_StrategeCtrlS(info,cmd,(E15_String *)obj);
        break;
	case Trade_Msg_StrategyPosClose: 	//平策略仓位
		Admin_Close(info,cmd,(E15_String *)obj);
		break;
	case Trade_Msg_StrategyPosReopen:	//补仓操作
		Admin_Reopen(info,cmd,(E15_String *)obj);
		break;
	case Trade_Msg_ClearPosition: //清理仓位
		Admin_ClearPosition(info,cmd,(E15_String *)obj);
		break;
	}
}

int do_clear_position(TS_PositionItem * pos,E15_TradeUser * user);

void E15_TradeServer::Admin_ClearPosition(E15_ServiceInfo * info,E15_ServiceCmd * cmd,E15_String *  json)
{
    if( !json )
        return;
    E15_TradeUserCallback * cb = (E15_TradeUserCallback *)m_modules->users->Head(0);
    if( !cb )
        return;
    E15_Value v;
	v.Json_decode( json->c_str(),json->Length());
    const char * user =  v.BytesS("user",0);
	if( !user )
	{
		cb->plugin->ClosePos(NULL);
		return;
	}
	cb->position->each( (int (*)(E15_Object * ,void *))do_clear_position, cb->user);
}

void E15_TradeServer::Admin_Close(E15_ServiceInfo * info,E15_ServiceCmd * cmd,E15_String *  json)
{
    if( !json )
        return;
    E15_TradeUserCallback * cb = (E15_TradeUserCallback *)m_modules->users->Head(0);
    if( !cb )
        return;
    E15_Value v;
	v.Json_decode( json->c_str(),json->Length());
    const char * user =  v.BytesS("user",0);
	unsigned long req_len = 0;
	const char *req = v.BytesS("req",&req_len);
	if( !req )
		return;

	const char * ins_id = 0;
	TradeUUID2 *uuid = 0;
	int data_len = Decode_InstrumentPreData(req,req_len,&ins_id,(const char **)&uuid);
	if( data_len != sizeof(TradeUUID2))
		return;

	//ins->user_obj->strategy[user->data->info->index]->bundle
	E15_QIF_Instrument * ins = m_modules->cache->PeekInstrument(ins_id);
	if( !ins )
		return;
	cb->plugin->ClosePos(ins->user_obj->strategy[cb->user->data->info->index]->bundle,&cmd->receiver,uuid);
}

void E15_TradeServer::Admin_Reopen(E15_ServiceInfo * info,E15_ServiceCmd * cmd,E15_String *  json)
{
    if( !json )
        return;
    E15_TradeUserCallback * cb = (E15_TradeUserCallback *)m_modules->users->Head(0);
    if( !cb )
        return;
    E15_Value v;
	v.Json_decode( json->c_str(),json->Length());
    const char * user =  v.BytesS("user",0);
	unsigned long req_len = 0;
	const char *req = v.BytesS("req",&req_len);
	if( !req )
		return;

	const char * ins_id = 0;
	TradeUUID2 *uuid = 0;
	int data_len = Decode_InstrumentPreData(req,req_len,&ins_id,(const char **)&uuid);
	if( data_len != sizeof(TradeUUID2))
		return;

	//ins->user_obj->strategy[user->data->info->index]->bundle
	E15_QIF_Instrument * ins = m_modules->cache->PeekInstrument(ins_id);
	if( !ins )
		return;

	//策略重新开
	cb->plugin->ReOrder(ins->user_obj->strategy[cb->user->data->info->index]->bundle,&cmd->receiver,uuid);
}

void E15_TradeServer::Admin_StrategeCtrlS(E15_ServiceInfo * info,E15_ServiceCmd * cmd,E15_String *  json)
{
    if( !json )
        return;
    E15_TradeUserCallback * cb = (E15_TradeUserCallback *)m_modules->users->Head(0);
    if( !cb )
        return;
    E15_Value v;
	v.Json_decode( json->c_str(),json->Length());
    E15_Value * ctrl = v.ValueS("ctrl");
    if( !ctrl )
	{
        return;    
	}

	temp_json.Reset();
    if( cmd->cmd == Trade_Msg_StrategeCtrlS )
    {
		cb->user->data->limit->SetStrategy(m_modules->strategy_id, &v);
		
		cb->user->data->limit->Printf(m_modules->strategy_id, m_modules->cache, &temp_json );

		if( cb->plugin )
        	cb->plugin->CtrlStrategy(&v);
    }
    else // Trade_Msg_StrategeCtrlP
    {
		cb->user->data->limit->SetItem(m_modules->strategy_id, ctrl);
		cb->user->data->limit->Printf(m_modules->strategy_id, m_modules->cache, &temp_json );
		if( cb->plugin )
        	cb->plugin->CtrlProductIns(ctrl);
    }

	//账户级别配置
	do_notify_web(Trade_Msg_StrategeGetLimt,m_modules->strategy_id,&temp_json);
}

void E15_TradeServer::Admin_OnUserChange(E15_ServiceInfo * info,E15_ServiceCmd * cmd,E15_String *  json)
{
	E15_TradeUserCallback * cb = (E15_TradeUserCallback *)m_modules->users->Head(0);
    if( !cb )
	{
        return;
	}
	temp_json.Reset();
    cb->user->data->limit->Printf(cmd->status, m_modules->cache, &temp_json );
	do_notify_web(Trade_Msg_StrategeSetUser,cmd->status,&temp_json);

	E15_Value * v = new E15_Value;
    cb->user->data->limit->Printf(m_modules->strategy_id, m_modules->cache, v );
	m_cmd.cmd = Trade_Msg_StrategeGetLimt;
	g_http->SelfData(&m_cmd,v);

	m_cmd.cmd = Stock_Msg_StrategyList;
	v = new E15_Value;
	E15_Value * si = v->InsertAt(-1);
	*si = cb->strategy_info;
	g_http->SelfData(&m_cmd,v);

}