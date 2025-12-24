#include<string.h>

#include "E15_file.h"
#include "E15_stream.h"
#include "E15_debug.h"
#include "stock_msg.h"
#include "admin_server.h"
#include "admin_utils.h"

#include "notify_timer.h"
#include "E15_quote_api.h"

#include "http_plugin.h"

TradeAdminServer::TradeAdminServer()
{
	// TODO 自动生成的构造函数存根
	strategy_set = Create_E15_TradeLimit();
	m_price.cache = Create_E15_InstrumentCache();

	m_instrument = 0;

	m_trade = new E15_Queue(0,0);
	m_strategy = new E15_Queue(0,0);
	m_ue = new E15_Queue(0,0);

	m_notify_account = new E15_Queue(0,0);
	m_price_ref = new E15_Queue(0,0);

	do
	{
		if( !E15_FileApi::Exist( "../ini/role.ini" ) )
			break;
		E15_Ini ini;
		ini.Read("../ini/role.ini");
		ini.SetSection("role");
		const char * role = ini.GetFirstKey();
		while( role )
		{
			int role_index = 0;
			ini.Read(role,role_index);
			if( role_index != 0 )
			{
				E15_TreeItem * ti = m_station.GetItem(0,role);
				ti->user_int = role_index;
			}
			role = ini.GetNextKey();
		}
	} while (0);

	accont_cache_cnt = 0;

	zip.Method("zstd");

	unzip_method = 0;
	cmd.zipType = 2;

	zip_buff = new E15_String;

	db_module = 0;
	InitDB(this);
}

TradeAdminServer::~TradeAdminServer()
{
	if( m_timer_id.l )
		ClearTimer(&m_timer_id);

	delete m_ue;
	delete m_trade;
	delete m_strategy;

	delete m_price.cache;
	m_price.cache = 0;
	delete strategy_set;
	delete m_notify_account;

	delete m_price_ref;
	delete m_instrument;

	delete zip_buff;

	delete db_module;
}

extern E15_Socket * g_socket ;
extern E15_HttpEmbed * g_http;

void TradeAdminServer::OnStart(E15_ServiceBus * self_info)
{
	if( !g_http )
		return;

	g_http->OnServiceStart(this,self_info);
}


int TradeAdminServer::Start(E15_Socket * sock,const char * inifile)
{
	int ret = E15_Service::Start(sock, inifile);
	SetTimer(0, 0, 1000, &m_timer_id, &cmd, 0,0);

	return ret;
}

void TradeAdminServer::Stop()
{
	db_module->Stop();
	ClearTimer(&m_timer_id);
	m_timer_id.id = 0;
	E15_Service::Stop();
}

struct StrategySetNotify
{
	E15_ServiceCmd * cmd;
	E15_Service * service;
	E15_ServiceInfo * info;
};

int notify_strategy_set_to_trade(E15_TreeItem * obj,StrategySetNotify * p)
{
	StrategyAdminItem * si = (StrategyAdminItem *)obj->user_obj;
	if( !si )
		return 0;
	if( !si->strategy_info )
		return 0;
	p->cmd->status = si->m_strategy_id;
	p->service->Notify(&p->info->base->id,p->cmd,si->strategy_info,1);
	return 0;
}

