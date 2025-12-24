#include <stdio.h>
#include <unistd.h>
#include <stdlib.h>
#include <time.h>
#include <string.h>

#include "E15_debug.h"
#include "E15_file.h"
#include "E15_system.h"
#include "E15_stream.h"

#include "dia_module.h"

#include "E15_ini.h"
#include "stock_msg.h"
#include "stock_data.h"

#include "dia_base.h"
#include "instrument_mgr.h"
#include "data_handler.h"
#include "dia_pri.h"

#include "zip_store_api.h"

DiaModuleImp::DiaModuleImp()
{
	m_handlers.m_handler_cnt = 0;
	m_handlers.m_dispatch = 0;
	m_handlers.m_handler = 0;
	running = 0;
}

DiaModuleImp::~DiaModuleImp()
{

	if( m_handlers.m_dispatch )
	{
		if (running )
		for(unsigned  int i=0; i< m_handlers.m_handler_cnt; i++)
		{
			if( m_handlers.m_dispatch[i] )
				m_handlers.m_dispatch[i]->Stop();
		}

		for(unsigned  int i=0; i< m_handlers.m_handler_cnt; i++)
		{
			delete m_handlers.m_dispatch[i];
			delete m_handlers.m_handler[i];

			m_handlers.m_dispatch[i] = 0;
			m_handlers.m_handler[i] = 0;
		}

		delete [] m_handlers.m_dispatch;
		m_handlers.m_dispatch = 0;
	}

	delete [] m_handlers.m_handler;
	m_dia.Clear();
}

static unsigned long __get_maskx(unsigned long data )
{
	if( data <= 1 )
		return 0;
	data -= 1;
	unsigned long ret = 0;
	do
	{
		ret <<= 1;
		ret |= 1;

		data >>= 1;
	}while(data);
	return ret;
}

void DiaModuleImp::Reset(E15_DiaBundle * bundle)
{
	m_handlers.m_dispatch[bundle->ins->info->hash & (m_handlers.m_handler_cnt - 1)] ->Push(0, 0, DiaDepthHandlerMsg_Reset, 0, (E15_Object *)bundle,0);
}

void InitDiaTypes(DiaTypeMap * dia,E15_Value * json);

int DiaModuleImp::Init(E15_Value * dia,int handler_cnt)
{
	if( m_handlers.m_dispatch )
		return m_handlers.m_handler_cnt;
	json = *dia;
	plugins.LoadPlugins(&json);
	InitDiaTypes(&m_dia,&json);

	InitDrawType(&m_dia);
	m_dia.Dump(&m_dia_info);

	int ret = InitHandler(handler_cnt);
	return ret;
}

void doInitDiaTypes(DiaTypeMap * dia,const char * path,E15_Value * json);
int DiaModuleImp::Init(int handler_cnt,const char * path,const char * ini) 
{
	if( m_handlers.m_dispatch )
		return m_handlers.m_handler_cnt;

	E15_String jfile;
	if( !ini )
		ini = "default";
	if( path )
	{
		jfile.Sprintf("%s/%s/dia.json",path,ini);
	}
	else
	{
		const char * module_path = getenv("E15_Stock_Modules_Path");
		if( !module_path )	
			module_path = "../modules/";

		jfile.Sprintf("%s/dia/conf/%s/dia.json",module_path,ini);
	}

	if( E15_FileApi::Exist( jfile.c_str () ) )
	{
		int h = E15_FileApi::Open(jfile.c_str(), E15_F_READ|E15_F_BIN, 00600);
		E15_Stream st;
		st.Attach(h);
		E15_String jdata;
		int ret;
		char buff[1024];
		do
		{
			ret = st.Read(buff, 1024);
			if( ret <= 0 )
				break;
			jdata.Memcat(buff, ret);
		}while(ret >= 1024);
		st.Detach();
		E15_FileApi::Close(h);
		InitPluginJson(jdata.c_str(),jdata.Length() ) ;
	}
	else
		InitPluginIni(path,ini);

	int ret = InitHandler(handler_cnt);

	return ret;
}

