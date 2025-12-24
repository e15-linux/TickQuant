#include <stdio.h>
#include <unistd.h>
#include <stdlib.h>
#include <time.h>
#include <string.h>

#include "E15_debug.h"
#include "E15_file.h"

#include "trade_server.h"

#include "stock_msg.h"
#include "E15_system.h"

#include "admin_inf.h"

#include "stock_modules.h"

#include "callback_obj.h"
#include "trade_server_msg.h"

#include "trade_limit.h"
#include "zip_store_api.h"

E15_TradeServer::E15_TradeServer(E15_Ini * inf )
{
	node_N = 0;
	print_q = new E15_Queue(0,0);
	admin_port = -1;

	g_inf = inf;

	m_modules = 0;

	depth_cache = Create_E15_QIF_DepthData("cache");
	InitSelfCall();

	check_dominant_flag = 61;
	force_check_dominant = 0;
	unzip_method = 0;

}

E15_TradeServer::~E15_TradeServer()
{
	ClearTimer(&check_dominant_timer);
	delete print_q;
	delete depth_cache;
}


void E15_TradeServer::OnRegister(E15_ServiceBus * info,E15_ServiceInfo * domain_info)
{
	node_N = info->N;
	E15_Debug::Printf(0, "OnRegister(N=%u,name=%s:role=%s) \n", info->N, info->name, info->role);
}

#include "E15_http_embed.h"
extern E15_HttpEmbed * g_http ;

void E15_TradeServer::OnStart(E15_ServiceBus * info)
{
	if( g_http )
		g_http->OnServiceStart(this,info);

	if( admin_port >= 0 )
		return ;

	admin_port = 0;
	E15_Ini ini;
	ini.Read("../ini/admin.ini");
	ini.SetSection("admin");

	const char * addr = ini.ReadString("addr",0);
	const char * user = ini.ReadString("user",info->name);
	const char * passwd = ini.ReadString("passwd",0);
	//const char * role = ini.ReadString("role",0);
	const char * role = "\tadmin\t";

	ini.Read("port",admin_port);

	do
	{
		if( !addr )
			break;
		if( !passwd )
			break;
		if( admin_port < 0 )
		{
			admin_port = 0;
			break;
		}

		E15_ServiceNode admin = {{0,0},0};
		admin.ip = addr;
		admin.name = user;
		admin.role = role;
		admin.port = admin_port;
		E15_Debug::PrintfNT(0, "Connect to admin_gw (%s:%d) %s\n",addr,admin_port,passwd);

		Login(&admin,0,passwd);
	}while(0);

	E15_ServiceCmd cmd;
	SetTimer(0, 0, 1000, &check_dominant_timer, &cmd, 0);//只要产品的主力更新日期不是最新，则更新主力合约
}


int E15_TradeServer::OnOpen(E15_ServiceInfo * info, E15_String *& json)
{
	//只处理“交易”，“管理”，“行情服务器”的信息
	E15_Debug::Printf(0, "[%x:%x] (N=%u,name=%s:role=%s) 上线\n", info->bus->id.h, info->bus->id.l, info->bus->N, info->bus->name, info->bus->role);
	E15_Debug::Log(0, "[%x:%x] (N=%u,name=%s:role=%s) 上线\n", info->bus->id.h, info->bus->id.l, info->bus->N, info->bus->name, info->bus->role);

	const char * role_type = g_inf->ReadString(info->bus->role,0 );

	if( !role_type )
	{
		if( strcmp(info->bus->role,"\tadmin\t") == 0 )
			role_type = "管理";
	}

	if( !role_type )
	{
/*
		E15_Debug::Printf(0, "###### [%x:%x] (N=%u,name=%s:role=%s) 不识别的 服务器类型 上线\n", info->bus->id.h, info->bus->id.l, info->bus->N, info->bus->Name, info->bus->role);
		E15_Debug::Log(0, "###### [%x:%x] (N=%u,name=%s:role=%s) 不识别的 服务器类型  上线\n", info->bus->id.h, info->bus->id.l, info->bus->N, info->bus->Name, info->bus->role);
*/

		if(info->bus->N !=0 )//外部App链接
		{
			//可能是quote_server
			E15_ServiceCmd cmd;
			cmd.cmd = Stock_Msg_SubscribeAll;
			Request(&info->bus->id,&cmd,0,0);

			return 0;
		}

		return 0;
	}
	if( strcmp(role_type ,"行情" ) == 0 )
	{
		info->user->user_type = 1;
		E15_ServiceCmd cmd;
		cmd.cmd = Stock_Msg_SubscribeAll;
		Request(&info->bus->id,&cmd,0,0);

		return 1;
	}
	if( strcmp(role_type ,"策略" ) == 0 )
	{
		info->user->user_type = 2;
		return 1;
	}
	if( strcmp(role_type ,"管理" ) == 0 )
	{
		info->user->user_type = 3;
		Admin_Online(&info->bus->id);
		return 1;
	}

	return 0;
}

