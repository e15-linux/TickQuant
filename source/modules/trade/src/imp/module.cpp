#include <stdlib.h>

#include "E15_finder.h"
#include "E15_system.h"
#include "E15_debug.h"

#include "module.h"
#include "module_msg.h"
#include "module_handler.h"

E15_TradeModuleHelper::E15_TradeModuleHelper()
{
	m_dispatch = new E15_Dispatch;
	m_handler = new TradeModuleHandler(m_dispatch);
}

E15_TradeModuleHelper::~E15_TradeModuleHelper()
{
	if( m_dispatch )
		m_dispatch->Stop();

	delete m_handler;
	delete m_dispatch;
}

void E15_TradeModuleHelper::Init(E15_TradeTriger * notify,int quote_only,const char * arbitrage_file ,const char * def_quote_engine )
{
	m_dispatch->Start(m_handler,"交易服务器");
	TradeModuleEventInit * e = new TradeModuleEventInit;
	e->notify = notify;
	if( arbitrage_file )
		e->arbitrage.Strcpy(arbitrage_file);
	if( def_quote_engine && def_quote_engine[0] )
	{
		const char * info_path = getenv("E15_Stock_Broker_Info");
		const char * module_path = getenv("E15_Stock_Modules_Path");
		if( !module_path)
			module_path = "../modules/";

		if( info_path )
		{
			e->group.Sprintf("%s/%s",info_path,def_quote_engine);
		}
		else
		{
			e->group.Sprintf("%s/broker/info/%s",module_path,def_quote_engine); //默认行情柜台
		}
	}
	m_dispatch->Push(0, 0, TradeModuleMsg_Init, quote_only,e);
}

void E15_TradeModuleHelper::Start(const char * start_user,const char * group)
{
	TradeModuleEventInit * e = new TradeModuleEventInit;
	if( start_user )
		e->user.Strcpy(start_user);
	if( group )
			e->group.Strcpy(group);
	else
			e->group.Strcpy("default");
	m_dispatch->Push(0, 0, TradeModuleMsg_Start,0,e);
}

void E15_TradeModuleHelper::Stop()
{
	//通知用户程序即将退出，在账号退出前预留时间进行清仓等处理
	m_dispatch->Push(0,0,TradeModuleMsg_Stop,0,0);
	//预留1秒时间
	E15_SystemApi::Sleep(1000);

	m_dispatch->Send(0,0,TradeModuleMsg_Exit,0,0);

	//
	m_dispatch->Stop();

	delete m_handler;
	delete m_dispatch;

	m_handler = 0;
	m_dispatch = 0;
}

void E15_TradeModuleHelper::StartUser(const char * username)
{
	TradeModuleEventUserCall * e = new TradeModuleEventUserCall;
	e->sa = new E15_StringArray;
	e->sa->Split(username, ',',1);

	m_dispatch->Push(0,0,TradeModuleMsg_LoadUser,0,e);
}

E15_TradeUser * E15_TradeModuleHelper::Login(const char * username,const char * broker,const char * id,const char * pwd,const char * addr_type ,const char * api)
{
	TradeModuleEventUserCall * e = new TradeModuleEventUserCall;

	e->vt = new E15_Value;
	e->vt->SetSS("b", broker);
	e->vt->SetSS("n", username);
	e->vt->SetSS("id", id);
	e->vt->SetSS("pwd", pwd);
	e->vt->SetSS("t", addr_type);
	e->vt->SetSS("api", api);
//	e->vt->SetSS("sapi",sub_api);
//	e->vt->SetSS("auth",auth_key);
//	e->vt->SetSI("money", money);
	e->vt->SetSI("quote",1);
	m_dispatch->Send(0,0,TradeModuleMsg_AddUser,0,e,0);//仅仅登录，不保存用户

	E15_TradeUser * ret = e->user;
	delete e;
	return ret;
}

void E15_TradeModuleHelper::AddUser(const char * broker,const char * username,const char * id,const char * pwd,	long money,const char * type,const char * api,const char * sub_api,const char * auth_key)
{
	TradeModuleEventUserCall * e = new TradeModuleEventUserCall;

	e->vt = new E15_Value;
	e->vt->SetSS("b", broker);
	e->vt->SetSS("n", "username");
	e->vt->SetSS("id", id);
	e->vt->SetSS("pwd", pwd);
	e->vt->SetSS("t", type);
	e->vt->SetSS("api", api);
	e->vt->SetSS("sapi",sub_api);
	e->vt->SetSS("auth",auth_key);
	e->vt->SetSI("money", money);
	e->vt->SetSI("quote",1);
	m_dispatch->Push(0,0,TradeModuleMsg_AddUser,1,e);//保存用户
}

E15_TradeUser * E15_TradeModuleHelper::FindUser(const char * name)
{
	E15_TradeUser * ret = 0;
	TradeModuleEventUserCall * e = new TradeModuleEventUserCall;
	e->user_filter = name;
	m_dispatch->Send(0,0,TradeModuleMsg_SelectUser,0,e,0);
	ret = e->user;
	delete e;

	return ret;
}

E15_TradeUser * E15_TradeModuleHelper::FindUser(const E15_Id * user_id)
{
	E15_TradeUser * ret = 0;
	TradeModuleEventUserCall * e = new TradeModuleEventUserCall;
	E15_Id id;
	id.id = user_id->id;
	m_dispatch->Send(0,&id,TradeModuleMsg_SelectUser,0,e,0);
	ret = e->user;
	delete e;

	return ret;	
}

void E15_TradeModuleHelper::EachUser( int (*on_user)(E15_TradeUser * user,void * p),void * param ,const char * user_filter,const char * broker)
{
	TradeModuleEventUserCall * e = new TradeModuleEventUserCall;
	e->on_user = on_user;
	e->param = param;
	e->user_filter = user_filter;
	e->broker = broker;
	m_dispatch->Send(0,0,TradeModuleMsg_ListUser,0,e);
}

//外接其他行情服务器时
void E15_TradeModuleHelper::doTick(E15_String *& depth,int history_flag) //depth内容为标准的传输tick格式(Id[32Byte]+ MarketDepthData)
{
	m_dispatch->Push(0,0,TradeModuleMsg_Depth,history_flag,depth);
	depth = 0;
}

void E15_TradeModuleHelper::doRequest(long msgid,long submsg,const E15_Id *userid,E15_String *& req)
{
	m_dispatch->Push(&m_handler->m_share.task,userid,msgid,submsg,req,1);
	req = 0;
}
void E15_TradeModuleHelper::doUpdateDomain()
{
	m_dispatch->Push(0,0,TradeModuleMsg_UpdateDominant,0,0,0);
}

void E15_TradeModuleHelper::ReLogin(const char * name)
{
	E15_String * s = new E15_String;
	s->Strcpy(name);
	m_dispatch->Push(0,0,TradeModuleMsg_ReLogin,0,s);
}

void E15_TradeModuleHelper::SyncInstrument( E15_Value *& vt)
{
	if( !vt )
		return ;
	E15_Value * p = vt;
	vt = 0;
	m_dispatch->Push(0,0,TradeModuleMsg_SyncInstrument,0,p);

}

E15_TradeModule * Create_E15_TradeModule()
{
	return new E15_TradeModuleHelper;
}
