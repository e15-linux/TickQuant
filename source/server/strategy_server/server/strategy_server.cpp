#include <stdio.h>
#include <unistd.h>
#include <stdlib.h>
#include <time.h>
#include <string.h>

#include "E15_debug.h"
#include "E15_file.h"
#include "E15_console.h"

#include "strategy_server.h"

#include "stock_msg.h"
#include "E15_system.h"

#include "admin_inf.h"

#include "stock_modules.h"

#include "callback_obj.h"
#include "dia_inf.h"
#include "zip_store_api.h"

#include "E15_http_embed.h"

extern int zip_history_flag ;
extern E15_Socket * g_sock ;
extern E15_HttpEmbed * g_http ;

E15_Id g_proxy;

E15_StrategyServer::E15_StrategyServer(E15_Ini * inf )
{
	node_N = 0;
	trader_server_list = new E15_Queue(0,0);
	print_q = new E15_Queue(0,0);
	admin_port = -1;

	g_inf = inf;
	m_modules = 0;

	check_dominant_flag = 61;
	force_check_dominant = 0;
	m_unzip.Method("zstd");
	zip_method = 2;
	stop_flag = 0;
}

E15_StrategyServer::~E15_StrategyServer()
{
	ClearTimer(&check_dominant_timer);
	delete trader_server_list;
	delete print_q;
}


void E15_StrategyServer::OnRegister(E15_ServiceBus * info,E15_ServiceInfo * domain_info)
{
	node_N = info->N;

	E15_Debug::Printf(0, "OnRegister(N=%u,name=%s:role=%s) \n", info->N, info->name, info->role);
}

extern E15_Service * g_server;

void NotifyJson(const char * json,int len)
{
	E15_Id id;
	id.h = 3;
	id.l = 0; //广播
	E15_ServiceCmd cmd;
	cmd.cmd = Stock_Msg_PluginNotifyJson;
	g_server->Notify(&id,  &cmd, json, len,1);
}

void E15_StrategyServer::OnStart(E15_ServiceBus * info)
{
	if( admin_port >= 0 )
		return ;
	E15_ServiceCmd cmd;
	SetTimer(0, 0, 1000, &check_dominant_timer, &cmd, 0);//只要产品的主力更新日期不是最新，则更新主力合约
	{
		m_modules->strategy_info_v.Reset();
		m_modules->strategy_info_s.Reset();

		m_modules->plugin_info.NotifyJson = NotifyJson;
		m_modules->plugin_info.triger = m_modules->order;
		m_modules->plugin_info.script_glue_by_suffix = 0;
		m_modules->plugin_info.CreateDB = 0;
		m_modules->plugin_info.ReleaseDB = 0;

		m_modules->plugin =m_modules->strategy->CreatePlugin(&m_modules->plugin_info);
		m_modules->strategy_info_v.Dump(&m_modules->strategy_info_s);
		

		if( !m_modules->plugin )
		{
			E15_Debug::Printf(0,"无法创建策略插件对象\n");
			return ;
		}
		m_modules->driver = m_modules->strategy->TypeInfo();
		if( !m_modules->driver )
			return;
		m_modules->strategy->Start();
		if(m_modules->driver->CountAll() > 0 )
		{
			m_modules->dia_types->Clone(m_modules->driver);
			if( m_modules->dia_ini  )
			{
				m_modules->dia_triger = new StrategyDiaTriger(m_modules);
				m_modules->dia = CreateDiaModule();
				m_modules->handler_cnt = m_modules->dia->Init(m_modules->handler_cnt,nullptr,m_modules->dia_ini);
				m_modules->dia->MapDriver(m_modules->driver); //自动关联
				m_modules->dia->Start();
			}
		}
	}

	E15_String path;
	E15_SystemApi::ExePath(&path);
	E15_Debug::Log(0,"Quote_Server::OnStart http=%p,%s\n",g_http,path.c_str());
	if( g_http )
	{
		g_http->OnServiceStart(this,info);
	}

	admin_port = 0;
	E15_Ini ini;
	ini.Read("../ini/admin.ini");
	ini.SetSection("admin");

	const char * addr = ini.ReadString("addr",0);
	const char * passwd = ini.ReadString("passwd",0);
	const char * role = ini.ReadString("role",0);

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

		E15_ServiceNode admin;

		admin.ip = addr;
		admin.name = info->name;
		admin.role = role;
		admin.port = admin_port;
		E15_Debug::PrintfNT(0, "Connect to admin_gw (%s:%d) %s\n",addr,admin_port,passwd);
		Login(&admin,0,passwd,0);

	}while(0);
}


