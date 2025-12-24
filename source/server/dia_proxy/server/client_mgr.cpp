#include <stdio.h>
#include <unistd.h>
#include <stdlib.h>
#include <time.h>
#include <string.h>

#include "E15_debug.h"
#include "E15_file.h"
#include "E15_stream.h"
#include "client_mgr.h"
#include "E15_ini.h"
#include "E15_system.h"
#include "E15_http_embed.h"

#include "stock_msg.h"
#include "stock_data.h"

#include "instrument.h"
#include "instrument_mgr.h"

#include "ue_data.h"

Client_Mgr * g_server = 0;
extern unsigned int g_dia_day;

Client_Mgr::Client_Mgr(E15_DB_Module * db)
{
	db_module = db;
	m_subscribe_all = new E15_Intmap;
	m_cache = Create_E15_InstrumentCache();

	m_zip.Method("zstd");

	unzip_method = 1;
	dia_type = 0;

	self_obj = new UE_Datas;

	memset(&dbreq,0,sizeof(dbreq));
	dbreq.json_input_need_del = 1;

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
				E15_TreeItem * ti = server_type.GetItem(0,role);
				ti->user_int = role_index;
			}
			role = ini.GetNextKey();
		}
	} while (0);

	if( !E15_FileApi::Exist( "../ini/dia.json" ) )
		return ;

	E15_Stream st;
	st.Open("../ini/dia.json", E15_F_READ|E15_F_BIN, 00600);

	int ret;
	char buff[1024];
	do
	{
		ret = st.Read(buff, 1024);
		if( ret <= 0 )
			break;
		dia_json.Memcat(buff, ret);
	}while(ret >= 1024);

	if( dia_json.Length() > 2  )
		dia_type = 1;
}

Client_Mgr::~Client_Mgr()
{
	delete m_subscribe_all;
	delete m_cache;
	delete self_obj;
}

int Client_Mgr::OnOpen(E15_ServiceInfo * info,E15_String *&  json)
{
	E15_Debug::Printf(0,"[%x:%x] (N=%u,name=%s:role=%s) 上线\n",info->base->id.h,info->base->id.l,info->bus->N,info->bus->name,info->bus->role);
	E15_Debug::Log(0,"[%x:%x] (N=%u,name=%s:role=%s) 上线\n",info->base->id.h,info->base->id.l,info->bus->N,info->bus->name,info->bus->role);
	//有行情服务器或者指标订阅客户端
	if( info->bus->N == 0 ) //指标订阅客户端,需要把服务器已有信息发送给客户端
	{
		info->user->user_obj = new UE_Datas;
		//首先发送指标描述信息
		E15_ServiceCmd  cmd;
		cmd.zipType = unzip_method;
		if( m_instrument_list_buffer.Length() > 0 )
		{
			cmd.cmd = Stock_Msg_InstrumentList;
			cmd.zipType = 2;
			E15_Debug::Printf(0,"[%x:%x] Stock_Msg_InstrumentList 发送合约列表信息 to (N=%u,name=%s:role=%s) ,len=%d\n",info->base->id.h,info->base->id.l,info->bus->N,info->bus->name,info->bus->role,m_instrument_list_buffer.Length());
			Notify(&info->base->id,&cmd,m_instrument_list_buffer.c_str(),m_instrument_list_buffer.Length(),1 );
		}

		if( dia_json.Length() > 0 )
		{
			cmd.cmd = Stock_Msg_DiaConfig; //指标描述信息
			cmd.status = dia_type;
			cmd.zipType = 0;
			E15_Debug::Printf(0,"[%x:%x] 01 发送图表配置 to (N=%u,name=%s:role=%s) len = %ld\n",info->base->id.h,info->base->id.l,info->bus->N,info->bus->name,info->bus->role,dia_json.Length() );
			Notify(&info->base->id,&cmd,dia_json.c_str(),dia_json.Length(),1 );
		}
		return 1;
	}

	do
	{
		E15_TreeItem * ti = server_type.PeekItem(0,info->bus->role);
		if( !ti )
			break;
		info->user->user_type = ti->user_int;
		
		if( info->user->user_type > 7 )
			break;
		net_id[info->user->user_type & 0x7].id = info->base->id.id;
	} while (0);
	
	if( info->bus->N == -1 )
	{
		info->user->user_obj = new UE_Datas;
		return 1;
	}
	if( info->user->user_type == 3 )
	{
		//图表服务器
		E15_Debug::Printf(0,"Stock_Msg_QryDiagramList --> [%x:%x]\n",info->base->id.h,info->base->id.l);

		E15_ServiceCmd  cmd;
		cmd.cmd = Stock_Msg_QryDiagramList;
		Request(&info->base->id,&cmd,0,0 );

		cmd.cmd = Stock_Msg_SubscribeAll;
		Request(&info->base->id,&cmd,0,0 );
	}
	do
	{
		if( info->user->user_type != 4 )
			break;
		info->user->user_obj = new UE_Datas;

		//首先发送指标描述信息
		E15_ServiceCmd  cmd;
		cmd.zipType = unzip_method;

		if( m_instrument_list_buffer.Length() > 0 )
		{
			cmd.cmd = Stock_Msg_InstrumentList;
			cmd.zipType = 2;
			E15_Debug::Printf(0,"[%x:%x] Stock_Msg_InstrumentList 发送合约列表信息 to (N=%u,name=%s:role=%s)\n",info->base->id.h,info->base->id.l,info->bus->N,info->bus->name,info->bus->role);
			Notify(&info->base->id,&cmd,m_instrument_list_buffer.c_str(),m_instrument_list_buffer.Length(),1 );
		}

		if( m_diagram_info.Length() > 0 )
		{
			cmd.cmd = Stock_Msg_DiagramInfo; //指标描述信息
			cmd.status = 0;
			cmd.zipType = diagram_info_zip_method;
			E15_Debug::Printf(0,"[%x:%x] 发送指标描述信息 to (N=%u,name=%s:role=%s)\n",info->base->id.h,info->base->id.l,info->bus->N,info->bus->name,info->bus->role);
			Notify(&info->base->id,&cmd,m_diagram_info.c_str(),m_diagram_info.Length(),1 );
		}
	} while (0);

	return 1;
}

