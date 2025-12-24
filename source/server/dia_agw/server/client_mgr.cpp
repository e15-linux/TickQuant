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

#include "stock_msg.h"
#include "stock_data.h"

#include "instrument.h"
#include "instrument_mgr.h"
Client_Mgr * g_server = 0;

inline void do_load_file(E15_Stream * st,const char * file,E15_String * buffer)
{
	int ret;

	int h = E15_FileApi::Open(file, E15_F_READ|E15_F_BIN, 00600);
	if( h < 0 )
		return;
	st->Attach(h);
	char buff[1024];
	do
	{
		ret = st->Read(buff, 1024);
		if( ret <= 0 )
			return;
		buffer->Memcat(buff, ret);
	}while(ret >= 1024);
	st->Detach();
	E15_FileApi::Close(h);
}


Client_Mgr::Client_Mgr()
{
	m_subscribe_all = new E15_Intmap;
	m_cache = Create_E15_InstrumentCache();
	m_forward_cnt = 0;
	m_zip.Method("zstd");
	unzip_method = 1;
	E15_Stream st;

	do_load_file(&st,"../ini/dia.json",&dia_json);

	do_load_file(&st,"../ini/addr.lan.json",&addr_json.lan);
	do_load_file(&st,"../ini/addr.wlan.json",&addr_json.wlan);
	//实际上该json需要针对每个用户获取一次
}

Client_Mgr::~Client_Mgr()
{
	delete m_subscribe_all;
	delete m_cache;

}

int Client_Mgr::OnOpen(E15_ServerInfo * info,E15_String *&  json)
{
	const char * os_type = "";
	if( json )
		os_type = json->c_str();

	E15_Debug::Printf(0,"[%x:%x] (N=%u,name=%s:role=%s) %s 上线\n",info->id.h,info->id.l,info->N,info->name,info->role,os_type);
	E15_Debug::Log(0,"[%x:%x] (N=%u,name=%s:role=%s) %s 上线\n",info->id.h,info->id.l,info->N,info->name,info->role,os_type);
	//有行情服务器或者指标订阅客户端
	if( info->N )
		return 0; //网关目前只接受client连接

	info->user_obj = new E15_Strmap;
	//首先发送指标描述信息
	E15_ServerCmd  cmd;

	cmd.cmd = Stock_Msg_DiaConfig; //指标描述信息
	cmd.status = 0;

	E15_Debug::Printf(0,"[%x:%x] 发送图表配置 to (N=%u,name=%s:role=%s)\n",info->id.h,info->id.l,info->N,info->name,info->role);
	Notify(&info->id,0,&cmd,dia_json.c_str(),dia_json.Length(),1 );

	//发送服务器地址
	//可以用来分布式处理
	cmd.cmd = Stock_Msg_AddrInfo; //指标描述信息
	cmd.status = 0;
	E15_Debug::Printf(0,"[%x:%x] 发送地址配置 to (N=%u,name=%s:role=%s)\n",info->id.h,info->id.l,info->N,info->name,info->role);

	if( strstr(info->ip,"192.168.") )
		Notify(&info->id,0,&cmd,addr_json.lan.c_str(),addr_json.lan.Length(),1 );
	else if( strstr(info->ip,"127.0.") )
		Notify(&info->id,0,&cmd,addr_json.lan.c_str(),addr_json.lan.Length(),1 );
	else
		Notify(&info->id,0,&cmd,addr_json.wlan.c_str(),addr_json.wlan.Length(),1 );

	return 1;
}



int del_subscribe_item(const char * ins_id,unsigned long ukey,E15_ServerInfo * info,E15_InstrumentCache * cache)
{
    E15_QIF_Instrument * data;

	data = cache->PeekInstrument(ins_id);
	if( !data )
		return 0;
	if( !data->data )
		return 0;

	((InstrumentInfo *)data->data)->m_subscribe_hash->Remove2(info->id.h,info->id.l);

	return 0;
}

