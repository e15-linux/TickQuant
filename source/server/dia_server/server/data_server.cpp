#include <stdio.h>
#include <unistd.h>
#include <stdlib.h>
#include <time.h>
#include <string.h>

#include "E15_debug.h"
#include "E15_file.h"
#include "E15_system.h"
#include "E15_http_embed.h"

#include "data_server.h"

#include "E15_ini.h"

#include "data_triger.h"
#include "data_history.h"

#include "stock_msg.h"
#include "stock_data.h"

#include "dia_base.h"
#include "instrument_mgr.h"

#include "ins_handler.h"
#include "ins.h"


Data_Server * g_server = 0;

int on_product_type_item(const char * keyname,E15_String * raw,void * p)
{
	int type = raw->ToInt();
	if( type < 0 )
		return 0;
	if( type > 255 )
		return 0;

	((char *)p)[type] = 1;
	return 0;
}

Data_Server::Data_Server()
{
	m_subscribe_all = new E15_Intmap;
	m_cache = Create_E15_InstrumentCache();

	m_dia = CreateDiaModule();

	m_handler_cnt = 0;

	m_ins_dispatch = 0;
	m_ins_handler = 0;
	m_ins_refresh = 0;

	m_store_dia = 0;
	m_ins_cnt = 0;
	m_ins_finish = 0;
	m_store = new Data_StoreHandler;

	m_zip.Method("zstd");
	m_trigers = 0;
	stop_flag = 0;

	m_role.Read("../ini/interface.ini");
	memset(product_type_enable,0,sizeof(product_type_enable));
	product_type_enable[1] = 1;
	m_role.SetSection("types");
	m_role.Each( on_product_type_item,product_type_enable);

	m_role.SetSection("role");
}

Data_Server::~Data_Server()
{
	m_dia->Stop();
	if( m_ins_dispatch )
		m_ins_dispatch->Stop();

	delete m_ins_dispatch;
	delete m_ins_handler;

	ClearTimer(&m_w_timer);
	if( m_store_dia )
		m_store_dia->Stop();

	if( m_trigers )
	for(unsigned int i=0; i< m_handler_cnt; i++)
	{
		delete m_trigers[i]->triger;
		delete m_trigers[i]->history;

		delete m_trigers[i];
	}

	delete []m_trigers;

	delete m_store_dia;
	delete m_store;

	delete m_subscribe_all;
	delete m_cache;

	delete m_dia;

}


extern E15_HttpEmbed * g_http;
extern E15_Socket *    g_sock;

void Data_Server::OnStart(E15_ServiceBus * self_info)
{
	if( !g_http )
		return;
	E15_String http_ini;
	E15_String gw_ini;
	E15_String path;
	E15_SystemApi::ExePath(&path);

	http_ini.Sprintf("%s/ini/http.ini",path.c_str());
	gw_ini.Sprintf("%s/ini/http.ini",path.c_str());
	g_http->OnServiceStart(this,self_info);
}