int Client_Mgr::OnClose(E15_ServiceInfo * info)
{
	E15_Debug::Printf(0,"[%x:%x] (N=%u,name=%s:role=%s) 下线\n",info->base->id.h,info->base->id.l,info->bus->N,info->bus->name,info->bus->role);
	E15_Debug::Log(0,"[%x:%x] (N=%u,name=%s:role=%s) 下线\n",info->base->id.h,info->base->id.l,info->bus->N,info->bus->name,info->bus->role);

	//首先删除可能的订阅标记
	if( info->bus->N != 0 )
	{
		if( 0 == info->user->user_obj )
			return -1;
	}
	m_subscribe_all->Remove2(info->base->id.h,info->base->id.l); //特殊标记
	//从合约列表中删除个性订阅
	UE_Datas * ue = (UE_Datas * )info->user->user_obj;
	ue->Clear(m_cache);
	delete ue;
	info->user->user_obj = 0;
	return -1;
}

int Client_Mgr::HandleSubscribeById(E15_ServiceInfo * info,E15_ServiceCmd * cmd,E15_String *&  json)
{
	//先判断是否已经订阅了所有数据
	if( m_subscribe_all->Lookup2(info->base->id.h,info->base->id.l) )
		return 0;

	int c = 0;
	E15_Value * v;
	E15_StringArray * sa = 0;

	E15_Value vt;
	vt.Import(json->c_str(),json->Length() );
	v = vt.ValueS("id_list");
	if( !v )
	{
		E15_Debug::Printf(0,"HandleSubscribeById error, not find id_list, req data len=%d\n",json->Length());
		vt.Print();
		return -1;
	}
	sa = v->GetStringArray();
	c = sa->Size();
	if( c == 0 )
	{
		E15_Debug::Printf(0,"HandleSubscribeById error, 没指定合约\n");
		vt.Print();
		return -1;
	}

	if( !info->user->user_obj )
		return -1;

	int i;
	E15_String * s;
	InstrumentInfo * pMdInfo;
	UE_Datas * ue = (UE_Datas * )info->user->user_obj;

	E15_Strmap * subscribe_list = &ue->subscribe_list;
    E15_QIF_Instrument * data;

	for( i=0; i<c; i++ )
	{
		s = sa->At(i);

		data = m_cache->PeekInstrument(s->c_str() );
		if( !data )
			continue;
		if( !data->data )
			continue;

		pMdInfo = (InstrumentInfo *)data->data;
		if(cmd->cmd == Stock_Msg_UnSubscribeById ) //取消订阅
		{
			E15_Debug::Printf(0,"[%x:%x] 取消订阅 %s\n",info->base->id.h,info->base->id.l,s->c_str() );
			pMdInfo->m_subscribe_hash->Remove2(info->base->id.h,info->base->id.l);
			subscribe_list->RemoveS(s->c_str() );
		}
		else
		{
			if( pMdInfo->m_subscribe_hash->Lookup2(info->base->id.h,info->base->id.l) ) //已经订阅过
				continue;
			E15_Debug::Printf(0,"[%x:%x] 开始订阅 %s,Dia Count = %ld\n",info->base->id.h,info->base->id.l,s->c_str(),m_desc.Count() );
			pMdInfo->m_subscribe_hash->SetAt2(info,info->base->id.h,info->base->id.l);
			subscribe_list->SetAtS(info,s->c_str() );

			//从历史库中加载数据发送给客户端
			unsigned int toDay = g_dia_day;
			if( toDay > 20000101 )
			{
				for( int i=0; i< 30; i++ )
				{
					toDay = E15_SystemApi::PreDate(toDay);
				}
			}
			if( toDay < cmd->seq )
				toDay = cmd->seq;

			E15_Debug::Printf(0,"%s %u\n",data->nick_id,toDay);
			DBCallbackResponse * resp_dia = new DBCallbackResponse;
			resp_dia->req_user.id  = info->base->id.id;
			resp_dia->cmd.zipType = 2;
			resp_dia->cmd.cmd = Stock_Msg_DiagramGroup_History;
			resp_dia->json_input.SetSI("day",toDay);
			resp_dia->json_input.SetSS("ins",data->nick_id);  
			resp_dia->ins_id = data->nick_id; //对于for 循环，此处有问题，fuck
			ue->dbreq.templateid = 201; //加载数据
			ue->dbreq.json_input = &resp_dia->json_input;
			db_module->Request(resp_dia,&ue->dbreq,0,0,0);


			DBCallbackResponse * resp_signal = new DBCallbackResponse;
			resp_signal->req_user.id  = info->base->id.id;
			resp_signal->cmd.zipType = 2;
			resp_signal->cmd.cmd = Trade_Msg_StrategeDisplayInfo_History;
			resp_signal->json_input.SetSI("day",toDay);
			resp_signal->json_input.SetSS("ins",data->nick_id);  
			resp_signal->ins_id = data->nick_id; //对于for 循环，此处有问题，fuck
			ue->dbreq.templateid = 202; //加载信号
			ue->dbreq.json_input = &resp_signal->json_input;
			db_module->Request(resp_signal,&ue->dbreq,0,0,0);			
		}
	}
	return c;
}