int E15_StrategyServer::OnOpen(E15_ServiceInfo * info, E15_String *& json)
{
	//只处理“交易”，“管理”，“行情服务器”的信息
	E15_Debug::Printf(0, "[%x:%x] (N=%u,name=%s:role=%s) 上线\n", info->base->id.h, info->base->id.l, info->bus->N, info->bus->name, info->bus->role);
	E15_Debug::Log(0, "[%x:%x] (N=%u,name=%s:role=%s) 上线\n", info->base->id.h, info->base->id.l, info->bus->N, info->bus->name, info->bus->role);

	const char * role_type = g_inf->ReadString(info->bus->role,0 );
	if( !role_type )
	{
		E15_Debug::Printf(0, "###### [%x:%x] (N=%u,name=%s:role=%s) 不识别的 服务器类型 上线\n", info->base->id.h, info->base->id.l, info->bus->N, info->bus->name, info->bus->role);
		E15_Debug::Log(0, "###### [%x:%x] (N=%u,name=%s:role=%s) 不识别的 服务器类型  上线\n", info->base->id.h, info->base->id.l, info->bus->N, info->bus->name, info->bus->role);
		return 0;
	}

	if( strcmp(role_type ,"交易" ) == 0 )
	{
		TradeServerID * s = new TradeServerID;
		trader_server_list->PutTail(s);
		s->id = info->base->id;
		info->user->user_obj = s;
		info->user->user_type = 1;

		E15_ServiceCmd cmd;
		cmd.cmd = Trade_Msg_StrategeSetUser;
		cmd.status = strategy_id;
		cmd.receiver.h = -1;
		cmd.receiver.l = 0;

		Request(&info->base->id,  &cmd, m_modules->strategy_info_s.c_str(), m_modules->strategy_info_s.Length());
		//发送策略信息
		return 1;
	}

	if( strcmp(role_type ,"行情" ) == 0 )
	{
		quote_net_id.id = info->base->id.id;
		info->user->user_type = 2;
		E15_ServiceCmd cmd;
		cmd.cmd = Stock_Msg_SubscribeAll;
		Request(&info->base->id,&cmd,0,0);
		return 1;
	}
	if( strcmp(role_type ,"历史" ) == 0 )
	{
		history_net_id.id = info->base->id.id;
		info->user->user_type = 2;
		E15_ServiceCmd cmd;
		cmd.cmd = Stock_Msg_SubscribeAll;
		Request(&info->base->id,&cmd,0,0);			
		return 1;
	}	
	if( strcmp(role_type ,"管理" ) == 0 )
	{
		info->user->user_type = 3;

//		g_proxy.id = info->base->id.id;
		admin_gw.id = info->base->id.id;
		//发送策略信息
		E15_ServiceCmd cmd;

		// //ins_cache_data
		// if( ins_cache_data.Length() > 0 )
		// {
		// 	cmd.cmd = Stock_Msg_InstrumentList;
		// 	cmd.zipType = zip_method;
		// 	Notify(&info->base->id, &cmd, ins_cache_data.c_str(), ins_cache_data.Length());
		// }
		cmd.cmd = Trade_Msg_StrategeSetUser;
		cmd.status = strategy_id;

		Notify(&info->base->id, &cmd, m_modules->strategy_info_s.c_str(), m_modules->strategy_info_s.Length());
		//发送持仓信息
		Admin_BuildPosList(&json_buffer);

		cmd.cmd = Trade_Msg_StrategeGetTradeInfo;
		Notify(&admin_gw,&cmd,&json_buffer,1);

		return 1;
	}
	if( strcmp(role_type ,"转发" ) == 0 )
	{
		g_proxy.id = info->base->id.id;
		info->user->user_type = 4;
		return 1;
	}	
	if( strcmp(role_type ,"图表" ) == 0 )
	{
		dia_net_id.id = info->base->id.id;
		info->user->user_type = 5;
		E15_ServiceCmd  cmd;

		cmd.cmd = Stock_Msg_QryDiagramList;
		Request(&info->base->id,&cmd,0,0 );

		cmd.cmd = Stock_Msg_SubscribeAll;
		Request(&info->base->id,&cmd,0,0 );		
		return 1;
	}
	

	return 0;
}