int Data_Server::OnOpen(E15_ServiceInfo * info,E15_String *&  json)
{
	E15_Debug::Printf(0,"[%x:%x] (N=%u,name=%s:role=%s) 上线\n",info->base->id.h,info->base->id.l,info->bus->N,info->bus->name,info->bus->role);
	E15_Debug::Log(0,"[%x:%x] (N=%u,name=%s:role=%s) 上线\n",info->base->id.h,info->base->id.l,info->bus->N,info->bus->name,info->bus->role);
	//有行情服务器或者指标订阅客户端

	info->user->user_obj = new E15_Strmap;
	E15_ServiceCmd  cmd;
	do
	{
		if( info->bus->N == 0 )
			break;
		const char * role_type = m_role.ReadString(info->bus->role,0 );	
		if( !role_type )
			break;
		if( strcmp(role_type ,"行情" ) == 0 )
		{
			cmd.cmd = Stock_Msg_SubscribeAll;
			Request(&info->base->id,&cmd,0,0);			
			info->user->user_type = 1;
			quote_net_id.id = info->base->id.id;
			return 1;
		}
		if( strcmp(role_type ,"历史" ) == 0 )
		{
			history_net_id.id = info->base->id.id;
			info->user->user_type = 2;
			return 1;
		}
		else if( strcmp(role_type ,"代理" ) == 0 )
		{
			proxy_net_id.id = info->base->id.id;
			info->user->user_type = 3;
			m_all_lock.Lock();
			m_subscribe_all->SetAt2(info,info->base->id.h,info->base->id.l);
			m_all_lock.Unlock();
			proxy_net_id.id = info->base->id.id;
			break;
		}
		info->user->user_type = 4;
	} while (0);

	//首先合约描述信息
	if( m_instrument_list_buffer.Length() > 0)
	{
		cmd.cmd = Stock_Msg_InstrumentList;
		cmd.zipType = 2;
		E15_Debug::Printf(0,"Send Stock_Msg_InstrumentList to [%x:%x],len=%ld\n",info->base->id.h,info->base->id.l,m_instrument_list_buffer.Length());
		Notify(&info->base->id,&cmd,m_instrument_list_buffer.c_str(),m_instrument_list_buffer.Length(),1);
	}

	if( json->Equal("subscribe_all") )
	{
		E15_Debug::Printf(0,"%s 订阅所有股票行情\n",info->bus->name);
		E15_Debug::Log(0,"%s 订阅所有股票行情\n",info->bus->name);
		m_all_lock.Lock();
		m_subscribe_all->SetAt2(info,info->base->id.h,info->base->id.l);
		m_all_lock.Unlock();
		return 1;
	}

	return 1;
}


int del_subscribe_item(const char * ins_id,unsigned long ukey,E15_ServiceInfo * info,E15_InstrumentCache * cache)
{
	E15_QIF_Instrument * data = cache->PeekInstrument(ins_id);
	if( !data )
		return 0;
	if( !data->user_obj )
		return 0;

	((DiaInstrumentObjs *)data->user_obj)->m_subscribe_hash->Remove2(info->base->id.h,info->base->id.l);

	return 0;
}

int Data_Server::OnClose(E15_ServiceInfo * info)
{
	E15_Debug::Printf(0,"[%x:%x] (N=%u,name=%s:role=%s) 下线\n",info->base->id.h,info->base->id.l,info->bus->N,info->bus->name,info->bus->role);
	E15_Debug::Log(0,"[%x:%x] (N=%u,name=%s:role=%s) 下线\n",info->base->id.h,info->base->id.l,info->bus->N,info->bus->name,info->bus->role);

	//首先删除可能的订阅标记
	E15_Strmap * subscribe_list = (E15_Strmap * )info->user->user_obj;
	if( info->bus->N != 0 )
	{
		if( info->base->id.id == proxy_net_id.id )
			proxy_net_id.id = 0;
		else if( info->base->id.id == history_net_id.id )
			history_net_id.id = 0;
		else if( info->base->id.id == quote_net_id.id )
			quote_net_id.id = 0;

		delete subscribe_list;
		info->user->user_obj = 0;
		return -1;
	}
	m_all_lock.Lock();
	m_subscribe_all->Remove2(info->base->id.h,info->base->id.l); //特殊标记
	m_all_lock.Unlock();
	//从合约列表中删除个性订阅
	subscribe_list->each((int (*)(const char * ,unsigned long ,void * ,void * ))del_subscribe_item,m_cache);

	delete subscribe_list;
	info->user->user_obj = 0;
	return -1;
}

int Data_Server::HandleSubscribeById(E15_ServiceInfo * info,E15_ServiceCmd * cmd,E15_String *&  json)
{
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

	int i;
	E15_String * s;
	DiaInstrumentObjs * pMdInfo;
	E15_Strmap * subscribe_list = (E15_Strmap * )info->user->user_obj;
	E15_QIF_Instrument * data;

	for( i=0; i<c; i++ )
	{
		s = sa->At(i);
		data = m_cache->PeekInstrument(s->c_str() );
		if( !data )
			continue;
		if( !data->data )
			continue;

		pMdInfo = (DiaInstrumentObjs *)data->data;
		if(cmd->cmd == Stock_Msg_UnSubscribeById ) //取消订阅
		{
			E15_Debug::Printf(0,"[%x:%x] 取消订阅 %s\n",info->base->id.h,info->base->id.l,s->c_str() );
			pMdInfo->m_subscribe_hash->Remove2(info->base->id.h,info->base->id.l);
			subscribe_list->RemoveS(s->c_str() );
		}
		else
		{
			E15_Debug::Printf(0,"[%x:%x] 开始订阅 %s\n",info->base->id.h,info->base->id.l,s->c_str() );
			pMdInfo->m_subscribe_hash->SetAt2(info,info->base->id.h,info->base->id.l);
			subscribe_list->SetAtS(info,s->c_str() );
		}
	}
	return c;
}

