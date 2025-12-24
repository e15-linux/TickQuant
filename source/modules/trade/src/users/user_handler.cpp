#include <stdlib.h>
#include <string.h>
#include <stdio.h>

#include "E15_debug.h"
#include "E15_system.h"
#include "E15_file.h"
#include "E15_ini.h"

#include "user_handler.h"
#include "user_helper.h"
#include "trade_handler.h"

#include "broker_msg.h"
#include "user_data.h"

#include "position_instrument.h"
#include "user_api_msg.h"

#include "order_item.h"

#include "trade_task.h"

User_Handler::User_Handler()
{
	m_user = 0;
	m_trade = 0;
}

User_Handler::~User_Handler()
{
	Stop();

	delete m_trade;
	delete m_user;
}

void Delete_InstrumentTradeInfo(void * obj)
{
	delete (InstrumentTradeInfo*)obj;
}

void on_charge_info(const char * ins,const E15_QIF_RateParams * rate,void * obj)
{
	((InstrumentUserDataBundle * )obj)->charge = *rate->charge;
	((InstrumentUserDataBundle * )obj)->margin = *rate->margin;
}

void User_Handler::OnNewInstrument(E15_QIF_Instrument * ins)
{
	E15_Id bundle_id;
	InstrumentUserDataBundle * bundle = (InstrumentUserDataBundle*)ins->user_obj->users->Alloc(m_user->base.index,this,&bundle_id);
	if( !bundle )
		return ;
	if( bundle->trade_obj )
		return ;
	ProductUserDataBundle * product = 0;
	E15_TreeItem * ti = m_user->product_info->GetItem(0,ins->product->base.id);
	if( !ti->user_obj)
	{
		ti->user_obj = ins->product;
		ti->ext_obj = new ProductUserDataBundle;
		((ProductUserDataBundle*)ti->ext_obj)->id = ins->product->base.id;
		ti->ext_obj_del_func = E15_CxxObject_Delete;
	}

	product = (ProductUserDataBundle*)ti->ext_obj;
	ti = product->ins_list.GetItem(0,ins->nick_id);
	ti->user_obj = bundle;

	bundle->h = this;
	bundle->UserId.id = m_user->id.id;
	bundle->ins = ins;
	bundle->trade_obj = new InstrumentTradeInfo;
	bundle->trade_obj->bundle = bundle;

	m_user->trade_info_list->PutTail( bundle->trade_obj );

	bundle->info.pos = &bundle->trade_obj->position;
	bundle->trade_obj->log = m_user->data->log;
	if( m_user->module->quote_only )
		return ;

	m_trade->m_trade.trade_record->LoadCharge(bundle,on_charge_info,ins->nick_id);
}

int copy_ins_from_engine(E15_QIF_Instrument * ins,User_Handler * h)
{
	E15_TreeItem * ti = h->m_user->module->instruments.PeekItem(0, ins->nick_id);
	if( !ti )
		return 0;
	if( !ti->user_obj )
		return 0;
	h->OnNewInstrument( (E15_QIF_Instrument *)ti->user_obj );
	return 0;
}

E15_QuoteCallback * CreateQuoteCallback(E15_Dispatch * dispatch,E15_Id * engine_id ,E15_Queue * cache);
E15_TradeCallback * CreateTradeCallback(E15_Dispatch * dispatch,E15_Id * user_id ,E15_Log * log);
E15_InstrumentCallback * CreateInstrumentCallback(E15_Dispatch * dispatch,E15_Id * engine_id );

void User_Handler::Init(ModuleShare * m,unsigned int user_index,E15_Id *user_id,const char * group,const char * username,long init_money)
{
	if( m_user )
		return ;
	m_user = new E15_TradeUserHelper(m,username);
	m_user->base.index = user_index;
	m_trade = new Trade_Handler(m_user);

	m_user->trade = &m_trade->m_trade;
	m_user->base.capital = init_money;
	m_user->id.id = user_id->id;
	m_user->broke.trade_callback = CreateTradeCallback(m->dp,user_id, m_user->data->log);

	if( m->quote_only )
	{
		m_trade->confirm_qry = 1;
		m_trade->confirm_ok = 1;
		m_trade->account_ok = 1;	//资金查询完成
		m_trade->order_ok = 1;		//订单查询完成
		m_trade->position_ok = 1;	//持仓查询完成
		m_trade->task_load_ok = 1;
		return;
	}
	m_trade->m_trade.Init();
	m_user->data->history = m_trade->m_trade.trade_record;
	m_user->data->limit = m_trade->m_trade.m_limit;

	E15_String limit_db;
	limit_db.Sprintf("../users/%s/%s/rundata/limit.db",group,username);
	m_trade->m_trade.m_limit->LoadConf(limit_db.c_str() );
	m_trade->m_trade.trade_record->Init("../users/%s/%s/rundata/",group,username);

}