int DiaModuleImp::InitHandler(int handler_cnt)
{
	if( m_handlers.m_dispatch )
		return m_handlers.m_handler_cnt;

	if( handler_cnt < 1 )
		handler_cnt = 1;
	if( handler_cnt > 128 )
		handler_cnt = 128;

	unsigned long mask = __get_maskx(handler_cnt) & 0xf;
	m_handlers.m_handler_cnt = mask + 1;

	m_handlers.m_dispatch = new E15_Dispatch*[m_handlers.m_handler_cnt];
	m_handlers.m_handler = new DiaDepthHandler *[m_handlers.m_handler_cnt];

	for( unsigned int i=0; i< m_handlers.m_handler_cnt; i++)
	{
		m_handlers.m_dispatch[i] = new E15_Dispatch;
		m_handlers.m_handler[i] = new DiaDepthHandler(i,&m_dia,&plugins);
	}

	return m_handlers.m_handler_cnt;
}

void DiaModuleImp::Start()
{
	if( m_handlers.m_handler_cnt < 1)
		return ;
	running = 1;
	for( unsigned int i=0; i< m_handlers.m_handler_cnt; i++)
		m_handlers.m_dispatch[i]->Start(m_handlers.m_handler[i],"MarketDepthDataHandler(%d)",i);
}

void DiaModuleImp::Stop()
{
	if( m_handlers.m_dispatch )
	{
		for(unsigned  int i=0; i< m_handlers.m_handler_cnt; i++)
		{
			if( m_handlers.m_dispatch[i] )
				m_handlers.m_dispatch[i]->Stop();
		}
		running = 0;
	}
}

E15_String * DiaModuleImp::DiaInfo()
{
	return &m_dia_info;
}

void DiaModuleImp::MapDriver(DiaTypeMap * t)
{
	for(unsigned  int i=0; i< m_handlers.m_handler_cnt; i++)
		m_handlers.m_dispatch[i]->Push(0, 0, DiaDepthHandlerMsg_MapType, 0, (E15_Object*)t,0);
}

void DiaModuleImp::AddType(DiaTypeMap * t)
{
	m_dia.Clone(t,1);

	for(unsigned  int i=0; i< m_handlers.m_handler_cnt; i++)
		m_handlers.m_dispatch[i]->Push(0, 0, DiaDepthHandlerMsg_AddType, 0, (E15_Object*)t,0);
}

void DiaModuleImp::RemoveData(const char * cls_name,const char * name,long param)
{
	DiaType * dt = m_dia.Peek(cls_name, name, param, DiaType_Invalid);
	if( !dt )
		return ;
	for(unsigned  int i=0; i< m_handlers.m_handler_cnt; i++)
		m_handlers.m_dispatch[i]->Push(0, 0, DiaDepthHandlerMsg_RemoveDT, 0, (E15_Object *)dt, 0);
}

static int do_disable_tag(DiaType * tag,DiaType *parent,void * p)
{
	((DiaModuleImp*)p)->doRemoveTag(tag);
	return 1;
}

void DiaModuleImp::RemoveTag(const char * cls_name,const char * name,long param)
{
	m_dia.EachTag(do_disable_tag, cls_name, name, param, this);
}

void DiaModuleImp::doRemoveTag(DiaType * tag)
{
	tag->disable = 1;
	for(unsigned  int i=0; i< m_handlers.m_handler_cnt; i++)
		m_handlers.m_dispatch[i]->Push(0, 0, DiaDepthHandlerMsg_RemoveTT, 0, (E15_Object *)tag, 0);
}

//void DiaModuleImp::InitInstrument(void * (*on_new_ins)(void * callback_obj,E15_QIF_Instrument * info,long hash_index,DiaHistory *& history),E15_ContractInfo * info,void * user_data,DiaTriger * triger,void * callback_obj )
void DiaModuleImp::InitInstrument(E15_DiaBundle * bundle)
{
	//初次创建，需要初始化相关数据
	//交给特定线程去
	m_handlers.m_dispatch[bundle->ins->info->hash & (m_handlers.m_handler_cnt -1) ]->Push(0, 0, DiaDepthHandlerMsg_InitIns, 0, (E15_Object *)bundle,0);
}