void Data_Server::HandleSubscribeAll(E15_ServiceInfo * info,E15_ServiceCmd * cmd,E15_String *&  json)
{
	E15_Debug::Printf(0,"HandleSubscribeAll::cmd=%u\n",cmd->cmd);
	//从合约列表中删除订阅(个别的)
	//无论是订阅还是取消，都应该把个别订阅的先取消，避免重复
	E15_Strmap * subscribe_list = (E15_Strmap * )info->user->user_obj;
	subscribe_list->each((int (*)(const char * ,unsigned long ,void * ,void * ))del_subscribe_item,m_cache);

	m_all_lock.Lock();
	if(cmd->cmd == Stock_Msg_UnSubscribeAll ) //取消
		m_subscribe_all->Remove2(info->base->id.h,info->base->id.l); //特殊标记
	else
		m_subscribe_all->SetAt2(info,info->base->id.h,info->base->id.l);
	m_all_lock.Unlock();
}

void Data_Server::OnRequest(E15_ServiceInfo * info,E15_ServiceCmd * cmd,E15_String *&  json)
{
	//订阅指定合约，取消订阅指定合约，获取历史数据
	E15_Debug::Printf(0,"OnRequest::cmd=%u,len=%d\n",cmd->cmd,json->Length());
	switch(cmd->cmd)
	{
	case Stock_Msg_QryDiagramList:
	//再发送指标描述信息
	{
		E15_ServiceCmd notify;
		notify.cmd = Stock_Msg_DiagramInfo; //指标描述信息
		notify.status = 0;
		notify.zipType = 0;
		
		E15_String * dia_info = m_dia->DiaInfo();

		E15_Debug::Printf(0,"[%x:%x] 发送指标描述信息 to (N=%u,name=%s:role=%s) len = %ld\n",info->base->id.h,info->base->id.l,info->bus->N,info->bus->name,info->bus->role,dia_info->Length());

		Notify(&info->base->id,&notify,dia_info->c_str(),dia_info->Length(),1);	
	}
		break;
	case Stock_Msg_SubscribeAll://订阅所有合约订阅
	case Stock_Msg_UnSubscribeAll://取消所有合约订阅
		HandleSubscribeAll(info,cmd,json);
		break;
	case Stock_Msg_SubscribeById: //取消指定合约的订阅
	case Stock_Msg_UnSubscribeById: //订阅指定合约
		HandleSubscribeById(info,cmd,json);
		break;
	case Stock_Msg_StrategyTestStartPush:
		//清理本地缓存数据
		stop_flag = 0;
		{
			task_req_user.id = info->base->id.id;
			E15_StringArray id_list;
			id_list.Split(json->c_str(),  ',' , 1);
			int cnt = id_list.Size();
			for( int i=0; i< cnt; i++ )
			{
				const char * id = id_list.At(i)->c_str();
				E15_QIF_Instrument * ins = m_cache->PeekInstrument(id);
				if( ins )
				{
					m_dia->InitInstrument( ((DiaInstrumentObjs*)ins->data)->bundle );
				}
			}
		}
		//转发给
		if( history_net_id.id != 0 )
		{
			Request(&history_net_id,cmd,json);
		}
		break;
	case Stock_Msg_StrategyTestStopPush:
		stop_flag = 1;
		break;
	case Stock_Msg_DiaSet:
		ReConfig(json);
		break;
	default:
		break;
	}

	Response(&info->base->id,cmd,json);
}

void Data_Server::OnResponse(E15_ServiceInfo * info,E15_ServiceCmd * cmd,E15_String *&  json)
{
	E15_Debug::Log(0,"[%x:%x] 响应(cmd=%u,seq=%u,status=%d)\n",info->base->id.h,info->base->id.l,cmd->cmd,cmd->seq,cmd->status);
}

void DelDiagramDataTriger(DiagramDataTriger * mgr)
{
	delete mgr;
}