int TradeAdminServer::OnOpen(E15_ServiceInfo * info,E15_String *& json)
{
	E15_Debug::Log(0,"[%x:%x] (N=%u,name=%s:role=%s) 上线\n", info->base->id.h,info->base->id.l, info->bus->N, info->bus->name, info->bus->role);

	E15_TreeItem * ti = m_station.PeekItem(0,info->bus->role);
	if( !ti )
	{
		return 0;//未授权连接，禁止
	}
	int ret = 1;
	E15_ServiceCmd cmd;
	switch( ti->user_int )
	{
	case AdminItem_Type_Trade :	//交易服务器
		info->user->user_type = RemoteType_Trade;
		OnOpenTrade(info,json);
		cmd.receiver.id = 0;
		cmd.cmd = Trade_Msg_StrategeSetUser;
		StrategySetNotify n;
		n.service = this;
		n.info = info;
		n.cmd = &cmd;
		//unsigned int type,int (*f)(E15_TreeItem * obj,void * param), void * param
		m_station.Each(AdminItem_Type_StrategyId,(int (*)(E15_TreeItem *,void *))notify_strategy_set_to_trade,&n);
		break;
	case AdminItem_Type_Strategy : 		//策略服务器
		strategy_net.id = info->base->id.id;
		info->user->user_type = RemoteType_Strategy;
		OnOpenStrategy(info,json);
		break;
	case AdminItem_Type_Dia		:		//图表服务器
		dia_net.id = info->base->id.id;
		info->user->user_type = RemoteType_Dia;
		cmd.cmd = Stock_Msg_QryDiagramList;
		Request(&info->base->id,&cmd,0,0 );

		cmd.cmd = Stock_Msg_SubscribeAll;
		Request(&info->base->id,&cmd,0,0 );
		break;
	case AdminItem_Type_Quote	:		//实时行情服务器
		quote_net.id = info->base->id.id;
		info->user->user_type = RemoteType_Quote;
		cmd.cmd = Stock_Msg_SubscribeAll;
		Request(&info->base->id,&cmd,0,0);		
		break;
	case AdminItem_Type_History://历史行情服务器
		history_net.id = info->base->id.id;
		info->user->user_type = RemoteType_History;
		cmd.cmd = Stock_Msg_SubscribeAll;
		Request(&info->base->id,&cmd,0,0);		
		break;
	default:
		ret = 0;
		break;
	}

	return ret;
}
int TradeAdminServer::OnClose(E15_ServiceInfo * info)
{
	if(info->user->user_type == RemoteType_Unknown )
		return 0;

	switch( info->user->user_type )
	{
	case RemoteType_Trade:
		E15_Debug::Log(0,"交易服务器 info->bus->name = %s ,info->bus->ip = %s 下线\n",info->bus->name,info->bus->ip);
		E15_Debug::Printf(0,"交易服务器 info->bus->name = %s ,info->bus->ip = %s 下线\n",info->bus->name,info->bus->ip);
		if( !info->user->user_obj )
			return 0;
		{
			TradeAdminItem * trade = (TradeAdminItem*)info->user->user_obj;
			trade->OnOffline();	//用户状态变更为离线
			if( trade->remove_flag )
			{
				m_station.Remove(AdminItem_Type_Trade,info->bus->name);
				delete trade;
				return -1;
			}
			return 1000;
		}
		break;
	case RemoteType_Strategy:
		if( strategy_net.id == info->base->id.id)
			strategy_net.id = 0;
		E15_Debug::Log(0,"策略服务器 info->bus->name = %s ,info->bus->ip = %s 下线\n",info->bus->name,info->bus->ip);
		E15_Debug::Printf(0,"策略服务器 info->bus->name = %s ,info->bus->ip = %s 下线\n",info->bus->name,info->bus->ip);
		if( !info->user->user_obj )
			return -1;
		{
			StrategyAdminItem * strategy = (StrategyAdminItem*)info->user->user_obj;
			if( !strategy->remove_flag )
				return 1000;
			m_station.Remove(AdminItem_Type_Strategy,info->bus->name);
			m_station.Remove(AdminItem_Type_StrategyId,strategy->strategy_id_str.c_str());
			delete strategy ;
			return -1;
		}
		break;
	case RemoteType_Quote:
		if( quote_net.id != info->base->id.id)
			break;
		quote_net.id = 0;
		break;
	case RemoteType_Dia:
		if( dia_net.id != info->base->id.id)
			break;
		dia_net.id = 0;
		break;
	case RemoteType_History:
		if( history_net.id != info->base->id.id)
			break;
		history_net.id = 0;
		break;
	default:
		break;
	}
	return 0;
}

void TradeAdminServer::OnRequest(E15_ServiceInfo * info,E15_ServiceCmd * cmd,E15_String *& data)
{
	E15_Debug::Printf(0, "OnRequest(%u:%d) \n",cmd->cmd,cmd->status);
	if(info->user->user_type != RemoteType_UE ) // 只接受客户端请求
		return ; //只对应客户端程序
	AppItem * ue = (AppItem*)info->user->user_obj;

	do_ue_request( ue, info,cmd, data);
}

