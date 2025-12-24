#include <string.h>
#include <stdlib.h>

#include "E15_debug.h"
#include "E15_finder.h"
#include "E15_ini.h"
#include "E15_system.h"
#include "E15_tree.h"
#include "E15_string_array.h"

#include "stock_msg.h"

#include "module_handler.h"
#include "module_msg.h"
#include "broker_msg.h"

#include "trade_callback.h"
#include "quote_callback.h"
#include "instrument_callback.h"

#include "user_handler.h"
#include "user_helper.h"
#include "trade_handler.h"
#include "user_data.h"
#include "stock_data.h"
#include "arbitrage.h"

struct UserCreateParams
{
	E15_Id broadcast;
	TradeModuleUserMgrDatas * users;

	const char * group;
	const char * api;
	const char * name;
	const char * broker_id;
	const char * account;
	long long money;
};

E15_Object * create_user_handler(UserCreateParams * p);

TradeModuleHandler::TradeModuleHandler(E15_Dispatch * dp)
{
	m_is_init = 0;
	DefQuote.day = 0;
	DefQuote.api = 0;
	DefQuote.cb = 0;
	DefQuote.engine = 0;

	m_share.quote_only = 0;
	m_share.broadcast.l = 0;
	m_share.broadcast.h = -1;
	m_share.api.h = E15_Broker_Msg_Category_Api;
	m_share.api.l = 0;
	m_share.task.h = E15_Broker_Msg_Category_TaskReq;
	m_share.task.l = 0;
	m_share.driver.h = E15_Broker_Msg_Category_Driver;
	m_share.driver.l = 0;

	m_share.exit_flag = 0;
	m_share.triger = 0;
	m_share.dp = dp;
	m_users.dp = dp;

	m_users.list = new E15_Queue(0,0);
	m_users.res = new E15_Pool((E15_Object* (*)(void*))create_user_handler);

	m_login_delay = new E15_Queue(0,0);

	m_share.users = m_users.list;
	m_share.stamp.m_CFFEX_time.exchange = "CFFEX";
	m_share.stamp.m_SHFE_time.exchange = "SHFE";
	m_share.stamp.m_DCE_time.exchange = "DCE";
	m_share.stamp.m_CZCE_time.exchange = "CZCE";
	m_share.stamp.m_INE_time.exchange = "INE";
	m_share.stamp.m_GFEX_time.exchange = "GFEX";
	m_share.stamp.m_other_time.exchange = "_other_";

	m_depth_group_seq = 0;
	m_depth_group_cur = 0;
	m_depth_group_cnt = 0;

	handler_list[E15_Broker_Msg_Category_Module] = &TradeModuleHandler::doModuleMsg;	//维护消息
	handler_list[E15_Broker_Msg_Category_Driver] = &TradeModuleHandler::doDriverMessage;//内部驱动消息，比如定时器,跟单消息
	handler_list[E15_Broker_Msg_Category_Api] = &TradeModuleHandler::doApiMessage;		//进程内交互请求消息
	handler_list[E15_Broker_Msg_Category_TaskReq] = &TradeModuleHandler::doTaskMessage;		//进程内交互请求消息

	handler_list[E15_Broker_Msg_Category_Trade] = &TradeModuleHandler::doTradeMessage;	//交易消息
	handler_list[E15_Broker_Msg_Category_Instrument] = &TradeModuleHandler::doEngineInsMessage;	//合约消息（列表，状态等）
	handler_list[E15_Broker_Msg_Category_Quote] = &TradeModuleHandler::doEngineQuoteMessage;//行情消息
}

TradeModuleHandler::~TradeModuleHandler()
{
	m_share.users = 0;
	delete m_users.res;
	delete m_users.list;
	delete m_login_delay;

	delete DefQuote.api;
	delete DefQuote.cb;

}

extern void Init_api_addr(E15_QuoteApi * api,E15_Ini * ini,const char * addr_type);

int notify_ins_default(E15_QIF_Instrument * ins,E15_TradeTriger * triger)
{
	triger->OnInstrumentInfo(ins, ins->depth_data);
	return 0;
}

E15_BrokerEngineItem * TradeModuleHandler::get_engine_by_full(const char * api_full)
{
	if( !api_full )
		return 0;
	const char  * api = api_full;
	const char * version = "api";
	E15_StringArray sa;
	sa.Split(api_full, '/', 1);
	if( sa.Size() > 1 )
	{
		api = sa.At(0)->c_str();
		if( sa.At(1)->Length() > 0 )
			version = sa.At(1)->c_str();
	}
	return  m_engine.GetEngine(&m_share,&m_share.stamp,api_full,api,"trade.dll", "quote.dll",version);
}

long TradeModuleHandler::Init(E15_Msg * msg)
{
	if( m_is_init )
		return 1;

	m_is_init = 1;

	TradeModuleEventInit * e = (TradeModuleEventInit*)msg->params;
	m_share.quote_only = msg->submsg;
	m_share.triger = e->notify;
	m_share.arbitrage = e->arbitrage;

	if( e->group.Length() == 0 )
		return 1;

	//创建默认行情处理器
	E15_Ini ini;
	ini.Read(e->group.c_str());
	if( !ini.SetSection("broker") )
	{
		E15_Debug::Printf(0, "无法打开默认行情配置文件 %s \n",e->group.c_str());
		E15_Debug::Log(0, "无法打开默认行情配置文件 %s \n",e->group.c_str());
		return 1;
	}

	const char * api_full = ini.ReadString("api", 0);
	if( !api_full )
		return 1;

	const char * broker= ini.ReadString("id", "9999");
	const char * user = ini.ReadString("user", "test");
	const char * pwd = ini.ReadString("pwd", "123456");

	DefQuote.engine = get_engine_by_full(api_full);

	if( !DefQuote.engine )
	{
		E15_Debug::Printf(0, "无法创建默认行情引擎(%s|%s|%s)\n",e->group.c_str(),api_full,broker);
		E15_Debug::Log(0, "无法创建默认行情引擎(%s|%s|%s)\n",e->group.c_str(),api_full,broker);
		return 1;
	}
	if( DefQuote.engine->quote_api ) //同一个api，只创建一个行情订阅器，减少句柄消耗，减少订阅数和网络消耗
		return 1;

	DefQuote.api = DefQuote.engine->CreateQuote(0, 0);
	DefQuote.cb = new QuoteCallbackHelper(m_share.dp,&DefQuote.engine->id,DefQuote.engine->depth_cache);

	DefQuote.engine->quote_api = DefQuote.api;
	DefQuote.api->Init(broker,user, pwd,0);
	Init_api_addr(DefQuote.api,&ini,"default");

	E15_Debug::Printf(0, "开启默认行情引擎 %s，api= ******* %x ******\n",api_full,DefQuote.engine->quote_api);

//	engine->m_cache->Each((int (*)(E15_QIF_Instrument *,void *))notify_ins_default,m_share.triger);

	return 1;
}