struct Forward_Params
{
	E15_Service * server;
	E15_ServiceCmd * cmd;
	E15_String * json;
};

int forward_Other_Data(unsigned long key1,unsigned long key2, unsigned long key3,void * value,Forward_Params * p)
{
	E15_Id id;
	id.h = key1;
	id.l = key2;


	p->server->Notify(&id,p->cmd,p->json->c_str(),p->json->Length(),0);

	return 0;
}


int do_flush_cache(E15_QIF_Instrument * stock, E15_Dispatch ** m_dispatch)
{
//fuck
	return 0;
}

int do_init_ins_dia(E15_QIF_Instrument * ins,void * obj)
{
	((DiaModule *)obj)->InitInstrument( ((DiaInstrumentObjs*)ins->data)->bundle);
	return 0;
}

void Data_Server::ReConfig(E15_String * json)
{
	m_dia->Stop();
	delete m_dia;

	E15_Value dia_json;
	dia_json.Import(json->c_str(),json->Length());
	m_dia = CreateDiaModule();
	m_dia->Init(&dia_json,m_handler_cnt);

	E15_String * dia_info = m_dia->DiaInfo();

	type_map.Import(dia_info->c_str(),dia_info->Length() );
	m_dia->MapDriver(&type_map);
	m_dia->Start();

	//初始化合约
	//int (*)(E15_QIF_Instrument * ins,void * obj),void * callback_obj
	m_cache->Each(do_init_ins_dia,m_dia);
}

void Data_Server::OnSelfCall(E15_ServiceInfo * info,E15_ServiceCmd * cmd,E15_Object * o)
{
	E15_String * json = (E15_String *)o;
	switch( cmd->cmd )
	{
	case DataServer_Msg_InsBegin:
		//有%条合约
		m_ins_cnt += cmd->status;
		E15_Debug::Printf(0,"%lu 条合约处理器 等待初始化\n",m_ins_cnt);
		break;
	case DataServer_Msg_Product:
		OnNewProduct(cmd->status,json);
		break;
	case DataServer_Msg_Instrument:
		OnNewInstrument(cmd->status,json);//自己发给自己的消息,合约信息
		break;
	case DataServer_Msg_InsFinish:
		
		if( m_ins_finish >= m_ins_cnt )
		{
			E15_Debug::Printf(0,"合约初始化完成(%lu 条),进入正式工作模式\n",m_ins_cnt);
			//m_cache->PrintInstrument();
			m_ins_finish = 0;
			m_ins_cnt = 0;

			OnFinishInstrument(cmd->status);
		}
		break;
	case DataServer_Msg_InsFinish2: //合约初始化完成消息
		m_ins_finish ++;
		if( m_ins_finish >= m_ins_cnt )
		{
			E15_Debug::Printf(0,"合约初始化完成(%lu 条),进入正式工作模式\n",m_ins_cnt);
			m_ins_finish = 0;
			m_ins_cnt = 0;
			OnFinishInstrument(cmd->status);
			break;
		}
		if( (m_ins_finish & 63) == 0 )
		{
			double progress = m_ins_finish*100;
			progress /= (m_ins_cnt+1);
			E15_Debug::Printf(0,"合约初始化完成 %4.2lf%%  [%u/%u] ,msgid=%d\n",progress,m_ins_finish ,m_ins_cnt,cmd->cmd);
		}
		break;
	case DataServer_Msg_DiaConfig:
		ReConfig(json);
	case DataServer_Msg_DiaList:
	{
		if( !g_http )
			break;
		E15_String * dia_info = m_dia->DiaInfo();
		E15_Value * v = new E15_Value;
		v->Import(dia_info->c_str(),dia_info->Length());
		cmd->receiver.id = cmd->sender.id;
		g_http->SelfData(cmd,v);
	}
		break;
	default:
		return ;
	}
}

extern int g_force_realtime ;

int notify_forward(unsigned long key1,unsigned long key2, unsigned long key3,void * value,ForwardDatas * t)
{
	t->id.h = key1;
	t->id.l = key2;

	g_server->Notify(&t->id,t->cmd,t->s->c_str(),t->s->Length(),1);
	return 0;
}