void TradeAdminServer::OnResponse(E15_ServiceInfo * info,E15_ServiceCmd * cmd,E15_String *& data)
{
	//E15_Debug::Printf(0,"trade OnResponse info->bus->name  = %s  data =  %s\n",info->bus->name,data->c_str());
	if(info->user->user_type != RemoteType_Trade )
		return ; //只对应交易服务器

	TradeAdminItem * trade = (TradeAdminItem*)info->user->user_obj;

	if( trade->station_id.id == 0 )
	{
		trade->station_id = info->base->id;
		trade->force_notify = 1;
	}

	UserAdminItem * user = trade->FindUser(&cmd->sender);

	int rebuid_cache_flag = 0;
	switch(cmd->cmd)
	{
	case Trade_Msg_StrategeGetLimt:
	case Trade_Msg_StrategeCtrlS:
	case Trade_Msg_StrategeCtrlP:
		if( !user )
			return;
		rebuid_cache_flag = 1;
		user->strategy_set->Set(cmd->status, data);
		break;
	case Trade_Msg_StrategeSetProduct://
		if( !user )
			return ;
		user->strategy_set->ClearProduct(cmd->status);
		user->strategy_set->SetProduct(cmd->status, data);

		zip_buff->Reset();
		zip.zip_start(zip_buff);
		zip.zip(data->c_str(),data->Length());
		zip.zip_end();
		//应该通知给所有其他客户端
		if( cmd->sender.l )
			Response(&cmd->sender,cmd,zip_buff->c_str(),zip_buff->Length());

		NofityAllApp(cmd,zip_buff->c_str(),zip_buff->Length());
		rebuid_cache_flag = 1;
		break;
	case Trade_Msg_StrategeSetUser:
		value_buf.Reset();
		value_buf.Import(data->c_str(),data->Length());
		//value_buf.Print();
		
		zip_buff->Reset();
		zip.zip_start(zip_buff);
		zip.zip(data->c_str(),data->Length());
		zip.zip_end();
		if( cmd->sender.l )
			Response(&cmd->sender,cmd,zip_buff->c_str(),zip_buff->Length());
		rebuid_cache_flag = 1;
		
		if( !user )
			return ;
		user->strategy_set->SetStrategy(cmd->status, &value_buf);
		NofityAllApp(cmd,&value_buf);
		break;
	case Trade_Msg_StrategeSetInstrument:
		if( !user )
			return ;
		user->strategy_set->ClearInstrument(cmd->status);
		user->strategy_set->SetInstrument(cmd->status, data);

		zip_buff->Reset();
		zip.zip_start(zip_buff);
		zip.zip(data->c_str(),data->Length());
		zip.zip_end();

		if( cmd->sender.l )
			Response(&cmd->sender,cmd,zip_buff->c_str(),zip_buff->Length());

		NofityAllApp(cmd,zip_buff->c_str(),zip_buff->Length());
		rebuid_cache_flag = 1;
		break;
	case Trade_Msg_StrategeForceClose://平仓
	case Trade_Msg_StrategeForceClose2://平仓
		if( cmd->sender.l )
			Response(&cmd->sender,cmd,data->c_str(),data->Length()); //直接返回即可
		if( !user )
			return ;
		NofityAllApp(cmd,data->c_str(),data->Length());
		break;
	case Trade_Msg_GetHistoryTrade:
		if( cmd->sender.l )
			Response(&cmd->sender,cmd,data->c_str(),data->Length());
		break;
	default:
		break;
	}

	do
	{
		if( !rebuid_cache_flag  )
			break;
		if( !user )
			break;
		user->strategy_set->Printf(cmd->status, m_price.cache, &user->m_limit_cache_v);
	} while (0);

	if( cmd->cmd > Trade_Msg_StrategyMsg )
	{
		// if( cmd->sender.l )
		// 	Response(&cmd->sender,cmd,data->c_str(),data->Length()); //直接返回即可
		NofityAllApp(cmd,data->c_str(),data->Length());
		return;
	}

	if( cmd->receiver.id )
	{
		AppItem * ue = FindWeb(&cmd->receiver);
		if( !ue )
			return;
		NotifyUE(ue,cmd,data->c_str(),data->Length());
	}
}


void TradeAdminServer::OnDepth(E15_ServiceInfo * info,E15_ServiceCmd * cmd,E15_String *& data)
{
	const char * id = GetInstrumentByData(data->c_str(),data->Length());
	E15_QIF_Instrument * ins = m_price.cache->PeekInstrument(id);
	if( !ins )
		return ;

	ins->SetDepth(data);
}


int build_strategy_depth_once(E15_TreeItem * ti,E15_String * s,int isLast)
{
	if( !ti->user_obj )
		return 0;
	StrategyPositionById * pos_list = (StrategyPositionById*)ti->user_obj;
	InstrumentPriceRef * ref = pos_list->price->ref;
	if( !ref->ins )
		return 0;
	if( ref->ins->quote_obj->price_notify == ref->ins->depth->base.nPrice )
		return 0;

	s->Append("[\"%s\",%lld,%d],",ref->ins->nick_id,ref->ins->depth->base.nPrice,ref->ins->info->product->Multiple);
	ref->ins->quote_obj->price_notify = ref->ins->depth->base.nPrice;
	return 0;
}