int Client_Mgr::OnClose(E15_ServerInfo * info)
{
	E15_Debug::Printf(0,"[%x:%x] (N=%u,name=%s:role=%s) 下线\n",info->id.h,info->id.l,info->N,info->name,info->role);
	E15_Debug::Log(0,"[%x:%x] (N=%u,name=%s:role=%s) 下线\n",info->id.h,info->id.l,info->N,info->name,info->role);

	//首先删除可能的订阅标记
	if( info->N != 0 )
	{
		if( 0 == info->user_obj )
			return -1;
	}
	m_subscribe_all->Remove2(info->id.h,info->id.l); //特殊标记
	//从合约列表中删除个性订阅
	E15_Strmap * subscribe_list = (E15_Strmap * )info->user_obj;

	subscribe_list->each((int (*)(const char * ,unsigned long ,void * ,void * ))del_subscribe_item,m_cache);

	delete subscribe_list;
	info->user_obj = 0;
	return -1;
}

int Client_Mgr::HandleSubscribeById(E15_ServerInfo * info,E15_ServerRoute * rt,E15_ServerCmd * cmd,E15_String *&  json)
{
	//先判断是否已经订阅了所有数据
	if( m_subscribe_all->Lookup2(info->id.h,info->id.l) )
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

	int i;
	E15_String * s;
	InstrumentInfo * pMdInfo;
	E15_Strmap * subscribe_list = (E15_Strmap * )info->user_obj;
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
			E15_Debug::Printf(0,"[%x:%x] 取消订阅 %s\n",info->id.h,info->id.l,s->c_str() );
			pMdInfo->m_subscribe_hash->Remove2(info->id.h,info->id.l);
			subscribe_list->RemoveS(s->c_str() );
		}
		else
		{
			if( pMdInfo->m_subscribe_hash->Lookup2(info->id.h,info->id.l) ) //已经订阅过
				continue;
			E15_Debug::Printf(0,"[%x:%x] 开始订阅 %s,Dia Count = %ld\n",info->id.h,info->id.l,s->c_str(),m_desc.Count() );
			pMdInfo->m_subscribe_hash->SetAt2(info,info->id.h,info->id.l);
			subscribe_list->SetAtS(info,s->c_str() );

			//找到缓存数据并发送

			E15_ServerCmd cmd;
			m_cache_buffer.Memcpy(data->nick_id,strlen(data->nick_id));
			DiagramDataHandler * dh = pMdInfo->cache.GetDataHandler(1);
			cmd.cmd = Stock_Msg_DiagramCacheData;
			cmd.zipType = 2;

			while(dh)
			{
				m_cache_buffer.Resize(InstrumentID_MaxLength,0);
				m_zip.zip_start(&m_cache_buffer);
				cmd.status = dh->SaveData( &m_zip);
				m_zip.zip_end();

				cmd.receiver.l = dh->DataType()->type_index;

				if( cmd.status > 0 )
				{
					E15_Debug::Printf(0,"发送缓存数据 %s type=%d block_size = %d\n",data->nick_id,cmd.receiver.l,cmd.status);
					Notify(&info->id,0,&cmd,m_cache_buffer.c_str(),m_cache_buffer.Length());

					int tag_cnt = dh->GetTagCount();
					for( int tag_idx =0; tag_idx < tag_cnt; tag_idx++ )
					{
						m_cache_buffer.Resize(InstrumentID_MaxLength,0);
						m_zip.zip_start(&m_cache_buffer);
						cmd.status = dh->SaveTag(tag_idx,&m_zip );
						m_zip.zip_end();

						cmd.cmd = Stock_Msg_DiagramCacheTag;
						cmd.receiver.h = dh->DataType()->type_index;
						cmd.receiver.l = tag_idx+1;

						if( cmd.status > 0 )
						{
							E15_Debug::Printf(0,"发送缓存 %s tag type=%d:%d block_size = %d\n",data->nick_id,cmd.receiver.h,cmd.receiver.l,cmd.status);
							Notify(&info->id,0,&cmd,m_cache_buffer.c_str(),m_cache_buffer.Length());
						}
					}
				}
				dh = (DiagramDataHandler *)dh->Next();

			}

		}
	}
	return c;
}