void Data_Server::OnNotify(E15_ServiceInfo * info,E15_ServiceCmd * cmd,E15_String *&  json)
{
	if( info->bus->N == 0 )
		return;
	if( cmd->cmd == Stock_Msg_StrategyTestFinish )
	{
		if( proxy_net_id.id != 0 )
			Notify(&proxy_net_id,cmd,json,1);
		return;
	}
	if( cmd->cmd == Stock_Msg_InstrumentList )
	{
		//合约列表
		//先转发给其他节点
		E15_Id rid (0x3,0);
		Notify(&rid,cmd,json->c_str(),json->Length(),1 );

		//再交给自己处理
		E15_String * ins_data = json;
		json = 0;
		m_ins_dispatch->Push(0,0,1,cmd->zipType,ins_data); //交给子线程处理，避免主线程阻塞

		return ;
	}

	if( Stock_Msg_TradingDayChange == cmd->cmd )
	{ //交易日通知
		if( cmd->receiver.h != 0 && cmd->receiver.l != 0  )
			return ;

		cmd->receiver.h = -1;
		cmd->receiver.l = -1;
		DoNotifyTradingDay( cmd);
		return;
	}
	if (Stock_Msg_ProductStatus == cmd->cmd )
	{
		ForwardDatas fdata;
		fdata.cmd = cmd;
		fdata.s = json;
		m_all_lock.Lock();
		m_subscribe_all->each((int (*)(unsigned long ,unsigned long , unsigned long ,void * ,void * ))notify_forward, &fdata);
		m_all_lock.Unlock();

		const char * ptr = json->c_str();
		TradeStatus * status = (TradeStatus *)ptr;

		const char * id = ptr + sizeof(TradeStatus);
		E15_QIF_Product * p = m_cache->PeekProduct(id);
		if( !p )
			return;
		E15_QIF_Instrument * ins = (E15_QIF_Instrument *)p->instruments->Head(0);
		while( ins )
		{
			m_dia->OnInstrumentStatus( ((DiaInstrumentObjs *)ins->data)->bundle,ins->nick_id,status);
			ins = (E15_QIF_Instrument *)ins->Next();
		}
		return;
	}
	if ( Stock_Msg_InstrumentStatus == cmd->cmd )
	{
		ForwardDatas fdata;
		fdata.cmd = cmd;
		fdata.s = json;
		m_all_lock.Lock();
		m_subscribe_all->each((int (*)(unsigned long ,unsigned long , unsigned long ,void * ,void * ))notify_forward, &fdata);
		m_all_lock.Unlock();

		const char * ptr = json->c_str();
		TradeStatus * status = (TradeStatus *)ptr;

		const char * id = ptr + sizeof(TradeStatus);
		E15_QIF_Instrument * ins = m_cache->PeekInstrument( id );
		if( !ins )
			return ;

		m_dia->OnInstrumentStatus( ((DiaInstrumentObjs *)ins->data)->bundle,id,status);
		return ;
	}

	//只处理深度行情数据
	if( Stock_Msg_DepthMarket != cmd->cmd )
		return ;
	if( m_ins_finish < m_ins_cnt )
		return ; //初始化未完成，系统繁忙，不能处理数据，避免堆积

	if( stop_flag )
		return;
	const char * id = GetInstrumentByData( json->c_str(),json->Length() );

	E15_QIF_Instrument * ins = m_cache->PeekInstrument( id );
	if( !ins )
		return ;
	
	if( product_type_enable[ins->product->base.type&0xff] == 0 )
	{
		return;
	}

	if( !ins->data )
		return ;

	if( !cmd->zipType )
	{
		m_dia->OnTick( ((DiaInstrumentObjs *)ins->data)->bundle,json,0);
		return ;
	}

	m_dia->OnZipTick( ((DiaInstrumentObjs *)ins->data)->bundle,json,cmd->zipType,1 - g_force_realtime);
}

void Data_Server::DoNotifyTradingDay(E15_ServiceCmd * cmd )
{
	E15_Id rid (0x3,0);
	Notify(&rid,cmd,0,0,1 );
}

int notify_AnalyseResult(unsigned long key1,unsigned long key2, unsigned long key3,void * value,TrigerDatas * t)
{
	t->id.h = key1;
	t->id.l = key2;

	g_server->Notify(&t->id,&t->m_cmd,t->m_buffer_zip.c_str(),t->m_buffer_zip.Length(),1);
	return 0;
}