void ReadBroker(E15_Ini * ini,E15_String * broker,E15_String * user,E15_String * pwd,const char * safe_pwd);

void User_Handler::InitTrade(E15_BrokerEngineItem * engine,const char * broker_id,const char * user,const char * pwd,const char * master_slave ,const char * auth_key)
{
	if( !m_user )
	{
		E15_Debug::Printf(0, "User_Handler::InitTrade,请先正确调用Init(E15_Dispatch * ,E15_Id *userid,const char * username,long init_money) 初始化用户\n");
		return ;
	}

	if( !engine->engine->trade_mgr )
	{
		E15_Debug::Printf(0, "User_Handler::InitTrade ::交易引擎%s未正确加载\n",engine->api_name);
		return ;
	}
	m_trade_addr_type = master_slave;

	m_user->base.magnification = engine->engine->trade_mgr->GetMagnification();
	m_user->ins_engine = engine;
	m_user->broke.m_username.Strcpy(engine->api_name );
	m_user->base.apiname = m_user->broke.m_username.c_str();

	E15_String run_path;
	const char * runtime_temp_dir = getenv("E15_App_TempData");
	if( !runtime_temp_dir )
		runtime_temp_dir = "../temp_data";
	run_path.Sprintf("%s/trade/%s/",runtime_temp_dir,m_user->data->info->username);
	m_user->broke.m_trade = engine->CreateTrade(this,run_path.c_str(),&m_user->broke);
	if( !m_user->broke.m_trade )
	{
		E15_Debug::Printf(0, "%s 创建交易api失败\n",m_user->data->info->username);
		m_user->broke.trade_callback->Log(0, "%s 创建交易api失败\n",m_user->data->info->username);
		return ;
	}

	if( auth_key )
		m_user->broke.m_trade->SetUserProductInfo(auth_key);
	else
		m_user->broke.m_trade->SetUserProductInfo("nothing");

	m_trade->req_login_delay = engine->engine->trade_mgr->LoginDelay();
	m_trade->m_mgr.order_mgr.SetSpi(m_user->broke.m_trade,m_user->module->dp,&m_user->module->driver);
	if( !m_user->broke.m_trade->NeedConfirmSettle())
	{
		m_trade->confirm_qry = 1;
		m_trade->confirm_ok = 1;
	}
	if( !m_user->broke.instrument_callback )
		m_user->broke.instrument_callback = CreateInstrumentCallback(m_user->module->dp,&engine->id);

	engine->m_cache->Each((int (*)(E15_QIF_Instrument *,void *))copy_ins_from_engine,this);

	E15_String broker_addr;
	const char * info_path = getenv("E15_Stock_Broker_Info");
	const char * module_path = getenv("E15_Stock_Modules_Path");
	if( !module_path)
		module_path = "../modules/";
	
	if( info_path )
	{
		broker_addr.Sprintf("%s/%s",info_path,broker_id);
	}
	else
	{
		broker_addr.Sprintf("%s/broker/info/%s",module_path,broker_id);
	}

	E15_Ini ini;
	ini.Read(broker_addr.c_str() );

	ini.SetSection("broker");
	const char * gm_user = ini.ReadString("gm_user",0);
	m_user->broke.m_broker_name = ini.ReadString("name",broker_id);

	m_user->base.broker_name = m_user->broke.m_broker_name.c_str();

	const char * real_broker = ini.ReadString("id",broker_id);
	const char * trade_addr = 0;
	do
	{
		const char * sec = ini.SetSection("broker.%s.trade",master_slave);
		if( sec )
		{
			trade_addr = ini.ReadString("addr", 0);
			if( trade_addr )
				break;
		}
		sec = ini.SetSection("broker.%s.addr[0]",master_slave);
		if( !sec )
			break;
		trade_addr = ini.ReadString("trade", 0);
	} while (0);
	
	m_user->broke.m_broker.Strcpy(broker_id);
	m_user->broke.m_Account.Strcpy(user);

	m_user->base.broker_id = m_user->broke.m_broker.c_str();
	m_user->base.account = m_user->broke.m_Account.c_str();

	unsigned int day = 0;
	unsigned int ms = 0;
	E15_SystemApi::GetDayTime(&day,&ms);

	do
	{
		if( !m_user->broke.m_trade->NeedAuthen() )
			break;

		//这里必须初始化appid 和 auth_code
		if( !ini.SetSection("auth.%s",auth_key) )
		{
			E15_Debug::Printf(0, "警告：%s@%s 未配置穿透监管的认证码\n",m_user->data->info->username,broker_id);
			E15_Debug::Log(0, "警告：%s@%s 未配置穿透监管的认证码\n",m_user->data->info->username,broker_id);

			break ;
		}

		E15_String appid;
		E15_String authcode;
		ReadBroker(&ini,0,&appid,&authcode,0);


		E15_Debug::Printf(0, "%s@%s 使用AppID为 %s \n",m_user->data->info->username,broker_id,appid.c_str());
		E15_Debug::Log(0, "%s@%s 使用AppID为 %s \n",m_user->data->info->username,broker_id,appid.c_str());
		m_user->broke.m_trade->SetAuthenticate(appid.c_str(), authcode.c_str());
		m_user->broke.m_trade->SetPIN(gm_user, pwd);
		
	}while(0);

	if( trade_addr )
	{
		m_user->trade_addr = trade_addr;
		m_user->base.trade_addr = m_user->trade_addr.c_str();
		m_user->broke.m_trade->Init(real_broker,user, pwd,trade_addr);
	}

	int addr_index = 0;
	const char * trade_addr2 = 0;
	do
	{
		if( !ini.SetSection("broker.%s.addr[%d]",master_slave,addr_index) )
			break;
		addr_index++;
		trade_addr2 = ini.ReadString("trade", 0);
		if( trade_addr2 )
			m_user->broke.m_trade->SetServerAddr(trade_addr2);
		if( !trade_addr )
		{
			trade_addr = trade_addr2;
			m_user->trade_addr = trade_addr;
			m_user->base.trade_addr = m_user->trade_addr.c_str();
		}
	}while( addr_index < 10 );
}