int E15_TradeServer::OnClose(E15_ServiceInfo * info)
{
	E15_Debug::Printf(0, "[%x:%x] (N=%u,name=%s:role=%s) 下线\n", info->bus->id.h, info->bus->id.l, info->bus->N, info->bus->name, info->bus->role);
	E15_Debug::Log(0, "[%x:%x] (N=%u,name=%s:role=%s) 下线\n", info->bus->id.h, info->bus->id.l, info->bus->N, info->bus->name, info->bus->role);

	if( info->user->user_obj )
	{
		if( info->user->user_type == 3 )
		{
			//管理网关
			admin_gw.Reset();
		}
		info->user->user_obj = 0;
		info->user->user_type = 0;
	}

	//清理数据
	return 1000; //自动重联
}

struct PluginCmdParams
{
	E15_String * json;
	E15_String res_json;
	int status;
};

// int CallPluginCmd(E15_TradeUserCallback * cb,PluginCmdParams * p)
// {
// 	E15_String s;
// 	s = *p->json;
// 	int status = cb->plugin->plugin->OnCmd(&s);
// 	if( status > 0 )
// 		p->status += status;
// 	p->res_json.Strcat(s.c_str(), s.Length());
// 	return 0;
// }

void E15_TradeServer::OnRequest(E15_ServiceInfo * info, E15_ServiceCmd * cmd, E15_String *& json)
{
	E15_Debug::Printf(0, "[%x:%x] (N=%u,name=%s:role=%s) OnRequest\n", info->bus->id.h, info->bus->id.l, info->bus->N, info->bus->name, info->bus->role);
	E15_Debug::Log(0, "[%x:%x] (N=%u,name=%s:role=%s) OnRequest\n", info->bus->id.h, info->bus->id.l, info->bus->N, info->bus->name, info->bus->role);

	do
	{
		if( cmd->cmd !=  Stock_Msg_PluginCmd )
			break;
		PluginCmdParams p;
		p.json = json;
		p.status = 0;

		m_modules->strategy->doCmd(json);
//		users->each((int (*)(E15_Object * ,void *))CallPluginCmd,&p);
		cmd->status = p.status;
		Response(&info->bus->id, cmd, json);
		return ;
	}while(0);

	if ( info->user->user_type == 3 )
	{
		doAdminMsg(info, cmd, json);
		return ;
	}
	switch( cmd->cmd )
	{//开平仓请求
	case Trade_Msg_StrategeOpen2:
	case Trade_Msg_StrategeClose2:
	case Trade_Msg_StrategeCancelOpen:
	case Trade_Msg_StrategyPosRemove:
	case Trade_Msg_StrategeForceClose:
	case Trade_Msg_StrategeForceClose2:
	case Trade_Msg_StrategeRemove:
	case Trade_Msg_UserOpen:
	case Trade_Msg_UserClose:
		if( cmd->receiver.l == 0 )
			cmd->receiver.h = -1;
		m_modules->trade->doRequest(cmd->cmd, cmd->status, &cmd->receiver, json);
		json = 0;
		return ;
	default:
		break;
	}
}