void Data_Server::DoNotify(int idx,DiaInstrumentObjs * iObj ,int history_flag )
{
	int c = m_subscribe_all->Count();
	c += iObj->m_subscribe_hash->Count();
	if( c < 1 )
		return ;

	m_trigers[idx]->m_buffer_zip.Reset();
	SerializeWithInstrumentID(&m_trigers[idx]->m_buffer_zip,iObj->ins->nick_id,0);

    //这里启动压缩，避免数据过大造成网络壅塞
	m_trigers[idx]->m_buffer_data.Reset();
    iObj->m_vt.Dump(&m_trigers[idx]->m_buffer_data);
    m_trigers[idx]->m_zip.zip_start(&m_trigers[idx]->m_buffer_zip);
    m_trigers[idx]->m_zip.zip(m_trigers[idx]->m_buffer_data.c_str(),m_trigers[idx]->m_buffer_data.Length());
    m_trigers[idx]->m_zip.zip_end();

    //启动转发
    m_trigers[idx]->m_cmd.sender.h = iObj->ins->product->master->info->base->ExpireDate;
    m_trigers[idx]->m_cmd.sender.l = iObj->ins->product->master->info->base->ExpireDate;
    m_trigers[idx]->m_cmd.status = history_flag;
	m_trigers[idx]->m_cmd.zipType = 2;
    //m_subscribe_all非线程安全
    m_all_lock.Lock();
	m_subscribe_all->each((int (*)(unsigned long ,unsigned long , unsigned long ,void * ,void * ))notify_AnalyseResult, m_trigers[idx]);
	m_all_lock.Unlock();

	iObj->m_subscribe_hash->each((int (*)(unsigned long ,unsigned long , unsigned long ,void * ,void * ))notify_AnalyseResult, m_trigers[idx]);
}


int Data_Server::Start(E15_Socket * sock,const char * engine_ini,int save_flag,int handler_cnt,const char * dia_ini)
{
	m_handler_cnt = m_dia->Init(handler_cnt,nullptr,dia_ini);

	E15_String * dia_info = m_dia->DiaInfo();

	type_map.Import(dia_info->c_str(),dia_info->Length() );
	m_dia->MapDriver(&type_map);

	m_trigers = new TrigerDatas*[m_handler_cnt];

	for( unsigned int i= 0; i< m_handler_cnt; i++)
	{
		m_trigers[i] = new TrigerDatas;
		m_trigers[i]->triger = new DiagramDataTriger(i);
		m_trigers[i]->history = new DiagramDataHistory(i);

	    m_trigers[i]->m_cmd.cmd = Stock_Msg_DiagramGroup;

		m_trigers[i]->m_zip.Method("zstd");
	}

	if( save_flag )
	{
		m_store_dia = new E15_Dispatch;
		m_store_dia->Start(m_store,"图表数据存储");
	}
	m_store->InitStore( engine_ini,save_flag ,m_handler_cnt);
	E15_Debug::Printf(0,"******* 当前启用 %d 个线程处理数据\n",m_handler_cnt);

	m_ins_dispatch = new E15_Dispatch;
	m_ins_handler = new MarketInstrumentsHandler;

	m_ins_dispatch->Start(m_ins_handler,"合约列表处理");
	m_dia->Start();

	if( save_flag )
	{
		//开启写数据库定时器（每分钟60000ms）
		E15_ServiceCmd tc;
		SetTimer(0, 0, 60000, &m_w_timer, &tc, 0);
	}

	E15_Service::Start(sock,"../ini/server.ini");
	return 1;
}

void Data_Server::OnNewProduct(int market,E15_String *& json)
{
	const char * id = 0;
	const char * data_ptr = 0;
	int data_len = Decode_InstrumentPreData(json->c_str(),json->Length(),&id,&data_ptr);
	m_info.Import(data_ptr,data_len);

	int type = m_info.BaseS("pt");
	if( product_type_enable[type] == 0 )
		return;

	E15_QIF_Product * pro = m_cache->ImportProduct(id,&m_info);
	if( !pro )
		return ;

	E15_Value * vt = m_ins_list.InsertS(id);
	E15_Value * pi = vt->InsertS("pi");
	*pi = m_info;
}