void Client_Mgr::HandleSubscribeAll(E15_ServerInfo * info,E15_ServerRoute * rt,E15_ServerCmd * cmd,E15_String *&  json)
{
	if( !info->user_obj )
		return ;
	E15_Debug::Printf(0,"HandleSubscribeAll::cmd=%u\n",cmd->cmd);
	//从合约列表中删除订阅(个别的)
	//无论是订阅还是取消，都应该把个别订阅的先取消，避免重复
	E15_Strmap * subscribe_list = (E15_Strmap * )info->user_obj;
	subscribe_list->each((int (*)(const char * ,unsigned long ,void * ,void * ))del_subscribe_item,m_cache);

	if(cmd->cmd == Stock_Msg_UnSubscribeAll ) //取消
		m_subscribe_all->Remove2(info->id.h,info->id.l); //特殊标记
	else
		m_subscribe_all->SetAt2(info,info->id.h,info->id.l);
}


int Client_Mgr::HandleReqDiagramCache(E15_ServerInfo * info,E15_ServerRoute * rt,E15_ServerCmd * cmd,E15_String *&  json)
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
	InstrumentInfo * pMdInfo;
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
		{
			E15_Debug::Printf(0,"[%x:%x] 发送缓存 %s,Dia Count = %ld\n",info->id.h,info->id.l,s->c_str(),m_desc.Count() );
			//找到缓存数据并发送

			E15_ServerCmd cmd;
			m_cache_buffer.Memcpy(data->nick_id,strlen(data->nick_id));
			DiagramDataHandler * dh = pMdInfo->cache.GetDataHandler(1);
			cmd.cmd = Stock_Msg_DiagramCacheData;
			cmd.zipType = 2;
			while(dh)
			{
				m_cache_buffer.Resize(InstrumentID_MaxLength,0);
				m_zip.zip_start(&m_cache_buffer);
				cmd.status = dh->SaveData( &m_zip);
				m_zip.zip_end();

				cmd.receiver.l = dh->DataType()->type_index;
//                const char*id = data->code.c_str();
				if( cmd.status > 0 )
				{

					E15_Debug::Printf(0,"发送缓存数据 %s type=%d block_size = %d\n",data->nick_id,cmd.receiver.l,cmd.status);
					Notify(&info->id,0,&cmd,m_cache_buffer.c_str(),m_cache_buffer.Length());

					int tag_cnt = dh->GetTagCount();

					for( int tag_idx =0; tag_idx < tag_cnt; tag_idx++ )
					{
						m_cache_buffer.Resize(InstrumentID_MaxLength,0);
						m_zip.zip_start(&m_cache_buffer);
						cmd.status = dh->SaveTag(tag_idx,&m_zip );
						m_zip.zip_end();

						cmd.cmd = Stock_Msg_DiagramCacheTag;
						cmd.receiver.h = dh->DataType()->type_index;
						cmd.receiver.l = tag_idx+1;

						if( cmd.status > 0 )
						{
							E15_Debug::Printf(0,"发送缓存 %s tag type=%d:%d block_size = %d\n",data->nick_id,cmd.receiver.h,cmd.receiver.l,cmd.status);
							Notify(&info->id,0,&cmd,m_cache_buffer.c_str(),m_cache_buffer.Length());
						}
					}
				}

				dh = (DiagramDataHandler *)dh->Next();

			}

		}
	}
	return c;
}