void E15_TradeServer::OnResponse(E15_ServiceInfo * info, E15_ServiceCmd * cmd, E15_String *& json)
{
	E15_Debug::Log(0, "[%x:%x] 响应(cmd=%u,seq=%u,status=%d)\n", info->bus->id.h, info->bus->id.l, cmd->cmd, cmd->seq, cmd->status);
	if( cmd->cmd == Stock_Msg_SubscribeAll )
		info->user->user_type = 1;//确认为行情服务器
}

//p->strategy->InitInstrument(iu->strategy[cb->user->data->info->index]->bundle);

struct DominantChangeParams
{
	E15_StockModuleBundle * module;
	E15_QIF_Instrument * i_new;
	E15_QIF_Instrument * i_old;
};

int CallDominantChange(E15_TradeUserCallback * cb,DominantChangeParams * p)
{
	if( cb->user->data->info->index > 1023)
		return 0;
	if( !p->i_new->user_obj )
		return 0;
	InstrumentUserInfo * iu = p->i_new->user_obj;
	if( !iu->strategy[cb->user->data->info->index] )
		return 0;

	E15_StrategyBundle * b_new = iu->strategy[cb->user->data->info->index]->bundle;

	do
	{
		if( !p->i_old )
			break;
		if( !p->i_old->user_obj )
			break;
		if( !p->i_old->user_obj->strategy[cb->user->data->info->index] )
			break;
		p->module->strategy->OnDominantChange(p->i_old->user_obj->strategy[cb->user->data->info->index]->bundle);
	}while(0);

	p->module->strategy->OnDominantChange(b_new); //统一从非主力变为当前值
	return 0;
}

void on_dominant_change(E15_QIF_Product *p,E15_ProductDominant * old,E15_StockModuleBundle * m)
{
	DominantChangeParams dp;
	dp.module = m;
	do
	{
		if( !p->dominant.dominant )
			break;
		if( p->dominant.dominant == old->dominant )
			break;

		dp.i_new = p->dominant.dominant;
		dp.i_old = old->dominant;

		m->users->each((int (*)(E15_Object * ,void *))CallDominantChange,&dp);
	}while(0);

	do
	{
		if( !p->dominant.minor )
			break;
		if( p->dominant.minor == old->minor )
			break;
		dp.i_new = p->dominant.minor;
		dp.i_old = old->minor;

		m->users->each((int (*)(E15_Object * ,void *))CallDominantChange,&dp);
	}while(0);

}

void E15_TradeServer::OnTimer(E15_ServiceInfo * info,E15_TimerInfo*ti,E15_ServiceCmd * cmd,E15_String *& data)
{
	check_dominant_flag++;
	if( check_dominant_flag != 60 )
		return ;

	//行情停止后的第1分钟刷新主力合约，并写入收盘价。
	force_check_dominant = 0;
	//当超过1分钟无行情数据，则可以进行主力合约计算
	m_modules->trade->doUpdateDomain();
	m_modules->cache->UpdateDominant( (void (*)(E15_QIF_Product *,E15_ProductDominant *,void * ) )on_dominant_change, m_modules);

//	m_modules->cache->PrintDominant();
}

E15_QIF_DepthData * E15_TradeServer::OnServerDepth(E15_String * &json,int history_flag)
{
	const char * id = GetInstrumentByData(json->c_str(),json->Length());
	E15_QIF_Instrument * ins = m_modules->cache->PeekInstrument(id);
	if( !ins )
		return 0;

	E15_String * dia = 0;
	E15_String * trade = 0;
	trade = new E15_String;
	trade->Memcpy(json->c_str(),  json->Length());
	if( m_modules->dia && ins->user_obj->is_need)
	{
		dia = new E15_String;
		dia->Memcpy(json->c_str(), json->Length());
	}
	//合约行情关联
	depth_cache->Exchange(json);
	depth_cache = OnDepth(ins,depth_cache,history_flag);
	//交易系统行情处理(资金计算，止损等操作)

	m_modules->trade->doTick(trade, history_flag);//外部的行情，传递给交易服务器


	do
	{
		if( dia ) //当需要组合数据处理时
		{
			m_modules->dia->OnTick(ins->user_obj->dia.bundle,dia,history_flag);
			break;
		}
		if( !m_modules->strategy )
			break;
		if( ins->user_obj->bundle_cnt < 1 )
			break;
		if( !ins->user_obj->is_need  )
			break;
		E15_String *tick = new E15_String;
		ins->depth_data->Dump(tick );

		m_modules->strategy->doTick(ins->user_obj->bundle,ins->user_obj->bundle_cnt,tick,history_flag);
	}while(0);

	return depth_cache;
}