const char * Init_api_addr(E15_QuoteApi * api,E15_Ini * ini,const char * addr_type)
{
	//获得地址信息
	int addr_index = 0;
	const char * addr = 0;
	const char * ret = 0;
	do
	{
		if( !ini->SetSection("broker.%s.addr[%d]",addr_type,addr_index) )
			break;
		addr_index++;
		addr = ini->ReadString("quote", 0);
		if( addr )
		{
			api->SetServerAddr(addr);
			if( !ret )
				ret = addr;
		}
	}while( addr_index < 20 );

	return ret;
}

void User_Handler::InitQuote(E15_BrokerEngineItem * engine,const char * broker_id,const char * user,const char * pwd,const char * master_slave )
{
	if( !m_user )
	{
		E15_Debug::Printf(0, "User_Handler::InitQuote,请先正确调用Init(E15_Dispatch * ,E15_Id *userid,const char * username,long init_money) 初始化用户\n");
		return ;
	}

	m_user->broke.m_quote_broker = broker_id;

	m_quote_addr_type = master_slave;
	if( engine->engine->quote_mgr )
	{
		if( !m_user->broke.instrument_callback && engine->engine->quote_mgr->IsSupportQueryInstrument() )
			m_user->broke.instrument_callback = CreateInstrumentCallback(m_user->module->dp,&engine->id);
	}

	if( m_user->broke.m_username.Length() == 0 )
		m_user->broke.m_username.Strcpy(engine->api_name );

	m_user->broke.m_quote = engine->CreateQuote(this, &m_user->broke);
    if( !m_user->broke.m_quote )
    {
		E15_Debug::Printf(0,"行情sdk api=%s 创建行情对象失败\n",engine->api_name);
		E15_Debug::Log(0,"行情sdk api=%s 创建行情对象失败\n",engine->api_name);
		return ;
    }

    if( !m_user->broke.quote_callback )
	{
    	m_user->broke.quote_callback = CreateQuoteCallback(m_user->module->dp,&engine->id,engine->depth_cache);
	}
	
	E15_String broker_addr;
	const char * info_path = getenv("E15_Stock_Broker_Info");
	const char * module_path = getenv("E15_Stock_Modules_Path");
	if( !module_path)
		module_path = "../modules/";
	
	if( info_path )
	{
		broker_addr.Sprintf("%s/%s",info_path,broker_id);
	}
	else
	{
		broker_addr.Sprintf("%s/broker/info/%s",module_path,broker_id);
	}

	E15_Ini ini;
	ini.Read(broker_addr.c_str() );

	ini.SetSection("broker");
	const char * real_broker = ini.ReadString("id",broker_id);
	//获得地址信息
	ini.SetSection("broker.%s.quote",master_slave);
	const char * quote_addr = ini.ReadString("addr", 0);

	const char * quote_addr2 = Init_api_addr(m_user->broke.m_quote,&ini,master_slave);
	if( !quote_addr )
		quote_addr = quote_addr2;
	if( quote_addr )
	{
		m_user->quote_addr = quote_addr;
		m_user->base.quote_addr = m_user->quote_addr.c_str();
		if( quote_addr != quote_addr2 )
			m_user->broke.m_quote->Init(real_broker,user, pwd,quote_addr);
	}
	else
	{
		m_user->broke.m_quote->Init(real_broker,user, pwd,"");
	}
	engine->m_cache->Each((int (*)(E15_QIF_Instrument *,void *))copy_ins_from_engine,this);
}