void DiaModuleImp::OnHistoryBar(E15_DiaBundle * bundle,E15_String *& bar,DiaType * type,int first)		//历史分钟K线数据
{
	if( !bundle->info )
		return ;
	do
	{
		DiaDepthHandlerParam * p = new DiaDepthHandlerParam;
		p->bundle = bundle;
		p->bar = bar;
		bar = 0;
		p->bar_type = type->bar_type;
		p->bar_param = type->param;

		p->first_flag = first;
		m_handlers.m_dispatch[bundle->ins->info->hash& (m_handlers.m_handler_cnt -1)]->Push(0, 0, DiaDepthHandlerMsg_Bar, 1, p);
		return ;
	}while(0);

	delete bar;
	bar = 0;
	E15_Debug::Printf(0,"OnHistoryBar 数据格式有误\n");
}

//原始数据，需要加工
void DiaModuleImp::OnTick(E15_DiaBundle * bundle,const char * id,const MarketDepthFull * depth,int history_flag )
{
	if( m_handlers.m_handler_cnt <  1 )
		return ;

	DiaDepthHandlerParam * p = new DiaDepthHandlerParam;
	p->bundle = bundle;
	p->depth = new E15_String;
	SerializeDepth(p->depth,id,depth);
	if( depth->bid_ask_cnt > 0 )
	{
		p->depth->Memcat( (const char *)depth->bid_ask, depth->bid_ask_cnt * sizeof(MarketBidAsk) );
	}

	m_handlers.m_dispatch[bundle->ins->info->hash & (m_handlers.m_handler_cnt -1)]->Push(0, 0, DiaDepthHandlerMsg_Depth,history_flag, p);
}

void DiaModuleImp::OnTick(E15_DiaBundle * bundle,E15_String *& depth,int history_flag)
{
	if( m_handlers.m_handler_cnt <  1 )
		return ;
	if( depth->Length() < (long)(2 + sizeof(MarketDepthData2) ) )
		return ;

	DiaDepthHandlerParam * p = new DiaDepthHandlerParam;
	p->bundle = bundle;
	p->depth = depth;
	depth = 0;
	m_handlers.m_dispatch[bundle->ins->info->hash & (m_handlers.m_handler_cnt -1)]->Push(0, 0, DiaDepthHandlerMsg_Depth,history_flag, p);
}

void DiaModuleImp::OnZipTick(E15_DiaBundle * bundle,E15_String *& depth,int zipMethod,int history_flag) 			//depth内容为标准的传输tick格式(Id[32Byte]+ MarketDepthData2)
{
	if( m_handlers.m_handler_cnt <  1 )
	{
		delete depth;
		return ;
	}

	DiaDepthHandlerParam * p = new DiaDepthHandlerParam;
	p->bundle = bundle;
	p->depth = depth;
	p->zip_flag = zipMethod;
	depth = 0;
	m_handlers.m_dispatch[bundle->ins->info->hash & (m_handlers.m_handler_cnt -1)]->Push(0, 0, DiaDepthHandlerMsg_DepthZip,history_flag, p);
}

void DiaModuleImp::OnTick(E15_DiaBundle * bundle,const char * id,E15_DepthMinBlock *& depth,int history_flag)
{
	if( m_handlers.m_handler_cnt <  1 )
	{
		delete depth;
		depth = 0;
		return ;
	}

	DiaDepthHandlerParam * p = new DiaDepthHandlerParam;
	p->bundle = bundle;
	p->block = depth;
	p->zip_flag = 0;
	depth->Remove();
	depth = 0;
	m_handlers.m_dispatch[bundle->ins->info->hash & (m_handlers.m_handler_cnt -1)]->Push(0, 0, DiaDepthHandlerMsg_DepthMinCache,history_flag, p);
}