E15_QIF_DepthData * E15_TradeServer::OnZipDepth(E15_String * &json,unsigned int day,unsigned int minute,int history_flag)
{
	const char * id = GetInstrumentByData(json->c_str(),json->Length());
	E15_QIF_Instrument * ins = m_modules->cache->PeekInstrument(id);
	if( !ins )
		return 0;

	E15_String buffer;
	MarketDepthFull depth;
	if( !E15_StockZipHelper::UnzipDepthLast(&depth,json->c_str(),json->Length(),&buffer) )
		return 0;

	MarketDepthMinuteInfo m;
	m.minute = ins->product->Minute(depth.base->nTime);
	depth.minute = &m;
	
	depth_cache->SetDepth(ins->nick_id,&depth);

	if( m_modules->dia )
		m_modules->dia->OnZipTick(ins->user_obj->dia.bundle,json,2);
	else
		m_modules->strategy->doZipTick(ins->user_obj->bundle,ins->user_obj->bundle_cnt,json);

	return depth_cache;
}

void E15_TradeServer::OnNotify(E15_ServiceInfo * info, E15_ServiceCmd * cmd, E15_String *& json)
{
	if( cmd->cmd == Stock_Msg_DepthMarket )
	{
		if( cmd->zipType )
		{
			if( unzip_method != cmd->zipType )
			{
				unzip_method = cmd->zipType;
				m_unzip.Method(unzip_method);
			}
			OnZipDepth(json,cmd->receiver.h,cmd->receiver.l,cmd->status );
		}
		else
			OnServerDepth(json,cmd->status);
	}
	if(info->user->user_type != 3 )
		return;

	switch( cmd->cmd )
	{//开平仓请求
	case Trade_Msg_StrategeOpen2:
	case Trade_Msg_StrategeClose2:
	case Trade_Msg_StrategeCancelOpen:
	case Trade_Msg_StrategyPosRemove:
	case Trade_Msg_StrategeForceClose:
	case Trade_Msg_StrategeForceClose2:
	case Trade_Msg_StrategeRemove:
	case Trade_Msg_UserOpen:
	case Trade_Msg_UserClose:
		if( cmd->receiver.l == 0 )
			cmd->receiver.h = -1;
		m_modules->trade->doRequest(cmd->cmd, cmd->status, &cmd->receiver, json);
		json = 0;
		return ;
	case Trade_Msg_StrategeSetUser:
	{
		if( cmd->receiver.l == 0 )
			cmd->receiver.h = -1;
		E15_Value v1;
		v1.Json_decode(json->c_str(),json->Length());
		E15_Value v2;
		v2.InsertS("id")->SetRef(v1.ValueS("id"));
		v2.InsertS("name")->SetRef(v1.ValueS("name"));
		v2.InsertS("desc")->SetRef(v1.ValueS("desc"));
		v2.InsertS("level")->SetRef(v1.ValueS("level"));

		E15_Value * ctrl = v2.InsertS("ctrl");
		E15_Value * v = ctrl->InsertS("m");
		v->InsertS("b")->SetData(1);
		v->InsertS("s")->SetData(1);
		v->InsertS("o")->SetData(1);

		json->Reset();
		v2.Dump(json);
		m_modules->trade->doRequest(cmd->cmd, cmd->status, &cmd->receiver, json);
		json = 0;
	}
		break;
	default:
		break;
	}	
}