void Client_Mgr::OnRequest(E15_ServerInfo * info,E15_ServerRoute * rt,E15_ServerCmd * cmd,E15_String *&  json)
{
	//订阅指定合约，取消订阅指定合约，获取历史数据
	E15_Debug::Printf(0,"OnRequest::cmd=%u,len=%d\n",cmd->cmd,json->Length());
	switch(cmd->cmd)
	{
	case Stock_Msg_SubscribeAll://取消所有合约订阅
	case Stock_Msg_UnSubscribeAll://订阅所有合约订阅
		HandleSubscribeAll(info,rt,cmd,json);
		break;
	case Stock_Msg_SubscribeById: //取消指定合约的订阅
	case Stock_Msg_UnSubscribeById: //订阅指定合约
		HandleSubscribeById(info,rt,cmd,json);
		break;
	case Stock_Msg_ReqDiagramCache:
		HandleReqDiagramCache(info,rt,cmd,json);
		break;
	default:
		break;
	}

	Response(&info->id,0,cmd,json);
}

void Client_Mgr::OnResponse(E15_ServerInfo * info,E15_ServerRoute * rt,E15_ServerCmd * cmd,E15_String *&  json)
{
	E15_Debug::Log(0,"[%x:%x] 响应(cmd=%u,seq=%u,status=%d)\n",info->id.h,info->id.l,cmd->cmd,cmd->seq,cmd->status);
}

struct instrument_list_each_param
{
	int market;
    E15_InstrumentCache * cache;
	E15_Value   * ins_list;
	E15_ServerInfo * info;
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
    	if( p->desc->Count() > 0 )
            mgr->cache.Init(p->desc);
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
	E15_ServerCmd * cmd;
	E15_String * json;
};

int do_forward(unsigned long key1,unsigned long key2,unsigned long key3,E15_ServerInfo * info,forward_param * p)
{
	p->mgr->Notify(&info->id,0,p->cmd,p->json->c_str(),p->json->Length());
	return 0;
}
int  do_init_desc(E15_QIF_Instrument * data,DiaTypeMap *  desc)
{
	if( !data->user_obj)
		return 0;

	InstrumentInfo * mgr = (InstrumentInfo *)data->user_obj ;

//	if( mgr->cache.GetDataHandler(1))
//		return ; //已经有数据处理器了
	mgr->cache.Init(desc);
    return 0;
}

int client_handler_diagram_item(E15_Key * key,E15_Value * info,InstrumentInfo * stock);