void DiaModuleImp::OnZipHistoryBar(E15_DiaBundle * bundle,E15_String *& bar,DiaType * type,int zipMethod,int first)		//历史分钟K线数据
{
	if( !bundle->info )
		return ;
	DiaDepthHandlerParam * p = new DiaDepthHandlerParam;
	p->bundle = bundle;
	p->bar = bar;
	p->bar_type = type->bar_type;
	p->bar_param = type->param;
	p->zip_flag = zipMethod;
	p->first_flag = first;
	bar = 0;
	m_handlers.m_dispatch[bundle->ins->info->hash& (m_handlers.m_handler_cnt -1)]->Push(0, 0, DiaDepthHandlerMsg_Bar, 1, p);
	return ;
}

void DiaModuleImp::OnInstrumentStatus(E15_DiaBundle * bundle,const char * id,TradeStatus * status)
{
	if( m_handlers.m_handler_cnt <  1 )
		return ;

	DiaDepthHandlerParam * p = new DiaDepthHandlerParam;
	p->bundle = bundle;
	p->depth = new E15_String;
	TradeStatus * si = (TradeStatus*)SerializeWithInstrumentID(p->depth,id,sizeof(TradeStatus));
	*si = *status;

	m_handlers.m_dispatch[bundle->ins->info->hash & (m_handlers.m_handler_cnt -1)]->Push(0, 0, DiaDepthHandlerMsg_TradeStatus,0, p);
}

int DiaModuleImp::Init(const char * dia_json,int handler_cnt)
{
	if( dia_json )
	{
		long len = strlen(dia_json);
		InitPluginJson(dia_json, len ) ;
	}
	return InitHandler(handler_cnt);
}

int SetDiaTypeDrawInfo(DiaType * dia,DiaType * parent,DiaPluginMgr * p)
{
	p->SetDrawType(dia);
	return 0;
}

void DiaModuleImp::InitDrawType(DiaTypeMap * m)
{
	m->Each((int (*)(DiaType *,DiaType *,void *))SetDiaTypeDrawInfo,&plugins);
}

void DiaModuleImp::InitPluginIni(const char * path,const char * ini )
{
	plugins.LoadPlugins(path,ini,&json);

	E15_Value * dia = json.InsertS("dia");

	const char * module_path = getenv("E15_Stock_Modules_Path");
	if( !module_path )	
		module_path = "../modules/";

	if( !ini )
		ini = "default";
	
	E15_String conf;
	if( path )
		conf.Sprintf("%s/conf/default",path);
	else
		conf.Sprintf("%s/dia/conf/%s",module_path,ini);

	doInitDiaTypes(&m_dia,conf.c_str() ,dia);

	InitDrawType(&m_dia);

	m_dia.Print();
	json.Print();

	m_dia.Dump(&m_dia_info);
}

const char * skip_space_for_json(const char * json_data,long len)
{
	for( long i=0;i< len; i++)
	{
		switch(json_data[0])
		{
		case ' ':
		case '\t':
		case '\r':
		case '\n':
			json_data++;
			break;
		default:
			return json_data;
		}
	}
	return json_data;
}

void DiaModuleImp::InitPluginJson(const char * json_data,long len)
{
	if( m_handlers.m_dispatch )
		return ;
	if( !json_data)
		return ;

	const char * ptr = skip_space_for_json(json_data,len);
	len -= (ptr - json_data);
	
	if( ptr[0] == '{' || ptr[0] == '[')
		json.Json_decode(ptr, len );
	else if( ptr[0] == 32) //E15_value_Table
		json.Import(ptr, len );

	plugins.LoadPlugins(&json);
	InitDiaTypes(&m_dia,&json);

	InitDrawType(&m_dia);

	m_dia.Dump(&m_dia_info);
}


DiaModule * CreateDiaModule()
{
	return new DiaModuleImp();
}