void User_Handler::Start()
{
	if( m_user->is_start )
		return ;
	m_user->is_start = 1;
	E15_Debug::Printf(0, "User::Start(quote_callback=%p)\n",m_user->broke.quote_callback);
	if( m_user->broke.m_trade )
		m_user->broke.m_trade->Start(m_user->broke.trade_callback, m_user->broke.instrument_callback);
	if( m_user->broke.m_quote )
		m_user->broke.m_quote->Start(m_user->broke.quote_callback);
}

void User_Handler::Stop()
{
//	m_trade->Stop();
	if( m_user->broke.m_quote )
		m_user->broke.m_quote->Stop();
	if( m_user->broke.m_trade )
		m_user->broke.m_trade->Stop();

	delete m_user->broke.m_trade;
	delete m_user->broke.m_quote;

	m_user->broke.m_quote = 0;
	m_user->broke.m_trade = 0;
	m_user->is_start = 0;
}

void User_Handler::OnCheckTimer(unsigned int day,unsigned int ms)
{
	if( m_trade )
	m_trade->OnCheckTimer(day,ms);

}

void User_Handler::OnDriverMsg(E15_Msg * msg )
{
	switch(msg->msg)
	{
	case E15_Broker_Trade_Msg_Timer_QrySettmentInfo:
		if( m_user->broke.m_trade->QuerySettlementInfo() )
			break;
		m_trade->confirm_ok = 1;
		m_trade->confirm_qry = 1;
		m_trade->InitQuery( m_trade->m_tradingday );

		break;
	case E15_Broker_Trade_Msg_Timer_SettmentConfirm:
		m_user->broke.m_trade->ConfirmSettlementInfo();
		break;
	case E15_Broker_Trade_Msg_Timer_QueryAccount:
		m_user->broke.m_trade->QueryTradingAccount();
		break;
	case E15_Broker_Trade_Msg_Timer_QueryInstrument:
		m_trade->doQueryInstrument();
		break;
	case E15_Broker_Trade_Msg_Timer_QueryOrder:
		m_user->broke.m_trade->QueryOrder();
		break;
	case E15_Broker_Trade_Msg_Timer_QueryPosition:
		m_user->broke.m_trade->QueryPosition();
		break;
	case E15_Broker_Trade_Msg_Timer_QueryCommissionRate:	//手续费
	{
		m_trade->query_Commission_all = m_user->broke.m_trade->QueryAllCommissionRate();
		if( m_trade->query_Commission_all )
			break;
		MarginCommisionQueryTask * task = (MarginCommisionQueryTask *)m_user->query_mgr.task->Peek(&((E15_TradeQryId*)msg->params)->id);
		if( !task )
			break;
		m_user->broke.m_trade->QueryCommissionRate( task->qry_id,task->bundle.product->exchange,&((E15_TradeQryId*)msg->params)->id);
	}
		break;
	case E15_Broker_Trade_Msg_Timer_QueryMarginRate: //保证金查询
	{
		MarginCommisionQueryTask * task = (MarginCommisionQueryTask *)m_user->query_mgr.task->Peek(&((E15_TradeQryId*)msg->params)->id);
		if( !task )
			break;
		m_trade->query_Margin_all = m_user->broke.m_trade->QueryAllMargin();
		if( m_trade->query_Margin_all )
		{
			m_user->query_mgr.list->RemoveAll(); //清除队列，保证只查一次
			m_user->query_mgr.task->RecycleAll();
		}
		else
		{
			m_user->broke.m_trade->QueryMargin( task->qry_id,task->bundle.product->exchange,&((E15_TradeQryId*)msg->params)->id );
		}
	}
		break;
	case E15_Broker_Trade_Msg_ReLoginTimerTriger:
		if( !m_user->base.login_ok )
		{
			m_trade->req_login_delay_timer = 0;
			m_user->broke.m_trade->ReLogin();
		}
		if( !m_user->broke.m_quote )
			break;
		if( m_user->quote_login_ok )
			break;
		m_user->broke.m_quote->Stop();
		m_user->broke.m_quote->ReLogin();

		break;
	case E15_Broker_Trade_Msg_Timer_RedoCancel:
	{
		if( m_user->module->quote_only )
			break;
		Order_TimerInfo * oi = (Order_TimerInfo*)msg->params;
		Trader_OrderItem * order = m_trade->m_mgr.order_mgr.PeekOrder(oi->sid);
		if( !order )
			break;
		if( order->order.order->order_day < m_trade->m_tradingday )
		{
			//跨交易日，直接撤单成功
			Trader_UserTask * task = order->task;
			m_trade->m_mgr.order_mgr.OrderTriger(oi->ins,order,order->order.Order_Volume,order->order.Trade_Volume,1);
			m_user->module->triger->OnOpenFailed( m_user,oi->ins->user_obj->app_ins,&task->callback ,"跨交易日订单失效，撤单" );
			if( !task->arbitrage)
				delete task;
		}
		else
		{
			m_trade->m_mgr.order_mgr.Cancel(order,oi->ins,1);
		}
	}
	
	default:
		break;
	}
	return ;
}