long TradeModuleHandler::Start(E15_Msg * msg)
{
	if( m_is_init > 1 )
		return 1;
	m_is_init = 2;
	TradeModuleEventInit * e = (TradeModuleEventInit*)msg->params;

	if( DefQuote.api )
		DefQuote.api->Start(DefQuote.cb);
	do
	{
		if( e->user.Length() == 0  )
			break; //不启动任何用户

		if( !e->user.Equal("*") )
		{//启动指定用户
			E15_StringArray sa;
			sa.Split(&e->user, ',',1);
			int cnt = sa.Size();
			for( int i=0; i< cnt; i++ )
			{
				AddUser(sa.At(i)->c_str(),e->group.c_str(),msg->submsg);
			}
			break;
		}

		//启动所有用户
		E15_String filter;
		E15_Finder find;
		filter.Sprintf("../users/%s/*",e->group.c_str());
		find.Find(filter.c_str());
		find.SortName();
		E15_File * f = find.First();
		while( f)
		{
			if( f->IsDir() )
				AddUser(f->BaseName(), e->group.c_str(),msg->submsg);
			f = find.Next();
		}
	}while(0);
	return 1;
}

int engine_stop(E15_BrokerEngineItem * item,void *)
{
	item->quote_api = 0;
	item->ins_api = 0;
	return 0;
}
void TradeModuleHandler::Stop(E15_Msg * msg)
{
	m_share.dp->ClearTimer(&m_check_timer);
	User_Handler * user = (User_Handler *)m_users.list->Head(0);
	while(user )
	{
		user->m_trade->Stop();
		user = (User_Handler *)user->Next();
	}

	if( DefQuote.api )
		DefQuote.api->Stop();
}

int do_update_history_money(E15_TradeUserHelper * h,Trader_History * history,InstrumentUserDataBundle * item );

void do_check_arbitrage(InstrumentUserDataBundle * bundle)
{
	//检查自定义套利交易是否达到开平仓条件
	if( !bundle->trade_obj->arbitrage )
		return;
	E15_ArbitrageTradeRef * ref = (E15_ArbitrageTradeRef *)bundle->trade_obj->arbitrage->Head(0);
	if( !ref )
	{
		delete bundle->trade_obj->arbitrage;
		bundle->trade_obj->arbitrage = 0;
		return ;
	}
	while(ref)
	{
		ref->trade->OnDepth(bundle->ins);
		ref = (E15_ArbitrageTradeRef *)ref->Next();
	}
}

int do_check_depth(InstrumentUserDataBundle * bundle,E15_QIF_Instrument * ins)
{
	do_check_arbitrage(bundle);
	if( !bundle->trade_obj->history )
		return 0;
	do_update_history_money(bundle->h->m_user,bundle->trade_obj->history,bundle);
	return 0;
}

int do_check_depth_retry(InstrumentUserDataBundle * bundle,E15_QIF_Instrument * ins)
{
	do_check_arbitrage(bundle);
	//检查是否发生了开板行为
	//发生开板，检查是否需要重新下单
	bundle->h->m_trade->m_mgr.doRetry(bundle, TradingTime_Continous, 0);

	if( !bundle->trade_obj->history )
		return 0;
	do_update_history_money(bundle->h->m_user,bundle->trade_obj->history,bundle);
	return 0;
}

long TradeModuleHandler::OnMessage(E15_Msg * msg)
{
	if( m_share.exit_flag > 1 )
		return 1;

	if( msg->sender->l != 0 )
		return doNetMsg(msg); //通过网络发过来的请求

	if( msg->sender->h >= E15_Broker_Msg_Category_Max )
		return 0;//非正常消息，忽略(保护措施)

	return (this->*handler_list[msg->sender->h])(msg);
}

int do_engine_check_timer(E15_BrokerEngineItem * engine,E15_Msg * msg)
{
	engine->doCheckTime(msg->receiver->h,msg->receiver->l);
	return 0;
}

int do_engine_update_dominant(E15_BrokerEngineItem * engine,E15_Msg * msg)
{
	engine->doUpdateDominant();
//	engine->m_cache->PrintDominant();
	return 0;
}

void TradeModuleHandler::doUserCheckDepth(E15_QIF_Instrument * ins,E15_QIF_DepthData * old)
{
	if( ins->info->product->type_e == E15_InstrumentType_customizedCombination )
		return ;//虚拟自定义套利合约

	int retry_flag = 0;
	do
	{
		//对于bit币，限价调整后，可以继续
		if( ins->depth->base.dyn.LowestPrice < old->depth->base.dyn.LowestPrice )
		{
			retry_flag = 1;
			break;
		}
		if( ins->depth->base.dyn.HighestPrice > old->depth->base.dyn.HighestPrice )
		{
			retry_flag = 1;
			break;
		}
		//其他情况则等待开板
		if( ins->depth->base.bid_ask.Ask == ins->depth->base.dyn.LowestPrice )
			break;
		if( ins->depth->base.bid_ask.Bid == ins->depth->base.dyn.HighestPrice )
			break;

		if( old->depth->base.bid_ask.Ask != ins->depth->base.dyn.LowestPrice && old->depth->base.bid_ask.Bid != ins->depth->base.dyn.HighestPrice)
			break;
		//查看是否有需要重新平仓的任务
		retry_flag = 1;
	}while(0);

	if( !retry_flag )
	{
		ins->user_obj->users->each( (int (*)(E15_Object *,void *))do_check_depth, ins);
		//ins->user_obj->engine->trade_users->each((int (*)(E15_Object * ,void * ))do_check_depth, ins);
	}
	else	//需要重新下单的情况
	{
		ins->user_obj->users->each( (int (*)(E15_Object *,void *))do_check_depth_retry, ins);
		//ins->user_obj->engine->trade_users->each((int (*)(E15_Object * ,void * ))do_check_depth_retry, ins);
	}
}