void Client_Mgr::HandleSubscribeAll(E15_ServiceInfo * info,E15_ServiceCmd * cmd,E15_String *&  json)
{
	if( !info->user->user_obj )
		return ;
	E15_Debug::Printf(0,"HandleSubscribeAll::cmd=%u\n",cmd->cmd);
	//从合约列表中删除订阅(个别的)
	//无论是订阅还是取消，都应该把个别订阅的先取消，避免重复
	UE_Datas * ue = (UE_Datas * )info->user->user_obj;

	ue->Clear(m_cache);

	if(cmd->cmd == Stock_Msg_UnSubscribeAll ) //取消
		m_subscribe_all->Remove2(info->base->id.h,info->base->id.l); //特殊标记
	else
		m_subscribe_all->SetAt2(info,info->base->id.h,info->base->id.l);
}

int Client_Mgr::HandleReqHistory(E15_ServiceInfo * info,E15_ServiceCmd * cmd,E15_String *&  json,E15_HttpEmbed * http )
{
	//先判断是否已经订阅了所有数据
	int c = 0;
	E15_Value * v;
	E15_StringArray * sa = 0;

	E15_Value vt;
	vt.Import(json->c_str(),json->Length() );
	v = vt.ValueS("id_list");
	if( !v )
	{
		E15_Debug::Printf(0,"HandleReqHistory error, not find id_list, req data len=%d\n",json->Length());
		vt.Print();
		return -1;
	}
	sa = v->GetStringArray();
	if( !sa )
		return -1;
	c = sa->Size();
	if( c == 0 )
	{
		E15_Debug::Printf(0,"HandleReqHistory error, 没指定合约\n");
		vt.Print();
		return -1;
	}

	if( !info->user->user_obj )
		return -1;

	int i;
	E15_String * s;
	UE_Datas * ue = (UE_Datas * )info->user->user_obj;

	E15_Strmap * subscribe_list = &ue->subscribe_list;
    E15_QIF_Instrument * data;

	for( i=0; i<c; i++ )
	{
		s = sa->At(i);

		data = m_cache->PeekInstrument(s->c_str() );
		if( !data )
			continue;
		if( !data->data )
			continue;

		unsigned int toDay = 0;
		//从历史库中加载数据发送给客户端
		if( cmd->receiver.id == 0 )
		{
			toDay = g_dia_day;
			if( toDay > 20000101 )
			{
				for( int i=0; i< 60; i++ )
				{
					toDay = E15_SystemApi::PreDate(toDay);
				}
			}
			if( toDay < cmd->seq )
				toDay = cmd->seq;
		}
		else
		{
			toDay = cmd->receiver.l;
		}
		E15_Debug::Printf(0,"%s %u\n",data->nick_id,toDay);
		DBCallbackResponse * resp_dia = new DBCallbackResponse;
		resp_dia->http = http;
		resp_dia->req_user.id  = info->base->id.id;
		resp_dia->cmd.zipType = 2;
		resp_dia->cmd.cmd = Stock_Msg_DiagramGroup_History;
		resp_dia->cmd.receiver.id = cmd->sender.id;
		resp_dia->json_input.SetSI("day",toDay);
		resp_dia->json_input.SetSS("ins",data->nick_id);  
		resp_dia->ins_id = data->nick_id; //对于for 循环，此处有问题，fuck
		ue->dbreq.templateid = 201; //加载数据
		ue->dbreq.json_input = &resp_dia->json_input;
		db_module->Request(resp_dia,&ue->dbreq,0,0,0);


		DBCallbackResponse * resp_signal = new DBCallbackResponse;
		resp_signal->http = http;
		resp_signal->req_user.id  = info->base->id.id;
		resp_signal->cmd.zipType = 2;
		resp_signal->cmd.cmd = Trade_Msg_StrategeDisplayInfo_History;
		resp_signal->cmd.receiver.id = cmd->sender.id;
		resp_signal->json_input.SetSI("day",toDay);
		resp_signal->json_input.SetSS("ins",data->nick_id);  
		resp_signal->ins_id = data->nick_id; //对于for 循环，此处有问题，fuck
		ue->dbreq.templateid = 202; //加载信号
		ue->dbreq.json_input = &resp_signal->json_input;
		db_module->Request(resp_signal,&ue->dbreq,0,0,0);


		DBCallbackResponse * resp_money = new DBCallbackResponse;
		resp_money->http = http;
		resp_money->req_user.id  = info->base->id.id;
		resp_money->cmd.zipType = 2;
		resp_money->cmd.cmd = Trade_Msg_StrategeMoneyInfo_History;
		resp_money->cmd.receiver.id = cmd->sender.id;
		resp_money->json_input.SetSI("day",toDay);
		resp_money->json_input.SetSS("ins",data->nick_id);  
		resp_money->ins_id = data->nick_id; //对于for 循环，此处有问题，fuck
		ue->dbreq.templateid = 204; //加载资金
		ue->dbreq.json_input = &resp_money->json_input;
		db_module->Request(resp_money,&ue->dbreq,0,0,0);
	}
	return c;
}