void Client_Mgr::OnNotify(E15_ServerInfo * info,E15_ServerRoute * rt,E15_ServerCmd * cmd,E15_String *&  json)
{
//	E15_Debug::Printf(0,"OnNotify::cmd=%u,cmd->status=%u,len=%d\n",cmd->cmd,cmd->status,json->Length());
	if( info->N == 0 )
		return;

	E15_Id id;
	id.l = 0;
	id.h = 0x1; //给所有客户端节点广播

	if( Stock_Msg_TradingDayChange == cmd->cmd )
	{ //交易日通知
		Notify(&id,0,cmd,0,0,1 ); //广播给客户端
		return;
	}

	if( cmd->cmd == Stock_Msg_InstrumentList )
	{
		info->user_type = 1;
		E15_Debug::Printf(0,"OnNotify::cmd=%u,len=%d\n",cmd->cmd,json->Length());
		//合约列表
		E15_String s;
		m_zip.unzip_start(&s);
		m_zip.unzip(json->c_str(),json->Length() );
		m_zip.unzip_end();

		m_vt.Import(s.c_str(),s.Length() );

        //m_vt.Print();

		instrument_list_each_param p;
		p.market = cmd->status;
		p.cache = m_cache;
		p.ins_list = &m_instrument_list;
		p.refresh = 0;
		p.info = info;
		p.desc = &m_desc;

		E15_InstrumentImportCallback cb;
		cb.obj = &p;
		cb.on_product = (int (*)(E15_QIF_Product *,void *))do_on_product;
		cb.on_ins = (int (*)(E15_QIF_Instrument *,void *))do_on_ins;

        m_cache->Import(&m_vt,&cb);


		//m_vt.each( (int (*)(E15_Key *,E15_Value *,void * ))instrument_list_each,&p);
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
		Notify(&id,0,cmd,m_instrument_list_buffer.c_str(),m_instrument_list_buffer.Length(),1);

		return ;
	}

	switch( cmd->cmd )
	{
	case Stock_Msg_DiagramInfo://指标描述信息
		if( m_desc.Count() == 0 ){
            m_desc.Import(json->c_str(),json->Length());
            g_data_tag_info.Import(json->c_str(),json->Length());
        }

		m_cache->Each( (int (*)(E15_QIF_Instrument * data,void * params))do_init_desc,&m_desc);

		m_diagram_info.Memcpy(json->c_str(),json->Length());
//		E15_Debug::Printf(0,"Broadcast Stock_Msg_DiagramInfo,len=%ld\n",m_diagram_info.Length());
		Notify(&id,0,cmd,m_diagram_info.c_str(),m_diagram_info.Length());
		return;
	case Stock_Msg_SpeedTop20:
		//E15_Debug::Printf(0,"Stock_Msg_SpeedTop20 \n");
		Notify(&id,0,cmd,json->c_str(),json->Length()); //涨跌幅排行，默认发送给所有客户端，不再走订阅申请
		//直接转发即可
		return;
	case Stock_Msg_DiagramGroup:

		//E15_Debug::Printf(0,"Stock_Msg_DiagramGroup \n");
		break;
	default:
		return; //纯转发
	}

	const char * data_ptr = 0;
	const char * ins_id = 0;
	int data_len = Decode_InstrumentPreData(json->c_str(),json->Length(),&ins_id,&data_ptr);
//	E15_Debug::Printf(0,"id = %s \n",ins_id);
//	int market = 0;
    E15_QIF_Instrument * stock = m_cache->PeekInstrument(ins_id );
	if( !stock )
		return ;
	if( !stock->user_obj )
		return;
	InstrumentInfo * ins = (InstrumentInfo *)stock->user_obj;
	//首先看看是否全部订阅
	//然后看看个性订阅

	//缓存数据
	if( unzip_method != cmd->zipType )
	{
		unzip_method = cmd->zipType;
		m_unzip.Method(unzip_method);
	}
	m_unzip_buffer.Reset();
	m_unzip.unzip_start(&m_unzip_buffer);
	m_unzip.unzip(data_ptr,data_len);
	m_unzip.unzip_end();
	//
	ins->m_vt.Import(m_unzip_buffer.c_str(),m_unzip_buffer.Length());

	E15_Value * dia =  ins->m_vt.ValueS("dia");
	if( !dia )
		return;

	dia->each((int (*)(E15_Key * key,E15_Value * info,void *) )client_handler_diagram_item, ins);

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
	cmd->type = 0;
	ins->m_subscribe_hash->each( (int (*)(unsigned long ,unsigned long ,unsigned long ,void * ,void * p))do_forward,&param);
	m_subscribe_all->each((int (*)(unsigned long ,unsigned long ,unsigned long ,void * ,void * p))do_forward,&param);

}

int client_handler_diagram_item(E15_Key * key,E15_Value * info,InstrumentInfo * stock)
{
	unsigned int parent_index = info->BaseS("pi");
	unsigned int index = info->BaseS("di");
	int mode = info->BaseS("mode");
	E15_String * s = info->ValueS("data")->GetString();


	if( parent_index == (unsigned int)0) //这个是数据
	{
		int c = stock->cache.OnData(0,mode,index,s);
		if( c < 500 )
			return 0;

		DiagramDataHandler * dh = stock->cache.GetDataHandler(index);
		//清理3分钟以前的数据
		DiagramDataItem * tail = dh->PeekDataItem(-1);
		while( c > 500 )
		{
			DiagramDataItem * di = stock->cache.GetDataHandler(index)->PeekDataItem(0);

			if( di->base._date != tail->base._date)
			{
				if( tail->base._time < 300000)
					break;
			}

			DiagramDataItem * drop = di;
			di = (DiagramDataItem *)drop->Next();
			delete drop;
			c--;
		}
		return 0;
	}
	stock->cache.OnTag(0,mode,parent_index,index,s);
	return 0;
}