long TradeModuleHandler::doModuleMsg(E15_Msg * msg)
{
	if( m_share.exit_flag  )
	{
		if( msg->msg != TradeModuleMsg_Exit)
			return 0;
	}
	switch(msg->msg)
	{
	case TradeModuleMsg_Depth:
	{
		E15_TreeItem * ti = m_share.instruments.PeekItem(0, msg->s->c_str() );
		if( !ti )
			break;
		if( !ti->user_obj )
			break;
		if( msg->submsg )
			break;//历史数据，不处理

		E15_QIF_Instrument * ins = (E15_QIF_Instrument *)ti->user_obj;
		if( !ins->user_obj->engine )
			break;

		E15_QIF_DepthData * depth = ins->user_obj->engine->OnDepth(ins,msg->s,1);
		if( !depth )
			break;
		E15_QIF_DepthData * old = ins->Replace(depth);
		//更新用户持仓盈利等
		//检查是否发生了开板行为
		doUserCheckDepth(ins,old);
		ins->user_obj->engine->depth_cache->PutTail(old);
	}
		break;
	case TradeModuleMsg_Exit:
		m_share.exit_flag = 2;
		m_engine.each(engine_stop, 0);
		m_users.res->RecycleAll();
		return 1;
		break;
	case TradeModuleMsg_Init:
		Init(msg);
		break;
	case TradeModuleMsg_Start:
	{
		//TradeModuleMsg_CheckTimer
		//设置一个检测定时器
		m_share.dp->SetTimer(0, 0, 0, TradeModuleMsg_CheckTimer, 0, 1000*60, 0, &m_check_timer, 0, 0);
		Start(msg);
		return 1;
	}
		break;
	case TradeModuleMsg_Stop:
		m_share.exit_flag = 1; //不再开
		Stop(msg);	//给策略等系统留清理数据的机会
		return 1;
	case TradeModuleMsg_UserStart:
	{
		User_Handler *user = FindUser(msg->receiver);
		if( user )
			user->Start();

		UserHandlerRef * ref = (UserHandlerRef *)m_login_delay->RemoveHead(0);
		if( ref )
		{
			m_share.dp->SetTimer(0, 0, &ref->user->m_user->id, TradeModuleMsg_UserStart, 0, ref->user->m_trade->req_login_delay, 1, 0, 0, 0);
			delete ref;
		}
	}
		break;
	case TradeModuleMsg_ListUser:
	{
		TradeModuleEventUserCall * e = (TradeModuleEventUserCall *)msg->params;
		User_Handler * user = (User_Handler *)m_users.list->Head(0);
		while(user )
		{
			do
			{
				if( e->broker )
				{
					if( !user->m_user->broke.m_broker.Equal(e->broker) )
						break;
				}
				if( e->user_filter )
				{
					if( !strstr( user->m_user->base.username,e->user_filter) )
						break;
				}
				e->on_user(user->m_user,e->param);
			}while(0);

			user = (User_Handler *)user->Next();
		}
	}
		break;
	case TradeModuleMsg_SelectUser:
	{
		User_Handler * user = 0;
		TradeModuleEventUserCall * e = (TradeModuleEventUserCall *)msg->params;
		if( msg->receiver->id )
		{
			user = FindUser(msg->receiver);
		}
		else
		{
			 user = (User_Handler * )m_users.hash.LookupSI( e->user_filter,0 );
		}
		if( user )
			e->user = user->m_user;
	}
		break;
	case TradeModuleMsg_LoadUser:
	{
		TradeModuleEventUserCall * e = (TradeModuleEventUserCall *)msg->params;
		int cnt = e->sa->Size();
		for( int i=0; i< cnt; i++ )
		{
			AddUser(e->sa->At(i)->c_str(),"default",0);
		}
	}
		break;
	case TradeModuleMsg_AddUser:
	{
		AddUser(msg);
		break;
	}
	case TradeModuleMsg_CheckTimer:
	{
		E15_SystemApi::GetDayTime(&msg->receiver->h,&msg->receiver->l);
		m_engine.each( (int (*)(E15_BrokerEngineItem * ,void *))do_engine_check_timer,msg);

		User_Handler * user = (User_Handler *)m_users.list->Head(0);
		while(user )
		{
			user->m_trade->OnCheckTimer(msg->receiver->h,msg->receiver->l);
			user = (User_Handler *)user->Next();
		}
	}
		break;
	case TradeModuleMsg_UpdateDominant:
		m_engine.each( (int (*)(E15_BrokerEngineItem * ,void *))do_engine_update_dominant,msg);
		break;
	
	case TradeModuleMsg_ReLogin:
	{
		E15_String * s = (E15_String *)msg->params;
		User_Handler * user = (User_Handler * )m_users.hash.LookupSI( s->c_str(),0 );
		if( !user )
			break;

		const char * info_path = getenv("E15_Stock_Broker_Info");
		const char * module_path = getenv("E15_Stock_Modules_Path");
		if( !module_path)
			module_path = "../modules/";
		E15_String broker_addr;
		
		if( info_path )
		{
			broker_addr.Sprintf("%s/%s",info_path,user->m_user->broke.m_broker.c_str());
		}
		else
		{
			broker_addr.Sprintf("%s/broker/info/%s",module_path,user->m_user->broke.m_broker.c_str());	
		}

		E15_Ini ini;
		ini.Read(broker_addr.c_str() );

		//获得地址信息
		int addr_index = 0;

		//user->m_user
		if( user->m_trade )
		{
			//重新设置地址
			const char * trade_addr;
			do
			{
				if( !ini.SetSection("broker.%s.addr[%d]",user->m_trade_addr_type.c_str(),addr_index) )
					break;
				addr_index++;
				trade_addr = ini.ReadString("trade", 0);
				if( trade_addr )
					user->m_user->broke.m_trade->SetServerAddr(trade_addr);
			}while( addr_index < 10 );
			user->m_trade->RestartTrade();
		}
		if( !user->m_user->broke.m_quote )
			break;
		if( user->m_user->quote_login_ok )
			break;

		if( user->m_user->broke.m_quote_broker != user->m_user->broke.m_broker )
		{		
			if( info_path )
			{
				broker_addr.Sprintf("%s/%s",info_path,user->m_user->broke.m_broker.c_str());
			}
			else
			{
				broker_addr.Sprintf("%s/broker/info/%s",module_path,user->m_user->broke.m_broker.c_str());	
			}

			ini.Read(broker_addr.c_str() );
		}

		const char * quote_addr;
		addr_index = 0;
		do
		{
			if( !ini.SetSection("broker.%s.addr[%d]",user->m_quote_addr_type.c_str(),addr_index) )
				break;
			addr_index++;
			quote_addr = ini.ReadString("quote", 0);
			if( quote_addr )
				user->m_user->broke.m_quote->SetServerAddr(quote_addr);
		}while( addr_index < 10 );
		user->m_user->broke.m_quote->Stop();
		user->m_user->broke.m_quote->ReLogin(1);
	}
		break;
	case TradeModuleMsg_SyncInstrument:
		doSyncInstrument(msg->v);
		break;
	default:
		break;
	}

	return 0;
}