void Client_Mgr::OnRequest(E15_ServiceInfo * info,E15_ServiceCmd * cmd,E15_String *&  json)
{
	switch( info->user->user_type)
	{
	case 0:
	case 5:
		break;
	default: //内部服务器不需要从这里订阅信息
		return ;
	}

	//订阅指定合约，取消订阅指定合约，获取历史数据
	switch(cmd->cmd)
	{
	case Stock_Msg_SubscribeAll://取消所有合约订阅
	case Stock_Msg_UnSubscribeAll://订阅所有合约订阅
		HandleSubscribeAll(info,cmd,json);
		break;
	case Stock_Msg_SubscribeById: //取消指定合约的订阅
	case Stock_Msg_UnSubscribeById: //订阅指定合约
		HandleSubscribeById(info,cmd,json);
		break;
	case Stock_Msg_ReqDiagramCache:
		break;
	case Stock_Msg_QryInstrument:
	{
		if( m_instrument_list_buffer.Length() > 0 )
		{
			E15_ServiceCmd  ncmd;
			ncmd.sender.id = cmd->receiver.id;
			ncmd.receiver.id = cmd->sender.id;
			ncmd.zipType = unzip_method;
						
			ncmd.cmd = Stock_Msg_QryInstrument;
			ncmd.zipType = 2;
			E15_Debug::Printf(0,"[%x:%x] Stock_Msg_InstrumentList 发送合约列表信息 to (N=%u,name=%s:role=%s) ,len=%d\n",info->base->id.h,info->base->id.l,info->bus->N,info->bus->name,info->bus->role,m_instrument_list_buffer.Length());
			Response(&info->base->id,&ncmd,m_instrument_list_buffer.c_str(),m_instrument_list_buffer.Length() );
			return;
		}
	}
	break;
	case Stock_Msg_QryDiagramList:
	{
		if( dia_json.Length() > 0 )
		{
			E15_ServiceCmd  ncmd;
			ncmd.sender.id = cmd->receiver.id;
			ncmd.receiver.id = cmd->sender.id;
			ncmd.zipType = unzip_method;
						
			ncmd.cmd = Stock_Msg_QryDiagramList; //指标描述信息
			ncmd.status = dia_type;
			ncmd.zipType = 0;
			E15_Debug::Printf(0,"[%x:%x] 01 发送图表配置 to (N=%u,name=%s:role=%s) len = %ld\n",info->base->id.h,info->base->id.l,info->bus->N,info->bus->name,info->bus->role,dia_json.Length() );
			Response(&info->base->id,&ncmd,dia_json.c_str(),dia_json.Length());
			return;
		}
	}
		break;
	case Stock_Msg_DiagramHistoryReq:
		HandleReqHistory(info,cmd,json);
		break;
	case Stock_Msg_StrategyTestStartPush:
		if( net_id[2].id == 0 )
			break; //历史tick服务器不在线，无法回测
		if( net_id[1].id != 0 )
			break;//实时tick服务器在线，运行在正式模式，不支持回测

		//首先停止其他任务
		{
			E15_ServiceCmd tempcmd;
			tempcmd.cmd = Stock_Msg_StrategyTestStopPush;
			Request(&net_id[2],&tempcmd,(const E15_String *)0);

			//图表服务器
			if( net_id[3].id != 0 )
				Request(&net_id[3],&tempcmd,(const E15_String *)0);
			if( net_id[4].id != 0 )
				Request(&net_id[4],&tempcmd,(const E15_String *)0);
		}

		//开始测试
		if( net_id[3].id != 0 )
			break;
		if( net_id[4].id != 0 )
			break;
			
		Request(&net_id[3],cmd,json);
		Request(&net_id[4],cmd,json);
		Request(&net_id[2],cmd,json);
		//首先给策略服务器发送开始测试指令
		break;
	case Stock_Msg_StrategyTestStopPush:
		if( net_id[2].id != 0 )
			Request(&net_id[2],cmd,(const E15_String *)0);
		if( net_id[3].id != 0 )
			Request(&net_id[3],cmd,(const E15_String *)0);
		if( net_id[4].id != 0 )
			Request(&net_id[4],cmd,(const E15_String *)0);	
		break;
	case Stock_Msg_StrategyTestSetSpeed:
		if( net_id[2].id == 0 )
			break;
		Request(&net_id[2],cmd,json);
		break;	
	case Stock_Msg_StrategyTestRange:
		if( net_id[2].id == 0 )
			break;
		Request(&net_id[2],cmd,json);	
		break;
	default:
		break;
	}
	Response(&info->base->id,cmd,json);
}