int do_list_pos(HistoryPosRef * ref,E15_TradeUserHelper * user)
{
	if( !ref->item->ins->user_obj->app_ins )
		return 0;
	user->module->triger->RspQryPisition(user, ref->item->ins->user_obj->app_ins, ref->history->pos);
	return 0;
}

void User_Handler::OnAppMsg(E15_Msg * msg )
{
	switch( msg->msg )
	{
	case E15_UserApi_Msg_ConfirSettlement:
		if( msg->submsg )
		{
			m_trade->m_confirm_day = m_trade->m_tradingday;
			m_trade->InitQuery( m_trade->m_tradingday );
		}
		else
		{
			if( m_user->broke.m_trade )
			m_user->broke.m_trade->Stop();
			if( m_user->broke.m_quote )
			m_user->broke.m_quote->Stop();
		}
		break;
	case E15_UserApi_Msg_PositionInfo:
		m_trade->m_trade.position->each( (int (*)(E15_Object *,void *))do_list_pos,m_user);
		m_user->module->triger->RspQryPisition(m_user, 0, 0);
		break;
	case E15_UserApi_Msg_Open:
	{
		UserApiEvent * e = (UserApiEvent*)msg->params;
		InstrumentUserDataBundle * bundle = m_user->FindBundle(e->s->c_str() );
		if( !bundle )
			return ;
		m_trade->m_mgr.doUserOpen(bundle,e->order_price,e->direct,e->volume,e->mode);
		//doUserOpen(BrokerInstrumentItem * item,int direct, int vol)
	}
	break;
	case E15_UserApi_Msg_Close:
	{
		UserApiEvent * e = (UserApiEvent*)msg->params;
		InstrumentUserDataBundle * bundle = m_user->FindBundle( e->s->c_str() );
		if( !bundle )
			return ;
		m_trade->m_mgr.doUserClose(bundle,e->order_price,e->direct,e->volume,e->mode);
	}
		break;
	case E15_UserApi_Msg_SyncTimer:
		m_user->module->triger->OnSyncTimer(m_user, &m_user->module->stamp.all[msg->submsg] );
		break;
	case E15_UserApi_Msg_HighSpeedOn:
		m_user->module->triger->OnHighSpeedDriver(m_user, &m_user->module->stamp.all[msg->submsg] );
		break;
	case E15_UserApi_Msg_HighSpeedOff:
		break;
	case E15_UserApi_Msg_HighCancelOrder:
	{
		UserApiEvent * e = (UserApiEvent*)msg->params;
		m_trade->doCancelOrder(e->ins,e->s);
	}
		break;
	case E15_UserApi_Msg_ClearTask:
		break;
	case E15_UserApi_Msg_ClearPos:
		break;
	default:
		break;
	}
}