void TradeModuleHandler::call_user_handler(E15_Msg * msg,void (User_Handler::*hf)(E15_Msg *))
{
	if( msg->receiver->id == m_share.broadcast.id)
	{
		User_Handler * user = (User_Handler *)m_users.list->Head(0);
		while(user )
		{

			(user->*hf)(msg);
			user = (User_Handler *)user->Next();
		}
		return ;
	}
	User_Handler *user = FindUser(msg->receiver);
	if( !user )
		return ;

	(user->*hf)(msg);
	return ;
}

void TradeModuleHandler::call_trade_handler(E15_Msg * msg,void (Trade_Handler::*hf)(E15_Msg *))
{
	if( msg->receiver->id == m_share.broadcast.id)
	{
		User_Handler * user = (User_Handler *)m_users.list->Head(0);
		while(user )
		{

			(user->m_trade->*hf)(msg);
			user = (User_Handler *)user->Next();
		}
		return ;
	}
	User_Handler *user = FindUser(msg->receiver);
	if( !user )
		return ;

	(user->m_trade->*hf)(msg);
	return ;
}

long TradeModuleHandler::doNetMsg(E15_Msg * msg)
{
	if( m_share.exit_flag > 0 )
		return 0;//网络消息不处理
	if( m_share.quote_only )
		return 0;

	call_trade_handler(msg,&Trade_Handler::OnAppMsg );
	return 0;
}

long TradeModuleHandler::doTaskMessage(E15_Msg * msg)
{
	if( m_share.exit_flag > 0 )
	{
		//只处理平仓请求
		if( msg->msg != Trade_Msg_StrategeClose2 )
			return 0;
	}

	if( m_share.quote_only )
		return 0;

	call_trade_handler(msg,&Trade_Handler::OnTaskMsg );

	return 0;
}

long TradeModuleHandler::doDriverMessage(E15_Msg * msg)
{
	if( m_share.exit_flag > 0 )
		return 0;

	call_user_handler(msg,&User_Handler::OnDriverMsg );

	return 0;
}

long TradeModuleHandler::doApiMessage(E15_Msg * msg)
{
	if( m_share.exit_flag > 0 )
	{
		//只处理平仓请求
		if( msg->msg != Trade_Msg_StrategeClose2 )
			return 0;
	}

	if( m_share.quote_only )
		return 0;

	if( msg->receiver->id == m_share.broadcast.id)
	{
		User_Handler * user = (User_Handler *)m_users.list->Head(0);
		while(user )
		{
			user->OnAppMsg(msg);
			user = (User_Handler *)user->Next();
		}
		return 0;
	}
	User_Handler *user = FindUser(msg->receiver);
	if( !user )
		return 0;

	user->OnAppMsg(msg);
	return 0;
}

long TradeModuleHandler::doTradeMessage(E15_Msg * msg)		//交易消息
{
	if( m_share.exit_flag > 1 )
		return 0;
	//交易消息，必须是一对一（柜台<--->用户）
	User_Handler *user = FindUser(msg->receiver);
	if( !user )
	{
		m_share.triger->Printf(0, "Broker_Handler::doTradeMessage(%ld) 未找到[%u:%u] 对应的用户\n",msg->msg,msg->receiver->h,msg->receiver->l);
		E15_Debug::Log(0, "Broker_Handler::doTradeMessage(%ld) 未找到[%u:%u] 对应的用户\n",msg->msg,msg->receiver->h,msg->receiver->l);
		return 0;
	}
	user->m_trade->OnTradeMsg(msg);
	return 0;
}


const char * time_status_info[] =
{
	"盘前",
	"非交易",
	"连续交易",
	"集合竞价报单",
	"集合竞价价格平衡",
	"集合竞价撮合",
	"收盘"
};

const char * get_time_status_info(long status)
{
	const char * status_msg = "其他不可交易时段";
	do
	{
		if( status < TradingTime_BeforeTrading )
			break;
		if( status > TradingTime_Closed)
			break;
		status_msg = time_status_info[status- TradingTime_BeforeTrading];
	}while(0);

	return status_msg;
}

struct on_arbitrage_params
{
	ModuleShare * share;
	E15_BrokerEngineItem * engine;

};

int on_arbitrage_ins(E15_QIF_Instrument * ins,on_arbitrage_params * p)
{
	E15_TreeItem * ti = p->share->instruments.GetItem(0, ins->nick_id);
	if( ti->user_obj )
		return 0; //重复的，不再处理
	ti->user_obj = ins;
	if( ins->nick_id != ins->info->base->id )
	{
		ti = p->share->instruments.GetItem(0, ins->nick_id);
		ti->user_obj = ins;
	}

	ins->product->update_flag = 0;
	if( ins->user_obj )
		return 0;
	InstrumentUserInfo * iui = new InstrumentUserInfo;
	iui->engine = p->engine;
	ins->SetData(iui, Del_InstrumentUserInfo);
	//上层看到的全部是映射后的名字，统一处理
	iui->app_ins = p->share->triger->OnInstrumentInfo(ins,ins->depth_data );

	UserHandlerRef * ref = (UserHandlerRef *)p->engine->instrument_users->Head(0);
	while( ref)
	{
		ref->user->OnNewInstrument(ins);
		ref = (UserHandlerRef *)ref->Next();
	}

	ins->first_create = 0;
	return 0;
}