void Client_Mgr::OnResponse(E15_ServiceInfo * info,E15_ServiceCmd * cmd,E15_String *&  json)
{
	E15_Debug::Log(0,"[%x:%x] 响应(cmd=%u,seq=%u,status=%d)\n",info->base->id.h,info->base->id.l,cmd->cmd,cmd->seq,cmd->status);
}

struct instrument_list_each_param
{
	int market;
    E15_InstrumentCache * cache;
	E15_Value   * ins_list;
	E15_ServiceInfo * info;
	DiaTypeMap * desc;
	int refresh;
};

int do_on_product(E15_QIF_Product * pro,instrument_list_each_param * p)
{
	pro->Dump(p->ins_list);
	return 0;
}

int do_on_ins(E15_QIF_Instrument * data,instrument_list_each_param * p)
{
    if( !data->user_obj )
    {
        InstrumentInfo *mgr = new InstrumentInfo();
        mgr->info = data->info;
        data->SetData(mgr,(void (*)(void *) )del_instrument);
    }

	E15_Value * vt = p->ins_list->ValueS(data->product->base.id);
	if( !vt )
		return 0;
	data->Dump(vt);
    p->refresh = 1;
    return 0;

}

struct forward_param
{
	Client_Mgr * mgr;
	E15_ServiceCmd * cmd;
	E15_String * json;
};

int do_forward(unsigned long key1,unsigned long key2,unsigned long key3,E15_ServiceInfo * info,forward_param * p)
{
	p->mgr->Notify(&info->base->id,p->cmd,p->json->c_str(),p->json->Length());
	return 0;
}

struct DiagramCallbackInfo
{
	InstrumentInfo * ins;
	E15_Value  * dia_finish;
	int cnt;
};


int client_handler_diagram_item(E15_Key * key,E15_Value * info,DiagramCallbackInfo * cb);