void Data_Server::OnNewInstrument(int market,E15_String *& json)
{
	const char * id = 0;
	const char * data_ptr = 0;	
	E15_QIF_Instrument * stock = 0;
	const char * pid = 0;
	do
	{

		int data_len = Decode_InstrumentPreData(json->c_str(),json->Length(),&id,&data_ptr);
		m_info.Import(data_ptr,data_len);
		pid = m_info.BytesS("p",0);
		if( !pid )
			break;
		E15_QIF_Product * pro = m_cache->PeekProduct(pid);
		if( !pro )
			break;
		if( product_type_enable[pro->base.type] == 0 )
			break;
		
		stock = m_cache->Import(pro,id,&m_info);
		if( !stock )
			break;
		if( stock->data )
		{
			m_ins_finish ++;
			m_ins_refresh = 1;

			E15_Value * vt = m_ins_list.ValueS(pid);
			if( !vt )
				return ;

			vt = vt->ValueS("ins");
			if( !vt )
				return ;

			vt = vt->ValueS(id);
			if( !vt )
				return ;
			*vt = m_info;

			return ;
		}
	}while(0);

	if( !stock )
	{
		m_ins_finish ++;
		return ;
	}
	m_ins_refresh = 1;
	if( !stock->product->master->data )
	{
		DiaInstrumentObjs * iObj = new DiaInstrumentObjs;
		//虚拟的主连
		iObj->ins = stock->product->master;
		iObj->index = E15_Key::HashString(stock->product->master->nick_id,0) & (g_server->m_handler_cnt -1);
		iObj->bundle->ins = iObj->ins;
		iObj->bundle->triger = m_trigers[iObj->index]->triger;
		iObj->bundle->history = m_trigers[iObj->index]->history;

		stock->product->master->SetData(iObj,(void (*)(void *) )DeleteDiaInstrumentObjs);
		m_dia->InitInstrument(iObj->bundle);
	}

	DiaInstrumentObjs * iObj = new DiaInstrumentObjs;
	iObj->ins = stock;
	iObj->index = E15_Key::HashString(id,0) & (g_server->m_handler_cnt -1);

	iObj->bundle->ins = iObj->ins;
	iObj->bundle->triger = m_trigers[iObj->index]->triger;
	iObj->bundle->history = m_trigers[iObj->index]->history;
	//绑定stock与mgr关系
	stock->SetData(iObj,(void (*)(void *) )DeleteDiaInstrumentObjs);
	m_dia->InitInstrument(iObj->bundle);
	//本地缓存列表

	E15_Value * vt = m_ins_list.ValueS(pid);
	if( !vt )
		return ;
	vt = vt->InsertS("ins");
	vt = vt->InsertS(id);
	*vt = m_info;

}

//InitInstrument(E15_ContractInfo * info,void * user_data,DiaTriger * triger)

void Data_Server::OnFinishInstrument(int save_file)
{
	if( !m_ins_refresh)
		return;

	m_ins_refresh = 0;

	m_instrument_list_buffer.Reset();

	E15_String s;
	m_ins_list.Dump(&s);
	m_zip.zip_start(&g_server->m_instrument_list_buffer);
	m_zip.zip(s.c_str(),s.Length());
	m_zip.zip_end();

	if( m_instrument_list_buffer.Length() == 0)
		return;

	E15_ServiceCmd cmd;
	cmd.cmd = Stock_Msg_InstrumentList;
	cmd.zipType = 2;
	E15_Id id;
	id.l = 0; //广播
	id.h = 0x3; //广播

	E15_Debug::Printf(0,"Broadcast Stock_Msg_InstrumentList,len=%ld\n",m_instrument_list_buffer.Length());
	Notify(&id,&cmd,m_instrument_list_buffer.c_str(),m_instrument_list_buffer.Length(),1);
}

static E15_Id l_store_flush_timer_sender(1,0);

void Data_Server::OnTimer(E15_ServiceInfo * info,E15_TimerInfo*ti,E15_ServiceCmd * cmd,E15_String *& data)
{
	m_store_dia->Push(&l_store_flush_timer_sender,0,0,0,0);

    if( m_ins_finish != 0 )
            return;
    if( m_ins_cnt != 0 )
            return;
    m_cache->Each( (int (*)(E15_QIF_Instrument *, void *))do_flush_cache,0);
}