void TradeModuleHandler::doInitInstrument(E15_QIF_Instrument * ins)
{
	if( ins->info->base->ExpireDate < DefQuote.day )
		return ;
	E15_TreeItem * ti = m_share.instruments.GetItem(0, ins->nick_id);
	if( ti->user_obj )
		return ; //重复的，不再处理
	if( !ins->subscribed )
		DefQuote.api->SubscribeMarketData(ins->info->base->id,&ins->info->product->exchange_info);
	ti->user_obj = ins;
	if( ins->nick_id != ins->info->base->id )
	{
		ti = m_share.instruments.GetItem(0, ins->info->base->id);
		ti->user_obj = ins;
	}

	if( ins->product->update_flag )
	{
		ins->product->update_flag = 0;
	}
	if( ins->user_obj )
		return;
	InstrumentUserInfo * iui = new InstrumentUserInfo;
	iui->engine = DefQuote.engine;
	ins->SetData(iui, Del_InstrumentUserInfo);
	//上层看到的全部是映射后的名字，统一处理
	iui->app_ins = m_share.triger->OnInstrumentInfo(ins,ins->depth_data );

	UserHandlerRef * ref = (UserHandlerRef *)DefQuote.engine->instrument_users->Head(0);
	while( ref)
	{
		ref->user->OnNewInstrument(ins);
		ref = (UserHandlerRef *)ref->Next();
	}

	ins->first_create = 0;

}

int trade_module_on_product(E15_QIF_Product * p,void * obj)
{
	return 0;
}

int trade_module_on_ins(E15_QIF_Instrument * ins,void * obj)
{
	((TradeModuleHandler*)obj)->doInitInstrument(ins);
	return 0;
}

void TradeModuleHandler::doSyncInstrument(E15_Value * vt )
{

	if( !DefQuote.engine )
		return ;

	E15_InstrumentImportCallback cb;
	cb.obj = this;
	cb.on_product = trade_module_on_product;
	cb.on_ins = trade_module_on_ins;

	E15_SystemApi::GetDayTime(&DefQuote.day,0);

	DefQuote.engine->m_cache->Import(vt, &cb);

}

long TradeModuleHandler::doEngineInsMessage(E15_Msg * msg)	//合约列表消息
{
	if( m_share.exit_flag > 1 )
		return 0;

	E15_BrokerEngineItem * engine = m_engine.PeekEngine(msg->receiver);
	if( !engine )
		return 0;
	switch( msg->msg)
	{
	case E15_Broker_Instrument_Msg_Info:	//合约列表信息
		{
			//获得一个新的合约
			E15_QIF_Instrument * ins = engine->m_store->WriteInstrument( &((E15_QIF_InstrumentInfo *) msg->params)->info,engine->trading_day);
			if( !ins )
				return 0;

			//合约ID全局映射，便于快速查找
			E15_TreeItem * ti = m_share.instruments.GetItem(0, ins->nick_id);
			if( ti->user_obj )
				return 0; //重复的，不再处理

			ti->user_obj = ins;
			if( ins->nick_id != ins->info->base->id )
			{
				ti = m_share.instruments.GetItem(0, ins->info->base->id);
				ti->user_obj = ins;
			}

			if( ins->product->update_flag )
			{
				engine->m_store->WriteProduct(ins->info, engine->trading_day);
				ins->product->update_flag = 0;
			}
			if( ins->user_obj )
				return 0;
			InstrumentUserInfo * iui = new InstrumentUserInfo;
			iui->engine = engine;
			ins->SetData(iui, Del_InstrumentUserInfo);
			//上层看到的全部是映射后的名字，统一处理
			iui->app_ins = m_share.triger->OnInstrumentInfo(ins,ins->depth_data );

			UserHandlerRef * ref = (UserHandlerRef *)engine->instrument_users->Head(0);
			while( ref)
			{
				ref->user->OnNewInstrument(ins);
				ref = (UserHandlerRef *)ref->Next();
			}

			ins->first_create = 0;
			return 0;
		}
		break;
	case E15_Broker_Instrument_Msg_Finish:
	{
		E15_Queue * remove = engine->OnInstrumentQueryFinish(msg->submsg,m_share.triger);
		E15_QIF_Instrument * ins = (E15_QIF_Instrument *)remove->Head(0);
		while( ins )
		{
			m_share.triger->OnInstrumentRemove(ins->info);

			m_share.instruments.Remove(0, ins->nick_id);
			m_share.instruments.Remove(0, ins->info->base->id);

			ins = (E15_QIF_Instrument *)ins->Next();
		}

		if( m_share.arbitrage.Length() > 0 )
		{
			on_arbitrage_params pp;
			pp.share = &m_share;
			pp.engine = engine;
			engine->m_cache->InitArbitrage(m_share.arbitrage.c_str(),(int (*)(E15_QIF_Instrument *,void *)) on_arbitrage_ins, &pp);
		}
		UserHandlerRef * ref = (UserHandlerRef *)engine->instrument_users->Head(0);
		while( ref)
		{
			if( ref->user->m_user->broke.m_trade )
				ref->user->m_trade->OnInstrumentQueryFinish(engine->trading_day);
			ref = (UserHandlerRef *)ref->Next();
		}

		m_share.triger->OnInstrumentFinish();

//		E15_Debug::Printf(0, "%s 订阅行情 api obj=%p\n",engine->api_name,engine->quote_api);
		engine->ReSubscribeMd(engine->quote_api, 0);
	}
		engine->m_store->Write();
		break;
	case E15_Broker_Instrument_Msg_InsStatus:
	case E15_Broker_Instrument_Msg_ProductStatus:
	{
		unsigned int day = 0;
		unsigned int t = 0;
		const char * id = ((E15_String *)msg->params)->c_str();

//		const char * ptr = id;
		E15_f_ReadVal(id,day);
		E15_f_ReadVal(id,t);

//		const char * status_msg = get_time_status_info(msg->submsg);

		int flag = 0;
		if( E15_Broker_Instrument_Msg_InsStatus == msg->msg )
		{
			E15_QIF_Instrument * ins = engine->OnInstrumentStatus( id, msg->submsg ,day,t,flag,1);
			if( !ins )
				break;
			if( flag  ) //可交易状态
			{
				m_share.triger->OnInstrumentStatus(ins->info, msg->submsg, day, t); //可以作相关清理工作等
				if( msg->submsg == TradingTime_Continous)
				{
					UserHandlerRef * ref = (UserHandlerRef *)engine->instrument_users->Head(0);
					while( ref)
					{
						ref->user->m_trade->OnInstrumentStatus(ins->nick_id, msg->submsg, day, t);
						ref = (UserHandlerRef *)ref->Next();
					}
				}
			}
//			E15_Debug::PrintfNT(0, "[%u:%u] api=%s 合约 %s %s 当前交易状态为 %d (%s) \n",day,t,engine->api_name,ins->info->id,ins->info->name,msg->submsg,status_msg );
//			E15_Debug::Log(0, "api=%s 合约 %s %s 当前交易状态为 %d (%s) \n",engine->api_name,ins->info->id,ins->info->name,msg->submsg,status_msg );
			break;
		}

		E15_QIF_Product * p = engine->OnProductStatus(id, msg->submsg ,day,t,flag,1);
		if( !p )
			break;

		m_share.triger->OnProductStatus(&p->base, msg->submsg, day, t); //可以作相关清理工作等
		do
		{
			if( !flag )
				break;
			E15_QIF_Instrument * ins = (E15_QIF_Instrument *)p->instruments->Head(0);
			if( !ins )
				break;
			
			if( msg->submsg != TradingTime_Continous)
				break;
			while( ins )
			{				
				UserHandlerRef * ref = (UserHandlerRef *)engine->instrument_users->Head(0);
				while( ref)
				{
					ref->user->m_trade->OnInstrumentStatus(ins->nick_id, msg->submsg, day, t);
					ref = (UserHandlerRef *)ref->Next();
				}
				ins = (E15_QIF_Instrument *)ins->Next();
			}
		} while (0);

//		E15_Debug::PrintfNT(0, "[%u:%u] api=%s 产品 %s %s 当前交易状态为 %d (%s)\n",day,t,engine->api_name,p->id,p->name,msg->submsg ,status_msg);
//		E15_Debug::Log(0, "api=%s 产品 %s %s 当前交易状态为 %d (%s)\n",engine->api_name,p->id,p->name,msg->submsg ,status_msg);
	}
		break;
	case E15_Broker_Instrument_Msg_CheckDiscard:
	{
		E15_ContractInfo * info = (E15_ContractInfo*)msg->params;
		return engine->m_cache->Discard(info->base,info->product);
	}
		break;
	default:
		break;
	}
	return 0;
}