int build_strategy_depth(E15_TreeItem * ti,void * param,int isLast)
{
	StrategyAdminItem * admin = (StrategyAdminItem*)ti->user_obj;
	if( !ti->user_obj )
		return 0;
	admin->m_ins_map.Each(0,(int (*)(E15_TreeItem *,void * ,int ))build_strategy_depth_once,param);
	return 0;
}

int TradeAdminServer::BuildDepthInfo(E15_String *s)
{
	int ret = 0;
	s->Addch('[');
	m_station.Each(AdminItem_Type_Strategy,build_strategy_depth,s);
	if( s->Length() > 1 )
	{
		s->truncate_tail(1);
		ret = 1;
	}
	s->Addch(']');
	return ret;
}

void TradeAdminServer::doNotify(int flag )
{
	//定时发送数据信息
	BuildAccountInfo();
	depth_notify_data.Reset();
	BuildDepthInfo(&depth_notify_data);

	m_ue->each((int (*)(E15_Object *,void *))do_real_notify,this);

	if( accont_cache_cnt )
	{
		AdminNotifyAccount();
		accont_cache_cnt = 0;
	}	
	m_price_ref->each( (int (*)(E15_Object *,void *))do_reset_notify_price , 0) ;
}

#include "admin_self_msg.h"

void TradeAdminServer::OnSelfCall(E15_ServiceInfo * info,E15_ServiceCmd * cmd,E15_Object * o)
{
	switch (cmd->cmd)
	{
	case Admin_GW_Msg_PrintServer:
		PrintAccountInfo();
		break;
	case Admin_GW_Msg_RemoveServer:
	{
		if( !o )
			return;
		E15_String *data = (E15_String *)o;
		E15_TreeItem * ti = m_station.PeekItem(AdminItem_Type_User,data->c_str());
		if( !ti )
			return ;

		if( !ti->user_obj )
			return ;

		((UserAdminItem*)ti->user_obj)->remove_flag = 1;
		((UserAdminItem*)ti->user_obj)->force_notify = 1;
		BuildAccountInfo(1);
	}
		break;
	case Admin_GW_Msg_HttpOnline:
		OnOpenWeb(&cmd->sender);
		break;
	case Admin_GW_Msg_HttpOffline:
		OnCloseWeb(&cmd->sender);
		break;

	case Stock_Msg_QryInstrument:
	{
		E15_Value * v = new E15_Value;
		*v = m_vt;
		cmd->receiver.id = cmd->sender.id;
		g_http->SelfData(cmd,v);
	}
		break;
	case Stock_Msg_QryDiagramList:
	{
		E15_Value * v = new E15_Value;
		v->Json_decode(dia_json.c_str(),dia_json.Length());
		cmd->receiver.id = cmd->sender.id;
		g_http->SelfData(cmd,v);
	}
		break;
	case Stock_Msg_DiagramHistoryReq:
	{
		E15_String * s = (E15_String *)o;
		E15_String * json = new E15_String;
		*json = *s;
		HandleReqHistory(info,cmd,json,g_http);
		delete json;
	}
		break;
	default:
		do_web_request( info,cmd,o);
		//web request
		break;
	}
}

void TradeAdminServer::OnTimer(E15_ServiceInfo * info,E15_TimerInfo*ti,E15_ServiceCmd * cmd,E15_String *& data)
{
	doNotify(cmd->status);
}

void Del_InstrumentQuoteInfo(void *obj)
{
	delete (InstrumentQuoteInfo *)obj;
}

void TradeAdminServer::OnNotify(E15_ServiceInfo * info,E15_ServiceCmd * cmd,E15_String *& data)
{
	if( info->base->id.l == 0 )
		return ;

	if( info->bus->N == 0 ) //将来支持内网服务器，根据类型来决定
	{
		if( info->user->user_type == 0 )
			return ; //只对应交易服务器/行情服务器
	}
	switch(info->user->user_type)
	{
	case RemoteType_Trade:
		do_Trade_Notify((TradeAdminItem *)info->user->user_obj,info,cmd,data);
		break;
	case RemoteType_Strategy:
		do_Strategy_Notify((StrategyAdminItem *)info->user->user_obj,info,cmd,data);
		break;
	case RemoteType_Dia:
		do_Dia_Notify(info,cmd,data);
		break;
	case RemoteType_Quote:
	case RemoteType_History:
		do_Quote_Notify(info,cmd,data);
		break;
	default:
		break;
	}
}