int E15_StrategyServer::OnClose(E15_ServiceInfo * info)
{
	E15_Debug::Printf(0, "[%x:%x] (N=%u,name=%s:role=%s) 下线\n", info->base->id.h, info->base->id.l, info->bus->N, info->bus->name, info->bus->role);
	E15_Debug::Log(0, "[%x:%x] (N=%u,name=%s:role=%s) 下线\n", info->base->id.h, info->base->id.l, info->bus->N, info->bus->name, info->bus->role);

	if( dia_net_id.id == info->base->id.id)
		dia_net_id.id = 0;
	else if( quote_net_id.id == info->base->id.id)
		quote_net_id.id = 0;
	else if( history_net_id.id == info->base->id.id )
		history_net_id.id = 0;

	if( info->user->user_type == 4 )
	{
		g_proxy.Reset();
		return 1000;
	}

	if( info->user->user_obj )
	{
		if( info->user->user_type == 1)
		{
			//交易服务器
			delete (TradeServerID *)info->user->user_obj;
		}
		else if( info->user->user_type == 3 )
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

extern int back_test_mode ;

void E15_StrategyServer::OnRequest(E15_ServiceInfo * info, E15_ServiceCmd * cmd, E15_String *& json)
{
	do
	{
		if( cmd->cmd !=  Stock_Msg_PluginCmd )
			break;
		if( !m_modules->plugin )
			break;
		if( !m_modules->plugin->plugin )
			break;
		cmd->status = 0;
		m_modules->strategy->doCmd(json);
		Response(&info->base->id,  cmd, json);
		return ;
	}while(0);

	if ( info->user->user_type != 3 && info->user->user_type != 4)
		return ; //只接受管理系统的消息

	E15_Debug::Printf(0, "[%x:%x] (N=%u,name=%s:role=%s) OnRequest(%u)\n", info->base->id.h, info->base->id.l, info->bus->N, info->bus->name, info->bus->role,cmd->cmd);
	E15_Debug::Log(0, "[%x:%x] (N=%u,name=%s:role=%s) OnRequest(%u)\n", info->base->id.h, info->base->id.l, info->bus->N, info->bus->name, info->bus->role,cmd->cmd);

	switch( cmd->cmd )
	{
	case Trade_Msg_StrategyPosClose: 	//平策略仓位（管理工具发送给策略服务器）
		Admin_ClosePos(&cmd->receiver,json);
		break;
	case Trade_Msg_StrategyPosReopen:	//补仓操作（管理工具发送给策略服务器）
		Admin_ReOrder( &cmd->receiver,json);
		break;
	case Trade_Msg_BatchReOrder:
		Admin_ReOrderByType( cmd->status,json);
		break;
	case Stock_Msg_StrategyTestStopPush:
		stop_flag = 1;
		break;
	case Stock_Msg_StrategyTestStartPush:
		{
			back_test_mode = 1;
			task_req_user.id = info->base->id.id;
			stop_flag = 0;
			E15_StringArray id_list;
			id_list.Split(json->c_str(),  ',' , 1);
			int cnt = id_list.Size();
			for( int i=0; i< cnt; i++ )
			{
				const char * id = id_list.At(i)->c_str();
				m_modules->plugin->ResetPos(id);
				E15_QIF_Instrument * ins = m_modules->cache->PeekInstrument(id);
				if( ins )
				{
					//m_modules->plugin->ClosePos(id);
					m_modules->strategy->InitInstrument( ((InstrumentUserInfo*)ins->data)->bundle.strategy);
				}
			}
			if( dia_net_id.id != 0  )
			{
				Request(&dia_net_id,cmd,json);
				break;
			}
			if( history_net_id.id != 0 )
			{
				Request(&history_net_id,cmd,json);
				break;
			}
		}
		break;
	case Trade_Msg_StrategeCtrlS:
	case Trade_Msg_StrategeCtrlP:
	{
		E15_Value v;
		v.Import(json->c_str(),json->Length());
		
		if( cmd->cmd == Trade_Msg_StrategeCtrlP )
		{
			E15_Value * ctrl = v.ValueS("ctrl");
			if( !ctrl )
				break;
			m_modules->plugin->CtrlProductIns(ctrl);
		}
		else
		{
			m_modules->plugin->CtrlStrategy(&v);
		}
		m_modules->strategy_info_v.Reset();
		m_modules->plugin->GetCtrlInfo(&m_modules->strategy_info_v);
		m_modules->strategy_info_v.Print();

		cmd->cmd = Trade_Msg_StrategeSetUser;
		cmd->status = strategy_id;

		m_modules->strategy_info_s.Reset();
		m_modules->strategy_info_v.Dump(&m_modules->strategy_info_s);
		Notify(&admin_gw, cmd, m_modules->strategy_info_s.c_str(), m_modules->strategy_info_s.Length());

		if( !g_http )
			break;

		cmd->receiver.id = 0;
		E15_Value * s = new E15_Value;
		*s = m_modules->strategy_info_v;
		g_http->SelfData(cmd,s);
	}
		break;
	default:
		break;
	}
}

void E15_StrategyServer::OnResponse(E15_ServiceInfo * info, E15_ServiceCmd * cmd, E15_String *& json)
{
	E15_Debug::Log(0, "[%x:%x] 响应(cmd=%u,seq=%u,status=%d)\n", info->base->id.h, info->base->id.l, cmd->cmd, cmd->seq, cmd->status);

}

int do_dia_init_ins(E15_QIF_Instrument * ins,E15_StockModuleBundle * bundle)
{
	if( !ins->user_obj )
		return 0;
	bundle->dia->InitInstrument(ins->user_obj->bundle.dia);
	return 0;
}

int do_on_product(E15_QIF_Product * pro,E15_StockModuleBundle * p)
{
	return 0;
}

int do_on_ins(E15_QIF_Instrument * ins,E15_StockModuleBundle * p)
{
	if( ins->data )
		return 0;

	InstrumentUserInfo * data =  new InstrumentUserInfo(p->plugin,ins);
	ins->SetData(data, Delete_InstrumentUserInfo);
	data->callback.dia.si = data;
	//图表
	data->bundle.dia->ins = ins;
	data->bundle.dia->triger = p->dia_triger;
	data->bundle.dia->cbdata = &data->callback.dia;
	//策略

	data->bundle.strategy->triger = p->order;
	data->bundle.strategy->cbdata = &data->callback.strategy;

	data->bundle.strategy->log = p->log;
	//交易

	if( p->dia )
		p->dia->InitInstrument(data->bundle.dia);
	if( p->strategy )
		p->strategy->InitInstrument(data->bundle.strategy);

	return 0;
}


void E15_StrategyServer::OnServerDepth(E15_QIF_Instrument * ins,E15_String * &json,int history_flag)
{
	MarketDepthData2 * depth = 0;
	GetInstrumentAndData(json->c_str(),json->Length(),(const char **) &depth);
	do
	{
		if( depth->base.nTradeDay > m_modules->trading_day )
			m_modules->trading_day = depth->base.nTradeDay;
		if( force_check_dominant )
			break;

		if( ins->product->dominant.tradeDay != 0 )
			break; //当前有主力，等收盘后再计算主力
		//主力合约无标识，初始启动时可能出现。所以强制计算主力合约
		force_check_dominant = 1;
		check_dominant_flag = 40;

		// if( check_dominant_flag > 59 )
		// {
		// 	if( ins->product->dominant.tradeDay == 0 )
		// 		check_dominant_flag = 55; //check_dominant_flag = 60即开始计算主力，这里设置为57,
		// 	else
		// 		check_dominant_flag = 1;
		// }
	}while(0);

	ins->user_obj->price = depth->base.nPrice;
	ins->SetDepth(depth);
	ins->user_obj->price = depth->base.nPrice;
	if( m_modules->dia ) //当需要组合数据处理时
		m_modules->dia->OnTick(ins->user_obj->bundle.dia,json,history_flag & zip_history_flag);
	else	//当只需要tick行情时
		m_modules->strategy->doTick(&ins->user_obj->bundle.strategy,1,json, history_flag & zip_history_flag);
}

void E15_StrategyServer::OnZipDepth(E15_QIF_Instrument * ins,E15_String * &json,int history_flag)
{
	E15_String buffer;
	MarketDepthFull depth;
	if( !E15_StockZipHelper::UnzipDepthLast(&depth,json->c_str(),json->Length(),&buffer) )
		return ;

	do
	{
		if( depth.base->nTradeDay > m_modules->trading_day )
			m_modules->trading_day = depth.base->nTradeDay;
		if( force_check_dominant )
			break;
		if( ins->product->dominant.tradeDay != 0)
			break;
		//主力合约无标识，初始启动时可能出现。所以强制计算主力合约
		force_check_dominant = 1;
		check_dominant_flag = 40;

	}while(0);
	
	MarketDepthMinuteInfo m;
	m.minute = ins->product->Minute(depth.base->nTime);
	depth.minute = &m;

	ins->user_obj->price = depth.base->nPrice;
	ins->SetDepth(&depth);


	if( m_modules->dia )
		m_modules->dia->OnZipTick(ins->user_obj->bundle.dia,json, history_flag & zip_history_flag);
	else if( m_modules->strategy )
		m_modules->strategy->doZipTick(&ins->user_obj->bundle.strategy,1,json);
}


int client_handler_diagram_item(E15_Key * key,E15_Value * info,E15_QIF_Instrument * ins)
{
	unsigned int parent_index = info->BaseS("pi");
	unsigned int type_index = info->BaseS("di");

	DiaType * dt = 0;
	DiaType * tt = 0;
	if( parent_index )
	{
		dt = g_module->dia_types->Peek(parent_index,0);
		if( !dt )
			return 0;
		if( !dt->alias)
			return 0;
		tt = g_module->dia_types->Peek(type_index,parent_index);
		if( !tt )
			return 0;
		if( !tt->alias )
			return 0;
	}
	else
	{
		dt = g_module->dia_types->Peek(type_index,0);
	}
	if( !dt )
		return 0;
	if( !dt->alias)
		return 0;

	E15_Value * v = info->ValueS("data");
	if( !v )
		return 0;

	int mode = info->BaseS("mode");

	E15_String * s = info->ValueS("data")->GetString();
	unsigned int len = s->Length();
	const char * ptr = s->c_str();

	if( parent_index == (unsigned int)0) //这个是数据
	{
		if( len < sizeof(DiaDataBase) )
			return 0;

		DiaDataBase * base = (DiaDataBase*)ptr;
		ins->user_obj->dia.OnData(dt,((DiaDataBase*)ptr)->uuid,s,mode,0);
		return 0;
	}

	DiaTagBase  * tag = (DiaTagBase  * )ptr;


	ins->user_obj->dia.OnTag(dt,tt,((DiaTagBase*)ptr)->uuid,s,mode,0);
	return 0;
}


void do_dia_end_strategy(E15_QIF_Instrument * ins,const MarketDepthFull * tickdata,int history_flag)
{
	if( !g_module->strategy )
		return ;
	//先执行延迟指标
	DiaDataTrigerDepthInfo di;
	di.min_block = 0;
	di.tickdata = tickdata;
	di.first = tickdata;
	DiaItem * item = (DiaItem *)ins->user_obj->dia.old->RemoveHead(0);
	while( item )
	{
		g_module->strategy->doDia(&ins->user_obj->bundle.strategy,1,tickdata,item,history_flag);
		delete item;
		item = (DiaItem *)ins->user_obj->dia.old->RemoveHead(0);
	}


	//再执行最新指标
	item = (DiaItem *)ins->user_obj->dia.data->RemoveHead(0);
	while( item )
	{
		
		g_module->strategy->doDia(&ins->user_obj->bundle.strategy,1,tickdata,item,history_flag);
		delete item;
		item = (DiaItem *)ins->user_obj->dia.data->RemoveHead(0);
	}

	g_module->strategy->doTick(&ins->user_obj->bundle.strategy,1,&di,history_flag);
}

void E15_StrategyServer::do_DiaData(E15_String *& s_json,int history)
{
	//缓存数据
	const char * data_ptr = 0;
	const char * ins_id = 0;
	int data_len = Decode_InstrumentPreData(s_json->c_str(),s_json->Length(),&ins_id,&data_ptr);

	E15_QIF_Instrument * ins = g_module->cache->PeekInstrument(ins_id);
	if( !ins )
		return ;
	if( !ins->user_obj )
		return;

	m_unzip.Method(2);
	m_unzip_buffer.Reset();
	m_unzip.unzip_start(&m_unzip_buffer);

	m_unzip.unzip(data_ptr,data_len);
	m_unzip.unzip_end();
	//
	ins->user_obj->m_vt.Import(m_unzip_buffer.c_str(),m_unzip_buffer.Length());

	E15_Value * dia =  ins->user_obj->m_vt.ValueS("dia");
	if( !dia )
		return;
	E15_Value * v = ins->user_obj->m_vt.ValueS("depth");
	if( !v )
		return ;

	const char * ptr;
	E15_String * s_dia = v->GetString();
	if( !s_dia )
		return ;
	if( s_dia->Length() < (sizeof(MarketDepthBase2) + sizeof(MarketDepthFix)) )
		return ;

	ptr = s_dia->c_str();
	MarketDepthFull depth;
	depth.base = (MarketDepthBase2*)ptr;
	depth.fix = (MarketDepthFix*)(ptr + sizeof(MarketDepthBase2));
	depth.bid_ask_cnt = (s_dia->Length() - sizeof(MarketDepthBase2) - sizeof(MarketDepthFix)) / sizeof(MarketBidAsk);
	depth.bid_ask = 0;
	if( depth.bid_ask_cnt > 0 )
	{
		depth.bid_ask = (MarketBidAsk*)(ptr + (sizeof(MarketDepthBase2) + sizeof(MarketDepthFix)));
	}

	do
	{
		if( depth.base->nTradeDay > m_modules->trading_day )
			m_modules->trading_day = depth.base->nTradeDay;
		if( force_check_dominant )
			break;

		if( ins->product->dominant.tradeDay != 0 )
			break;
		//主力合约无标识，初始启动时可能出现。所以强制计算主力合约
		force_check_dominant = 1;
		check_dominant_flag = 40;
	}while(0);

	ins->user_obj->price = depth.base->nPrice;
	ins->SetDepth(&depth);
	ins->user_obj->price = depth.base->nPrice;

	//数据准备
	dia->each((int (*)(E15_Key * key,E15_Value * info,void *) )client_handler_diagram_item, ins );

	//数据驱动
	ins->user_obj->price = depth.base->nPrice;
	do_dia_end_strategy(ins,&depth,history);
	ins->user_obj->price = depth.base->nPrice;
	ins->user_obj->dia.Clear();	
}


void E15_StrategyServer::OnDiaNotify(E15_ServiceInfo * info, E15_ServiceCmd * cmd, E15_String *& json)
{
	if( Stock_Msg_DepthMarket == cmd->cmd )
	{
		if( stop_flag )
			return;		
		const char * id = GetInstrumentByData(json->c_str(),json->Length());
		E15_QIF_Instrument * ins = m_modules->cache->PeekInstrument(id);
		if( !ins )
			return ;

		if( cmd->zipType )
		{ //压缩格式
			if( cmd->zipType != zip_method )
			{
				zip_method = cmd->zipType; 
				m_unzip.Method(zip_method);
			}
			OnZipDepth(ins,json,cmd->status);
		}
		else
		{
			OnServerDepth(ins,json,cmd->status);
			return ;
		}
		return;
	}

	if( cmd->cmd == Stock_Msg_TradingDayChange )
	{
		E15_SystemApi::GetDayTime(&m_trade_date,0);
		m_modules->strategy->doTradingDayChange(m_trade_date);
		// force_check_dominant = 1;
		// if( check_dominant_flag > 59 )		
		// 	check_dominant_flag = 55; //check_dominant_flag = 60即开始计算主力，这里设置为57,

		return;
	}

	if( cmd->cmd == Stock_Msg_DiagramInfo  )
	{
		E15_Value v;
		v.Import(json->c_str(), json->Length() );
//		v.Print();

		m_modules->dia_types->Import(json->c_str(), json->Length() );
		m_modules->dia_types->Map(m_modules->driver);
		m_modules->driver->Map(m_modules->dia_types);

		E15_Debug::Printf(0,"图表数量 %ld\n",m_modules->dia_types->CountAll());
		return ;
	}

	if( cmd->cmd == Stock_Msg_InstrumentList )
	{
		E15_SystemApi::GetDayTime(&m_trade_date,0);
		m_modules->strategy->doTradingDayChange(m_trade_date);

		E15_String s;
		E15_Value vt ;
		if( cmd->zipType != zip_method )
		{
			zip_method = cmd->zipType; 
			m_unzip.Method(zip_method);
		}		

		ins_cache_data = *json;
		m_unzip.unzip_start(&s);
		m_unzip.unzip(json->c_str(),json->Length() );
		m_unzip.unzip_end();
		vt.Import(s.c_str(),s.Length() );

		E15_InstrumentImportCallback cb;
		cb.obj = m_modules;
		cb.on_product = (int (*)(E15_QIF_Product *,void *))do_on_product;
		cb.on_ins = (int (*)(E15_QIF_Instrument *,void *))do_on_ins;

		m_modules->cache->Import(&vt,&cb);
		
		E15_ServiceCmd ncmd;
		ncmd.cmd = Trade_Msg_StrategeGetTradeInfo;		
		if( admin_gw.l )
		{
			Admin_BuildPosList(&json_buffer);
			Notify(&admin_gw,&ncmd,&json_buffer,1);
		}
		if( g_http )
		{
			E15_Value * s = new E15_Value;
			Admin_BuildPosList(s);
			ncmd.receiver.id = 0;
			g_http->SelfData(&ncmd,s);
		}
		// force_check_dominant = 1;//收到合约列表，重新计算下主力
		// if( check_dominant_flag > 59 )
		// 	check_dominant_flag = 58; //check_dominant_flag = 60即开始计算主力，这里设置为57,
		return ;
	}
	if( Stock_Msg_DiagramGroup == cmd->cmd )
	{
		if( stop_flag )
			return;
		do_DiaData(json,cmd->status);
		return ;
	}
}

class PosPrintItem : public E15_QueueItem
{
public:
	E15_Id id;
	TradeUUID2 uuid;
	E15_QIF_Instrument * ins;
public:
	PosPrintItem(){};
	virtual ~PosPrintItem(){}
};


struct Pos_PrintCallback
{
	E15_Queue * q;
	long long profit;
};

int OnPos_doPrint(E15_StrategyTradeItem * pos,Pos_PrintCallback * cb)
{
	//
	int index = cb->q->Count();

	PosPrintItem * pi = new PosPrintItem;
	pi->ins = pos->ins;
	pi->id.id  = pos->id.id;
	pi->uuid = pos->req2->uuid;

	long long profit = 0;//
	cb->q->PutTail(pi);

	if( pos->ins->user_obj->price )
	{
		profit = pos->ins->user_obj->price - pos->req2->strategy_price;
		if( pos->req2->Direct < 0 )
			profit = -profit;

		profit *= pos->ins->info->product->Multiple;
		profit /= pos->ins->info->product->magnification;
		if( pos->req2->volume > 1 )
			profit *= pos->req2->volume;
		cb->profit += profit;
	}
	E15_Debug::PrintfNT(0, "%4d %s 持盈%lld\n",index,pos->msg.c_str(), profit);

	return 0;
}

struct DominantChangeParams
{
	E15_StockModuleBundle * module;
	E15_QIF_Instrument * i_new;
	E15_QIF_Instrument * i_old;
};


int CallDominantChange(DominantChangeParams * p)
{
	do
	{
		if( !p->i_old )
			break;
		if( !p->i_old->user_obj )
			break;
		if( !p->i_old->user_obj->bundle.strategy )
			break;
		p->module->strategy->OnDominantChange(p->i_old->user_obj->bundle.strategy);
	}while(0);

	do
	{
		if( !p->i_new )
			break;
		if( !p->i_new->user_obj )
			break;
		if( !p->i_new->user_obj->bundle.strategy )
			break;
		p->module->strategy->OnDominantChange(p->i_new->user_obj->bundle.strategy);
	}while(0);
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

		CallDominantChange(&dp);

	}while(0);

	do
	{
		if( !p->dominant.minor )
			break;
		if( p->dominant.minor == old->minor )
			break;
		dp.i_new = p->dominant.minor;
		dp.i_old = old->minor;
		CallDominantChange(&dp);
	}while(0);
}


void E15_StrategyServer::OnSelfCall(E15_ServiceInfo * info,E15_ServiceCmd * cmd,E15_Object * o)
{
	E15_String * json = (E15_String *)o;
	switch(cmd->cmd)
	{
	case Trade_Msg_StrategeOpen2:
	case Trade_Msg_StrategeClose2:
	case Trade_Msg_StrategeCancelOpen:
	{
		TradeTaskRequest2 * req = 0;
		const char * ins = GetInstrumentAndData(json->c_str(),json->Length(),(const char **) &req);
		req->uuid.src = node_N;
		doTradeReq(cmd,json);
		if( g_http )
		{
			cmd->receiver.id = 0;
			E15_Value * v = new E15_Value;
			v->SetSS("ins",ins);
			E15_String * s = v->SetSS("pos","")->GetString();
			if( req )
				s->Memcpy((const char *)req,sizeof(TradeTaskRequest2));
			g_http->SelfData(cmd,v);
		}
	}
		break;
	case Trade_Msg_UserOpen:
	case Trade_Msg_UserClose:
	{
		doTradeReq(cmd,json);
		
		if( g_http )
		{
			TradeTaskRequest2 * req = 0;
			const char * ins = GetInstrumentAndData(json->c_str(),json->Length(),(const char **) &req);
			cmd->receiver.id = 0;
			E15_Value * v = new E15_Value;
			v->SetSS("ins",ins);
			v->SetSS("pos","")->GetString()->Memcpy((const char *)req,sizeof(TradeTaskRequest2));
			g_http->SelfData(cmd,v);
		}		
	}
		break;
	//其他的，只有来自admin的命令，或者来自命令行的指令
	case StrategyServerMsg_List:
		{
			const char * id_filter = 0;
			if( json )
				id_filter = json->c_str();

			print_q->RemoveAll();
			Pos_PrintCallback cb;
			cb.q = print_q;
			cb.profit = 0;
			long long total_profit = m_modules->plugin->ListPos( (int (*)(E15_StrategyTradeItem *,void *))OnPos_doPrint, &cb, id_filter);
			E15_Debug::PrintfNT(0, "---------------------------------------------------------------------总持盈 %lld\n",cb.profit);
			E15_Debug::PrintfNT(0, "---------------------------------------------------------------------总平盈 %lld\n",total_profit);
		}
		break;
	case StrategyServerMsg_UserClose: //平指定合约的仓位
		m_modules->plugin->ClosePos(json->c_str());//平指定合约的仓位
		break;
	case StrategyServerMsg_UserCloseRange: //平所有仓位
		{
			unsigned int cnt = print_q->Count();
			if( cmd->receiver.l >= cnt )
				break ;
			if( cmd->receiver.h >= cnt )
				cmd->receiver.h = cnt - 1;

			PosPrintItem * item = (PosPrintItem * )print_q->At(cmd->receiver.l, 0);
			for( unsigned int i= cmd->receiver.l;i < cmd->receiver.h; i++)
			{
				m_modules->plugin->ClosePos(item->ins->user_obj->bundle.strategy, &item->id, &item->uuid);
				item = (PosPrintItem * )item->Next();
			}
		}
		break;

	case StrategyServerMsg_SetPlugin:
		m_modules->strategy->doCmd(json);
		break;
	case StrategyServerMsg_ReOpen: //按打印输出的顺序操作
	{
		PosPrintItem * item = (PosPrintItem * )print_q->At(cmd->status, 0);
		if( !item )
			break;
		m_modules->plugin->ReOrder(item->ins->user_obj->bundle.strategy,&item->id, &item->uuid);
	}
		break;
	case StrategyServerMsg_PrintProduct:
		PrintProduct();
		break;
	case StrategyServerMsg_BatchReOrder:
		Admin_ReOrderByType( cmd->status,json);
		break;
	case StrategyServerMsg_StrategyDrop:
		break;
	case StrategyServerMsg_HttpOnline:
	{
		if( !g_http )
			break;

		long long t = cmd->receiver.id;
		cmd->receiver.id = cmd->sender.id;
		cmd->sender.id = t;

		E15_Value * v = 0;
		if( m_modules->strategy_info_s.Length() > 2 )
		{
			cmd->cmd = Trade_Msg_StrategeSetUser;
			cmd->status = strategy_id;

			v = new E15_Value;
			*v = m_modules->strategy_info_v;
			g_http->SelfData(cmd,v);
		}

		E15_Value * s = new E15_Value;
		Admin_BuildPosList(s);
		cmd->cmd = Trade_Msg_StrategeGetTradeInfo;		
		g_http->SelfData(cmd,s);
	}
		break;
	case StrategyServerMsg_UpdateDominant:
		m_modules->cache->UpdateDominant( (void (*)(E15_QIF_Product *,E15_ProductDominant *,void * ) )on_dominant_change, m_modules,1);
		break;
	default:
		break;
	}
	return;
}

void E15_StrategyServer::OnNotify(E15_ServiceInfo * info, E15_ServiceCmd * cmd, E15_String *& json)
{
	do
	{
		if( info->user->user_type == 5 )
			break;
		if( info->user->user_type == 2 )
			break;
		return ;
	} while (0);

	if( cmd->cmd == Stock_Msg_StrategyTestFinish )
	{
		E15_Debug::Printf(0,"Stock_Msg_StrategyTestFinish --> [%u:%u][%u:%u]\n",task_req_user.h,task_req_user.l,cmd->receiver.h,cmd->receiver.l);
		if( task_req_user.id == 0 )
			return;
		Notify(&task_req_user,cmd,json);
		return;
	}
	OnDiaNotify(info, cmd, json);
}


void E15_StrategyServer::PrintProduct()
{
	m_modules->cache->PrintDominant();
}

void E15_StrategyServer::doTradeReq(E15_ServiceCmd * cmd,E15_String * json)
{
	TradeServerID * s = (TradeServerID *)trader_server_list->Head(0);
	//发送开仓请求给交易管理服务
	while( s )
	{
		Request(&s->id,cmd,json->c_str(), json->Length() );
		s = (TradeServerID *)s->Next();
	}

	if( admin_gw.l )
	{
		Notify(&admin_gw,cmd,json->c_str(), json->Length());
	}
}

void E15_StrategyServer::OnTimer(E15_ServiceInfo * info,E15_TimerInfo*ti,E15_ServiceCmd * cmd,E15_String *& data)
{
	check_dominant_flag++;
	if( check_dominant_flag != 60 )
		return ;

	//行情停止后的第1分钟刷新主力合约，并写入收盘价。
	force_check_dominant = 0;
	//当超过1分钟无行情数据，则可以进行主力合约计算
	m_modules->cache->UpdateDominant( (void (*)(E15_QIF_Product *,E15_ProductDominant *,void * ) )on_dominant_change, m_modules);
}