int TradeModuleHandler::doOnDepth(E15_BrokerEngineItem * engine,E15_QIF_DepthData * depth,int is_settlement)
{
	E15_TreeItem * ti = m_share.instruments.PeekItem(0, depth->id );
	if( !ti )
		return 0;
	if( !ti->user_obj )
		return 0;
	E15_QIF_Instrument * ins = (E15_QIF_Instrument *)ti->user_obj;
	depth->depth->minute.minute = ins->product->Minute(depth->depth->base.nTime);
	
	if( is_settlement )
	{
		if( ins->depth->fix.SettlementPrice != depth->depth->fix.SettlementPrice )
		{
			ins->SetSettlement(depth->depth->fix.SettlementPrice);
			m_share.triger->OnSettlementPrice(ins->user_obj->app_ins, depth);
		}
	}

	if( !engine->OnDepth(ins,depth,0) )
		return 1;
	E15_QIF_DepthData * old = ins->Replace(depth);
	if( !m_share.quote_only )
		doUserCheckDepth(ins,old);
	//更新用户持仓盈利

	if( ins->user_obj->app_ins )
	{
		m_share.triger->OnDepth(ins->user_obj->app_ins, depth, old);
	}
	engine->depth_cache->PutTail(old);
	return 1;
}

long TradeModuleHandler::doEngineQuoteMessage(E15_Msg * msg)	//行情消息
{
	if( m_share.exit_flag > 1 )
		return 0;

	E15_BrokerEngineItem * engine = m_engine.PeekEngine(msg->receiver);
	if( !engine )
		return 0;
	UserHandlerRef * ref = 0;

	switch( msg->msg)
	{
	case E15_Broker_Quote_Msg_DisConnected:
		//需要请求登录
		engine->OnQuoteDisconnected();

		//if( engine->quote_api
		ref = (UserHandlerRef *)engine->instrument_users->Head(0);
		while( ref)
		{
			ref->user->m_user->quote_login_ok = 0;
			m_share.triger->OnQuoteDisConnect(ref->user->m_user,engine->trading_day);
			ref = (UserHandlerRef *)ref->Next();
		}
		break;
	case E15_Broker_Quote_Msg_LoginOk:
	{
		unsigned int day = 0;
		unsigned int t = 0;
		const char * nbuf = ((E15_String*)msg->params)->c_str();

		E15_f_ReadVal(nbuf,day);
		E15_f_ReadVal(nbuf,t);

		int is_change = 0;
		if( day > engine->trading_day )
		{
			is_change = 1;
			engine->trading_day = msg->receiver->h;
		}
		engine->OnQuoteLoginOk(day,t,is_change);
		ref = (UserHandlerRef *)engine->instrument_users->Head(0);
		while( ref)
		{
			ref->user->m_user->quote_login_ok = 1;
			m_share.triger->OnQuoteLoginOk(ref->user->m_user,engine->trading_day);
			ref = (UserHandlerRef *)ref->Next();
		}

		do
		{
			if( !engine->quote_api )
				break;
			if( !engine->engine->quote_mgr )
				break;
			if( !engine->instrument_callback )
				break;
			if( !engine->engine->quote_mgr->IsSupportQueryInstrument() )
				break;
			engine->QueryInstrument(engine->trading_day,engine->quote_api,engine->instrument_callback);
		}while(0);

		DefQuote.day = day;
		E15_Debug::Printf(0, "%s 重订阅行情 api obj=%x\n\n\n",engine->api_name,engine->quote_api);
		engine->ReSubscribeMd(engine->quote_api, 1);
	}
		break;
	case E15_Broker_Quote_Msg_LoginFailed: //登录失败，需要重新登录，一般发生在15~21:00间
	{
		ref = (UserHandlerRef *)engine->instrument_users->Head(0);
		while( ref)
		{
			m_share.triger->OnQuoteDisConnect(ref->user->m_user,engine->trading_day);
			ref = (UserHandlerRef *)ref->Next();
		}
	}
		break;
	case E15_Broker_Quote_Msg_Depth:		 			//深度行情信息
	case E15_Broker_Quote_Msg_DepthArray:
	{
		if( m_depth_group_cur == m_depth_group_seq )
		{
			m_depth_group_cnt = 1;
			m_depth_group_seq++;
			m_share.dp->Push(msg->sender,msg->receiver,E15_Broker_Quote_Msg_DepthCheckGroup,m_depth_group_seq,0,0);
		}
		else
		{
			m_depth_group_cnt++;
		}
		if( msg->msg == E15_Broker_Quote_Msg_Depth)
		{
			if( doOnDepth(engine,(E15_QIF_DepthData *)msg->params,msg->submsg) )
				msg->params = 0;
		}
		else
		{
			E15_QIF_DepthDataRef * ref = (E15_QIF_DepthDataRef *)msg->q->RemoveHead(0);
			while( ref )
			{
				if( doOnDepth(engine,(E15_QIF_DepthData *)ref->depth,ref->is_settlement) )
					ref->depth = 0;
				delete ref;
				ref = (E15_QIF_DepthDataRef *)msg->q->RemoveHead(0);
			}
		}
	}
		break;
	case E15_Broker_Quote_Msg_DepthCheckGroup:
		m_depth_group_cur = msg->submsg;
//		E15_Debug::Log(0,"depth group cnt = %lu\n",m_depth_group_cnt);
		m_depth_group_cnt = 0;
		break;
	default:
		break;
	}
	return 0;
}