void Client_Mgr::OnNotify(E15_ServiceInfo * info,E15_ServiceCmd * cmd,E15_String *&  json)
{
//	E15_Debug::Printf(0,"OnNotify::cmd=%u,cmd->status=%u,len=%d\n",cmd->cmd,cmd->status,json->Length());
	if( info->bus->N == 0 )
		return;
	E15_Id id;
	id.l = 0;
	id.h = 0x1; //给所有客户端节点广播

	if( cmd->cmd == Stock_Msg_StrategyTestFinish )
	{
		E15_Debug::Printf(0,"Stock_Msg_StrategyTestFinish --> [%u:%u]\n",cmd->receiver.h,cmd->receiver.l);

		if( http )
		{
			E15_Value * v = new E15_Value ;
			v->SetSS("errmsg",json->c_str());
			http->SelfData(cmd,v);
		}
		return;
	}

	if( cmd->cmd == Stock_Msg_PluginNotifyJson )
	{
		//"{cmd:1,info:{ins:\"%s\",dia:%u,idh:%u,idl:%u,pclose:%lld,ppos:%lld}}
		E15_Value * v = new E15_Value ;
		v->Json_decode(json->c_str(),json->Length());
		int nc = v->BaseS("cmd");
		if( nc != 1 )
		{
			delete v;
			return;
		}
		E15_Value * info = v->ValueS("info");
		if( !info )
		{
			delete v;
			return;
		}

		//需要写缓存数据库了
		E15_Value * v2 = new E15_Value ;
		*v2 = *info;
		dbreq.json_input = v2;
		dbreq.templateid = 401; //写money数据
		db_module->Request(0,&dbreq,0,0,0);

		do
		{
			if( net_id[1].id == 0 )
				break;
			if( net_id[2].id != 0 )
				break;
			if( !http )
				break;
			//实时资金信息推送
			cmd->receiver.id = 0;
			E15_Value * v2 = new E15_Value;
			*v2 = *info;
			http->SelfData(cmd,v2);
			return;
		} while (0);

		delete v;
		return;
	}

	if( Stock_Msg_TradingDayChange == cmd->cmd )
	{ //交易日通知
		Notify(&id,cmd,0,0,1 ); //广播给客户端
		return;
	}

	if( cmd->cmd == Stock_Msg_InstrumentList )
	{
		info->user->user_type = 1;
		E15_Debug::Printf(0,"%d [%u:%u] OnNotify::cmd=%u,len=%d\n",info->bus->N, info->base->id.h,info->base->id.l,cmd->cmd,json->Length());
		//合约列表
		E15_String s;
		if( unzip_method != cmd->zipType )
		{
			unzip_method = cmd->zipType;
			m_unzip.Method(unzip_method);
		}
		m_unzip.unzip_start(&s);
		m_unzip.unzip(json->c_str(),json->Length() );
		m_unzip.unzip_end();

		m_vt.Import(s.c_str(),s.Length() );
        //m_vt.Print();

		instrument_list_each_param p;
		p.market = cmd->status;

		E15_InstrumentImportCallback cb;
		cb.obj = &p;
		cb.on_product = (int (*)(E15_QIF_Product *,void *))do_on_product;
		cb.on_ins = (int (*)(E15_QIF_Instrument *,void *))do_on_ins;
		p.cache = m_cache;

		p.ins_list = &m_instrument_list;
		p.refresh = 0;
		p.info = info;
		p.desc = &m_desc;
        m_cache->Import(&m_vt,&cb);

		//发送给所有客户端
		if( !p.refresh )
			return;

		m_instrument_list_buffer.Reset();
		s.Reset();
		m_instrument_list.Dump(&s);
		m_zip.zip_start(&m_instrument_list_buffer);
		m_zip.zip(s.c_str(),s.Length());
		m_zip.zip_end();

		cmd->cmd = Stock_Msg_InstrumentList;
		cmd->zipType = 2;

		E15_Debug::Printf(0,"Broadcast Stock_Msg_InstrumentList,len=%ld\n",m_instrument_list_buffer.Length());
		Notify(&id,cmd,m_instrument_list_buffer.c_str(),m_instrument_list_buffer.Length(),1);

		return ;
	}

	switch( cmd->cmd )
	{
	case Stock_Msg_DiagramInfo://指标描述信息
		if( m_desc.Count() == 0 ){
            m_desc.Import(json->c_str(),json->Length());
        }

		m_diagram_info.Memcpy(json->c_str(),json->Length());
		diagram_info_zip_method = cmd->zipType;

		if( dia_json.Length() == 0 )
		{
			E15_Value v;
			E15_Value * dia = v.InsertS("dia");
			dia->Import(json->c_str(),json->Length());
			v.Json_encode(&dia_json);

			cmd->cmd = Stock_Msg_DiaConfig;
			cmd->status = 0;
			Notify(&id,cmd,dia_json.c_str(),dia_json.Length());			
		}
		return;
	case Stock_Msg_SpeedTop20:
		//E15_Debug::Printf(0,"Stock_Msg_SpeedTop20 \n");
		Notify(&id,cmd,json->c_str(),json->Length()); //涨跌幅排行，默认发送给所有客户端，不再走订阅申请
		//直接转发即可
		return;
	case Stock_Msg_DiagramGroup:
		//E15_Debug::Printf(0,"Stock_Msg_DiagramGroup \n");
		break;
	case Trade_Msg_StrategeDisplayInfo:
		E15_Debug::Printf(0,"Trade_Msg_StrategeDisplayInfo \n");
		break;
	default:
		break; //纯转发
	}

	const char * data_ptr = 0;
	const char * ins_id = 0;
	int data_len = Decode_InstrumentPreData(json->c_str(),json->Length(),&ins_id,&data_ptr);

    E15_QIF_Instrument * stock = m_cache->PeekInstrument(ins_id );
	if( !stock )
	{
		E15_Debug::Printf(0,"002 cmd->cmd = %d ,%s\n",cmd->cmd,ins_id);
		return ;
	}
	if( !stock->user_obj )
	{
		E15_Debug::Printf(0,"001 cmd->cmd = %d ,%s\n",cmd->cmd,ins_id);
		return;
	}
	InstrumentInfo * ins = (InstrumentInfo *)stock->user_obj;

	do
	{
		if( cmd->cmd != Trade_Msg_StrategeOpen2 && cmd->cmd != Trade_Msg_StrategeClose2 )
			break;
		TradeTaskRequest2 * req = 0;
		const char * id = GetInstrumentAndData(json->c_str(),json->Length(),(const char **)&req);

		TradeDisplayInfo display_info;
		TradeDisplayInfo * trade_info = &display_info;
		trade_info->direct = req->uuid.Direct;
		trade_info->volume = req->volume;
		trade_info->price = req->strategy_price;
		trade_info->open_close = cmd->cmd == Trade_Msg_StrategeOpen2 ? 1 : 0;
		trade_info->datetime.uuid = req->tick_seq.uuid;
		trade_info->dia_type = cmd->receiver.h;
		trade_info->dia_seq.uuid = req->dia_seq.uuid;
		trade_info->taskId =  req->uuid;

		E15_Value * json_input = new E15_Value;

		json_input->SetSS("ins",id);
		json_input->SetSI("day",req->tick_seq.day);
		json_input->SetSI("openclose",trade_info->open_close);
		json_input->InsertS("id1")->SetInt64(req->uuid.id_arr[0]);
		json_input->InsertS("id2")->SetInt64(req->uuid.id_arr[1]);
		json_input->InsertS("id3")->SetInt64(req->uuid.id_arr[2]);
		E15_Value * sig = json_input->InsertS("sig");
		sig->Init(E15_Value::Value_STRING);
		sig->GetString()->Memcpy( (char *)trade_info,sizeof(TradeDisplayInfo));

		dbreq.json_input = json_input;
		dbreq.templateid = 102; //写dia数据
		db_module->Request(0,&dbreq,0,0,0);
	} while (0);
	

	// do
	// {
	// 	//缓存交易信号数据
	// 	if( Trade_Msg_StrategeDisplayInfo != cmd->cmd )
	// 		break;
	// 	TradeDisplayInfo * info = (TradeDisplayInfo*)data_ptr;

	// 	E15_Value * json_input = new E15_Value;

	// 	json_input->SetSS("ins",ins_id);
	// 	json_input->SetSI("day",info->datetime.day);
	// 	json_input->SetSI("openclose",info->open_close);
	// 	json_input->InsertS("id1")->SetInt64(info->taskId.id_arr[0]);
	// 	json_input->InsertS("id2")->SetInt64(info->taskId.id_arr[1]);
	// 	json_input->InsertS("id3")->SetInt64(info->taskId.id_arr[2]);
	// 	E15_Value * sig = json_input->InsertS("sig");
	// 	sig->Init(E15_Value::Value_STRING);
	// 	sig->GetString()->Memcpy(data_ptr,data_len);

	// 	dbreq.json_input = json_input;
	// 	dbreq.templateid = 102; //写dia数据
	// 	db_module->Request(0,&dbreq,0,0,0);
	// }while(0);
	do
	{
		//缓存已完成的图表数据
		if( Stock_Msg_DiagramGroup != cmd->cmd )
			break;

		m_unzip.Method(2);
		m_unzip_buffer.Reset();
		m_unzip.unzip_start(&m_unzip_buffer);

		m_unzip.unzip(data_ptr,data_len);
		m_unzip.unzip_end();
		//
		m_vt.Import(m_unzip_buffer.c_str(),m_unzip_buffer.Length());

		E15_Value * dia =  m_vt.ValueS("dia");
		if( !dia )
			break;
		//获取时间戳
		E15_Value * v = m_vt.ValueS("depth");
		if( !v )
			break ;
		E15_String * s = v->GetString();
		if( !s )
			break ;
		if( s->Length() < (sizeof(MarketDepthBase2) + sizeof(MarketDepthFix)) )
			break ;
		const char * ptr = s->c_str();
		if( ((MarketDepthBase2*)ptr)->nActionDay > g_dia_day)
			g_dia_day = ((MarketDepthBase2*)ptr)->nActionDay;

		dia_finish.Reset();
		DiagramCallbackInfo cb;
		cb.ins = ins;
		cb.dia_finish = &dia_finish;
		cb.cnt = 0;
		//数据准备
		dia->each((int (*)(E15_Key * key,E15_Value * info,void *) )client_handler_diagram_item, &cb );
		if( cb.cnt < 1 )
			break;

		//需要写缓存数据库了
		E15_Value * json_input = new E15_Value;
		json_input->SetSS("ins",ins_id);
		json_input->SetSI("day",((MarketDepthBase2*)ptr)->nActionDay);
		json_input->SetSI("nTime",((MarketDepthBase2*)ptr)->nTime);
		E15_String  *history_json = json_input->SetSS("dia","")->GetString();
		dia_finish.Dump(history_json);

		dbreq.json_input = json_input;
		dbreq.templateid = 101; //写dia数据
		db_module->Request(0,&dbreq,0,0,0);
	}while(0);

	//首先看看是否全部订阅
	//然后看看个性订阅
	do
	{
		if( ins->m_subscribe_hash->Count() > 0 )
			break;

		if( m_subscribe_all->Count() > 0 )
			break;
		return ;
	}while(0);

	forward_param param;
	param.mgr = this;
	param.json = json;
	param.cmd = cmd;
	ins->m_subscribe_hash->each( (int (*)(unsigned long ,unsigned long ,unsigned long ,void * ,void * p))do_forward,&param);
	m_subscribe_all->each((int (*)(unsigned long ,unsigned long ,unsigned long ,void * ,void * p))do_forward,&param);
}