////----------------------------------------

long TradeModuleHandler::AddUser(E15_Msg * msg)
{
	TradeModuleEventUserCall * e = (TradeModuleEventUserCall*)msg->params;

	const char * username = e->vt->BytesS("n",0);
	const char * api_full = e->vt->BytesS("api",0);
	const char * broker = e->vt->BytesS("b",0);
	const char * id = e->vt->BytesS("id",0);
	const char * pwd = e->vt->BytesS("pwd",0);
	const char * type = e->vt->BytesS("t",0);
	const char * auth_key = e->vt->BytesS("auth",0);

	if( !api_full )
		return 0;
	if( !auth_key )
		auth_key = "CFFT";

	long init_money = e->vt->BaseS("money");
	const char * quote = 0;
	if( e->vt->BaseS("quote") )
		quote = api_full;

	int is_req_ok = 0;
	do
	{
		if( !api_full )
			break;
		if( !username)
			break;
		if( !broker)
			break;
		if( !id )
			break;
		if( !pwd )
			break;
		if( !type )
			break;
		is_req_ok = 1;
	}while(0);

	if( !is_req_ok )
	{
		m_share.triger->Printf(0,"!!!!!!!!!!!!添加用户::请求参数不正确\n");
		E15_Debug::Log(0,"!!!!!!!!!!!!添加用户::请求参数不正确\n");
		return 0;
	}

	E15_BrokerEngineItem * engine = get_engine_by_full(api_full);
	if( !engine )
	{
		m_share.triger->Printf(0,"!!!!!!!!!!!!添加用户失败::未找到交易引擎 %s\n",api_full);
		E15_Debug::Log(0,"!!!!!!!!!!!!添加用户::未找到交易引擎%s\n",api_full);
		return 0;
	}

	User_Handler *h = AddUser(engine,engine,"default",username,init_money,api_full,broker,id,pwd,type,auth_key);
	if( !h )
		return 0;

	e->user = h->m_user;
	do
	{
		if( !quote )
			break; //不使用插件，则只能是通过quote_server来获取行情
		h->m_user->quote_engine = engine;
/*		h->m_user->broke.quote_callback =new QuoteCallbackHelper(m_users.dp ,&engine->id,engine->depth_cache);
		h->m_user->broke.quote_callback->Disable(1);*/

		if( engine->quote_api ) //同一个api，只创建一个行情订阅器，减少句柄消耗，减少订阅数和网络消耗
			break;
		h->InitQuote(engine,broker, id, pwd,type);
		if( h->m_user->broke.m_quote )
			 h->m_user->broke.quote_callback->Disable(0);

		engine->instrument_callback = h->m_user->broke.instrument_callback;
		engine->quote_api = h->m_user->broke.m_quote;

	}while(0);

	m_share.triger->OnUserInit(h->m_user,0);
	UserHandlerRef * ref = new UserHandlerRef;
	ref->user = h;
	m_login_delay->PutTail(ref);

	if( m_login_delay->Count() == 1 )
	{
		ref = (UserHandlerRef *)m_login_delay->RemoveHead(0);
		m_share.dp->SetTimer(0, 0, &ref->user->m_user->id, TradeModuleMsg_UserStart, 0, ref->user->m_trade->req_login_delay, 1, 0, 0, 0);
	}

	return 1;
}

class ModuleUserContainer : public E15_Object
{
public:
	ModuleUserContainer(){ h = 0;};
	virtual ~ModuleUserContainer(){ Reset();};

	virtual void Reset(){delete h;h = 0;}

public:
	User_Handler * h;
};


E15_Object * create_user_handler(UserCreateParams * p)
{
	if( p->users->hash.LookupSI( p->name,0 ) )
	{
		E15_Debug::Printf(0, "AddUser(api=%s broker=%s user=%s) 失败,用户已经存在 \n",p->api,p->broker_id,p->account);
		E15_Debug::Log(0, "AddUser(api=%s broker=%s user=%s) 失败,账户已经存在 \n",p->api,p->broker_id,p->account);
		return 0; //用户已存在
	}
	E15_String broker_hash;
	broker_hash.Sprintf("%s@%s",p->broker_id,p->account);
	if( p->users->hash.LookupSI( broker_hash.c_str(),1 ) )
	{
		E15_Debug::Printf(0, "AddUser(api=%s broker=%s user=%s) 失败,broker/user已经被使用 \n",p->api,p->broker_id,p->account);
		E15_Debug::Log(0, "AddUser(api=%s broker=%s user=%s) 失败,broker/user 已经被使用 \n",p->api,p->broker_id,p->account);
		return 0; //用户已存在
	}

	ModuleUserContainer * c = new ModuleUserContainer;
	User_Handler * h = new User_Handler();
	c->h = h;

	p->users->hash.SetAtSI(h, p->name,0);
	p->users->hash.SetAtSI(h, broker_hash.c_str(),1);

	return c;
}


void ReadBroker(E15_Ini * ini,E15_String * broker,E15_String * user,E15_String * pwd,const char * safe_pwd);

User_Handler * TradeModuleHandler::AddUser(const char * user,const char * group,int quote_only)
{
	E15_Ini user_ini;
	E15_Ini * ini = &user_ini;

	E15_String broker_file;
	broker_file.Sprintf("../users/%s/%s/user.ini",group,user);

	if( !ini->Read(broker_file.c_str() ) )
	{
		return 0;
	}
	ini->SetSection("driver");

	const char * api_trade = ini->ReadString("trade",0);
	const char * api_quote = ini->ReadString("quote",0);
	E15_BrokerEngineItem * trade_engine = 0;
	do
	{
		if( !api_trade )
		{
			if( quote_only )
				break;
			m_share.triger->Printf(0,"!!!!!!!!!!!!未配置账户%s的api类型\n",user);
			E15_Debug::Log(0,"!!!!!!!!!!!!未配置账户%s的api类型\n",user);
			return 0;

		}
		trade_engine = get_engine_by_full(api_trade);
		if( !trade_engine )
		{
			m_share.triger->Printf(0,"!!!!!!!!!!!!添加用户%s失败::未找到交易引擎 %s\n",user,api_trade);
			E15_Debug::Log(0,"!!!!!!!!!!!!添加用户%s失败::未找到交易引擎%s\n",user,api_trade);
			return 0;
		}
	}while(0);


	E15_BrokerEngineItem * quote_engine = 0;
	if( api_quote )
	{
		quote_engine = get_engine_by_full(api_quote);
	}
	E15_String broker;
	E15_String id;
	E15_String pwd;
	long init_money = 0;
	ini->SetSection("user.trade");
	ini->Read("money",init_money);
	const char * type = ini->ReadString("type","default"); //账号对应席位的网络配置(info目录下柜台文件中[broker]<type>)
	const char * auth_key = ini->ReadString("auth","CFFT");
	ReadBroker(ini, & broker,& id,& pwd,0);

	E15_BrokerEngineItem * e = trade_engine;
	if( quote_engine != trade_engine )
		e = 0;
	User_Handler *h = AddUser(trade_engine,e,group,user,init_money,api_trade,broker.c_str(),id.c_str(),pwd.c_str(),type,auth_key);
	if( !h )
		return h;

	do
	{
		if( !quote_engine )
			break;

		h->m_user->quote_engine = quote_engine;
		if( ! h->m_user->broke.quote_callback )
		{
			h->m_user->broke.quote_callback = new QuoteCallbackHelper(m_users.dp ,&quote_engine->id,quote_engine->depth_cache);//CreateQuoteCallback(m_users.dp ,&engine->id,quote_engine->depth_cache);
			h->m_user->broke.quote_callback->Disable(1);
		}

		if( quote_engine->quote_api )
			break;

		h->m_user->broke.quote_callback->Disable(0);
		if( ini->SetSection("user.quote") )
		{
			type = ini->ReadString("type","default"); //账号对应席位的网络配置(info目录下柜台文件中[broker]<type>)
			broker.Reset();
			id.Reset();
			pwd.Reset();
			ReadBroker(ini, & broker,& id,& pwd,0);
		}

		h->InitQuote(quote_engine, broker.c_str(), id.c_str(), pwd.c_str(),type);
		if( !h->m_user->broke.m_quote )
		{
			h->m_user->broke.quote_callback->Disable(1);
			break;
		}
		quote_engine->instrument_callback = h->m_user->broke.instrument_callback;
		quote_engine->quote_api = h->m_user->broke.m_quote;
		if( !trade_engine->quote_api )
			trade_engine->quote_api = h->m_user->broke.m_quote;
	}while(0);

	m_share.triger->OnUserInit(h->m_user,0);

	UserHandlerRef * ref = new UserHandlerRef;
	ref->user = h;
	m_login_delay->PutTail(ref);

	if( m_login_delay->Count() == 1 )
	{
		ref = (UserHandlerRef *)m_login_delay->RemoveHead(0);
		m_share.dp->SetTimer(0, 0, &ref->user->m_user->id, TradeModuleMsg_UserStart, 0, ref->user->m_trade->req_login_delay, 1, 0, 0, 0);
	}

	return h;
}

User_Handler * TradeModuleHandler::AddUser(E15_BrokerEngineItem * engine,E15_BrokerEngineItem * quote_engine,const char * group,const char * username,long init_money, const char * api,const char * broker_id,const char * user,const char * pwd,const char * master_slave,const char * auth_key )
{
	E15_Id rid;
	UserCreateParams ucp;

	ucp.users = &m_users;
	ucp.group = group;
	ucp.api = api;
	ucp.name = username;
	ucp.account = user;
	ucp.broker_id = broker_id;
	ucp.money = init_money;

	ModuleUserContainer * c = (ModuleUserContainer *)m_users.res->Alloc(&ucp, & rid);
	if( !c )
		return 0;
	if( !c->h )
	{
		m_users.res->Recycle(&rid);
		return 0;
	}

	unsigned int user_index = m_users.res->ToIndex(&rid);
	c->h->Init(&m_share,user_index, &rid, group,username, init_money);

	m_users.list->PutTail(c->h);

	do
	{
		if(!quote_engine)
			break;
		if( quote_engine == engine )
		{
			if( engine->quote_api )
				break; //行情交易同一个引擎
		}
		if( quote_engine->quote_api ) //同一个api，只创建一个行情订阅器，减少句柄消耗，减少订阅数和网络消耗
			break;
		//创建行情引擎
		c->h->InitQuote(quote_engine, broker_id, user, pwd, master_slave);
		if( !c->h->m_user->broke.m_quote )
			break;
		quote_engine->quote_api = c->h->m_user->broke.m_quote;

		if( !m_share.quote_only )
			break; //交易引擎可以查询合约列表
		if( !quote_engine->engine->quote_mgr )
			break;
		if( !quote_engine->engine->quote_mgr->IsSupportQueryInstrument())
			break;
		quote_engine->instrument_callback = c->h->m_user->broke.instrument_callback;
		c->h->m_user->ins_engine = quote_engine;
		return c->h;
	}while(0);

	if( !engine )
		return c->h;
	c->h->InitTrade(engine, broker_id, user, pwd, master_slave,auth_key);
	if( !c->h->m_user->broke.m_trade )
	{
		E15_String broker_hash;
		broker_hash.Sprintf("%s@%s",broker_id,user);
		m_users.hash.RemoveSI(username,0);
		m_users.hash.RemoveSI(broker_hash.c_str(), 1);
		m_users.res->Recycle(&rid);

		return 0;
	}
	return c->h;
}

User_Handler * TradeModuleHandler::FindUser(E15_Id * user_id)
{
	ModuleUserContainer * c = (ModuleUserContainer *)m_users.res->Peek(user_id);
	if( !c )
		return 0 ;
	return c->h ;
}


E15_QuoteCallback * CreateQuoteCallback(E15_Dispatch * dispatch,E15_Id * engine_id ,E15_Queue * cache)
{
	return new QuoteCallbackHelper(dispatch,engine_id,cache);
}

E15_InstrumentCallback * CreateInstrumentCallback(E15_Dispatch * dispatch,E15_Id * engine_id )
{
	return new InstrumentCallbackHelper(dispatch,engine_id);
}

E15_TradeCallback * CreateTradeCallback(E15_Dispatch * dispatch,E15_Id * user_id ,E15_Log * log)
{
	return new TradeCallbackHelper(dispatch,user_id,log);
}