void Client_Mgr::OnSelfCall(E15_ServiceInfo * info,E15_ServiceCmd * cmd,E15_Object *  obj)
{
	//订阅指定合约，取消订阅指定合约，获取历史数据
	if( !http )
		return;

	if( !info->user->user_obj)
		info->user->user_obj = self_obj;

	switch(cmd->cmd)
	{
	case Stock_Msg_QryInstrument:
	{
		E15_Value * v = new E15_Value;
		*v = m_instrument_list;
		cmd->receiver.id = cmd->sender.id;
		http->SelfData(cmd,v);
	}
		break;
	case Stock_Msg_QryDiagramList:
	{
		E15_Value * v = new E15_Value;
		v->Json_decode(dia_json.c_str(),dia_json.Length());
		cmd->receiver.id = cmd->sender.id;
		http->SelfData(cmd,v);
	}
		break;
	case Stock_Msg_DiagramHistoryReq:
	{
		E15_String * s = (E15_String *)obj;
		E15_String * json = new E15_String;
		*json = *s;
		HandleReqHistory(info,cmd,json,http);
		delete json;
	}
		break;
	case Stock_Msg_StrategyTestStartPush:
		if( net_id[2].id == 0 )
			break; //历史tick服务器不在线，无法回测
		if( net_id[1].id != 0 )
			break;//实时tick服务器在线，运行在正式模式，不支持回测

		//首先停止其他任务
		{
			E15_ServiceCmd tempcmd;
			tempcmd.cmd = Stock_Msg_StrategyTestStopPush;
			Request(&net_id[2],&tempcmd,(const E15_String *)0);

			//图表服务器
			if( net_id[3].id != 0 )
				Request(&net_id[3],&tempcmd,(const E15_String *)0);
			//策略服务器
			if( net_id[4].id != 0 )
				Request(&net_id[4],&tempcmd,(const E15_String *)0);
		}

		//开始测试
		if( net_id[4].id == 0 )
			break;
		
		//图表，策略，历史行情
		Request(&net_id[4],cmd,(E15_String *)obj);
		//首先给策略服务器发送开始测试指令
		break;
	case Stock_Msg_StrategyTestStopPush:
		//历史行情，图表，策略
		if( net_id[2].id != 0 )
			Request(&net_id[2],cmd,(const E15_String *)0);
		if( net_id[3].id != 0 )
			Request(&net_id[3],cmd,(const E15_String *)0);
		if( net_id[4].id != 0 )
			Request(&net_id[4],cmd,(const E15_String *)0);	
		break;
	case Stock_Msg_StrategyTestSetSpeed:
		if( net_id[2].id == 0 )
			break;
		Request(&net_id[2],cmd,(E15_String *)obj);
		break;	
	case Stock_Msg_StrategyTestRange:
		if( net_id[2].id == 0 )
			break;
		Request(&net_id[2],cmd,(E15_String *)obj);	
		break;
	default:
		break;
	}
}

extern E15_Socket * g_socket ;

void Client_Mgr::OnStart(E15_ServiceBus * self_info)
{
	if( !http )
		return;

	http->OnServiceStart(this,self_info);
}

int client_handler_diagram_item(E15_Key * key,E15_Value * info,DiagramCallbackInfo * cb)
{
	unsigned int parent_index = info->BaseS("pi");
	unsigned int type_index = info->BaseS("di");

	E15_Value * v = info->ValueS("data");
	if( !v )
		return 0;

	E15_String * s = info->ValueS("data")->GetString();
	unsigned int len = s->Length();
	const char * ptr = s->c_str();

	if( parent_index == (unsigned int)0) //这个是数据
	{
		if( len < sizeof(DiaDataBase) )
			return 0;
		DiaDataBase * base = (DiaDataBase*)ptr;
		if( base->_state != 2 )
			return 0;
		cb->dia_finish->InsertAt(-1)->SetRef(info);
		cb->cnt++;
		return 0;
	}

	//目前tag一定是完成状态,且跟随主数据
	cb->dia_finish->InsertAt(-1)->SetRef(info);
	cb->cnt++;
	return 0;
}
