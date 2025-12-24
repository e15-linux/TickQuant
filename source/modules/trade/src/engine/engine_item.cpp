#include <stdlib.h>
#include "E15_debug.h"
#include "E15_system.h"
#include "engine_item.h"
#include "E15_file.h"

#include <string.h>
#include "user_data.h"
#include "user_handler.h"
#include "user_helper.h"

#include "broker_ctrl.h"

E15_BrokerApi::E15_BrokerApi()
{
	trade_callback = 0;
	instrument_callback = 0;
	quote_callback = 0;

	trade_ref = 0;
	quote_ref = 0;
	ins_ref = 0;

	m_quote = 0;
	m_trade = 0;
	m_ins = 0;	//合约列表查询api

}

E15_BrokerApi::~E15_BrokerApi()
{
	if( trade_ref )
	{
		trade_ref->callback = 0;
		delete trade_ref;
	}
	if( quote_ref )
	{
		quote_ref->callback = 0;
		delete quote_ref;
	}
}


E15_BrokerEngineItem::E15_BrokerEngineItem(TimeStampGroup * tg,const char * api,const char * trade_so,const char * quote_so,const char * version )
{
//	auth_type = auth;
	quote_relogin_flag = 0;
	m_time_stamp = tg;
	ins_api = 0;
	quote_api = 0;
	instrument_callback = 0;
	depth_cache = new E15_Queue(1,0);
	status_cache = new E15_Queue(0,0);

	trade_users = new E15_Queue(0,0);

	instrument_users = new E15_Queue(0,0);

	m_cache = Create_E15_InstrumentCache();
	m_store = Create_E15_InstrumentStore();

	E15_String product_ini;
	const char * module_path = getenv("E15_Stock_Modules_Path");
	if( !module_path )	
		module_path = "../modules";

	product_ini.Sprintf("%s/broker/drivers/%s/%s/product.ini",module_path,api,version);

	if( !E15_FileApi::Exist(product_ini.c_str() ) )
	{
		product_ini.Sprintf("%s/broker/drivers/%s/product.ini",module_path,api);
	}

	m_cache->Init(product_ini.c_str() );

	engine = new E15_BrokerEngine;
	engine->Init(api, trade_so, quote_so,version);

	api_name = engine->api_name;
	api_path = engine->api_path;

	E15_String ins_sav_path;
	ins_sav_path.Sprintf("%s/var/%s/",api_path,version);
	unsigned int day;
	E15_SystemApi::GetDayTime(&day, 0);
	m_store->Init(m_cache, ins_sav_path.c_str(),day);

	trading_day = 0;
	query_day = 0;
	m_ins_req_day = 0; //当前发出合约查询的日期

	is_login_time = 0;
}

E15_BrokerEngineItem::~E15_BrokerEngineItem()
{
	delete engine;

	delete m_store;
	delete m_cache;
	delete trade_users;

	delete instrument_users;

	delete status_cache;
	delete depth_cache;

}

int E15_BrokerEngineItem::IsLoginTime(unsigned int day, unsigned int t)
{
	if( engine->trade_mgr )
		return engine->trade_mgr->IsLoginTime(day, t);
	if( engine->quote_mgr )
		return engine->quote_mgr->IsLoginTime(day, t);

	return 0;
}

class StatusReportEvt : public E15_QueueItem
{
public:
	E15_String id;
	int status;
	unsigned int day;
	unsigned int t;

	int type;

public:
	StatusReportEvt() {};
	virtual ~StatusReportEvt(){};
};

int cmp_status_time(unsigned int t1,unsigned int t2)
{
	if( t1 <= 1530*100 )
		t1 += 24*10000;
	if( t2 <= 1530*100)
		t2 += 24*10000;

	if( t1 < t2 )
		return 1;
	return 0;
}

struct BrokerStatus
{
	ExchangeTimeStamp * time_sync;
	long diff;
	int status;
};

int do_status_triger(UserHandlerRef * ref,BrokerStatus * p)
{
	if( p->status == TradingTime_Continous )
		ref->user->m_user->module->triger->OnOpenQuotation(ref->user->m_user,p->time_sync);
	else
		ref->user->m_user->module->triger->OnCloseQuotation(ref->user->m_user,p->time_sync);

	return 0;
}

E15_QIF_Instrument * E15_BrokerEngineItem::OnInstrumentStatus(const char * id,int status ,unsigned int day,unsigned int t,int &flag,int cache)
{
	flag = 0;
	if( query_day < trading_day ) //还没查询完，则只缓存
	{
		if( !cache )
			return 0;
		E15_TreeItem * ti = status_cache_map.GetItem(1, id);
		if( !ti )
			return 0;
		if( ti->user_obj )
		{
			StatusReportEvt * e = (StatusReportEvt * )ti->user_obj;
			do
			{
				if( e->day < day )
					break;
				if( e->day > day )
					return 0;
				if( cmp_status_time(e->t,t ) )
					break;
				return 0;
			}while(0);

			e->status = status;
			e->day = day;
			e->t = t;
			return 0;
		}

		StatusReportEvt * e = new StatusReportEvt;
		e->id.Strcpy(id);
		e->type = 1;
		e->status = status;
		e->day = day;
		e->t = t;
		status_cache->PutTail(e);
		ti->user_obj = e;
		return 0;
	}
	E15_QIF_Instrument * ins = m_cache->PeekInstrument(id);
	if( !ins )
		return 0;
	if( ins->info->product->is_trading == status )
		return 0;
	ins->product->base.is_trading = status;
	ins->product->is_trading = status;

	do
	{
		if( ins->time_status_id.uuid == 0 )
			break;
		if( ins->time_status_id.day < day )
			break;
		if( ins->time_status_id.day > day )
			return 0;
		if( cmp_status_time(ins->time_status_id.time,t ) )
			break;
		return 0;
	}while(0);



	if( t >= 240000 )
		return 0;//融航资管非正常数据

	unsigned int t_local = 0;
	E15_SystemApi::GetDayTime(0,&t_local);
	ins->time_status_id.day = day;
	ins->time_status_id.time = t;

	BrokerStatus sp;
	sp.status = status;

	sp.diff = E15_SystemApi::DiffTime(t_local,t*1000);
	sp.time_sync = TimeSynchronous(ins->product,t,t_local,sp.diff);

	do
	{
		if( !cache )
			break;
		if( sp.diff > 2*60*1000)
			break;
		if( sp.diff < -2*60*1000)
			break;
		flag = 1;
		if( !sp.time_sync )
			break;
		trade_users->each( (int (*)(E15_Object * ,void * ))do_status_triger,&sp);

	}while(0);

	return ins;
}

/*
int update_trading_status(E15_QIF_Instrument * ins,void * obj)
{
	ins->info->product->is_trading = ((E15_QIF_Product*)obj)->is_trading;
	return 0;
}

*/
E15_QIF_Product * E15_BrokerEngineItem::OnProductStatus(const char * id,int status,unsigned int day,unsigned int t,int &flag,int cache)
{
	flag = 0;
	if( query_day < trading_day )
	{
		if( !cache )
			return 0;
		E15_TreeItem * ti = status_cache_map.GetItem(0, id);
		if( !ti )
			return 0;
		if( ti->user_obj )
		{
			StatusReportEvt * e = (StatusReportEvt * )ti->user_obj;

			do
			{
				if( e->day < day )
					break;
				if( e->day > day )
					return 0;
				if( cmp_status_time(e->t,t ) )
					break;
				return 0;
			}while(0);

			e->status = status;
			e->day = day;
			e->t = t;
			return 0;
		}

		StatusReportEvt * e = new StatusReportEvt;

		ti->user_obj = e;
		e->id.Strcpy(id);
		e->status = status;
		e->type = 0;
		e->day = day;
		e->t = t;

		status_cache->PutTail(e);
		return 0;
	}
	E15_QIF_Product * p = m_cache->PeekProduct(id);
	if( !p )
		return 0;

	if( p->is_trading == status )
		return 0;
	p->is_trading = status ;
	p->base.is_trading = p->is_trading;

	//p->Each(update_trading_status,p);

	do
	{
		if( p->time_status_id.uuid == 0 )
			break;
		if( p->time_status_id.day < day )
			break;
		if( p->time_status_id.day > day )
			return 0;
		if( cmp_status_time(p->time_status_id.time,t ) )
			break;
		return 0;
	}while(0);

	if( t > 240000 )
		return 0;

	p->time_status_id.day = day;
	p->time_status_id.time = t;

	BrokerStatus sp;
	sp.status = status;
	unsigned int t_local = 0;
	E15_SystemApi::GetDayTime(0,&t_local);
	sp.diff = E15_SystemApi::DiffTime(t_local,t*1000);
	sp.time_sync = TimeSynchronous(p,t,t_local,sp.diff);
	do
	{
		if( sp.diff > 2*60*1000)
			break;
		if( sp.diff < -2*60*1000)
			break;
		if( !cache ) // 不用缓存，表示该消息本身就是缓存的，刚启动时的消息
			break;

		flag = 1;
		if( !sp.time_sync )
			break;
		trade_users->each( (int (*)(E15_Object * ,void * ))do_status_triger,&sp);
	}while(0);
	return p;
}

const char * get_time_status_info(long status);
E15_Queue * E15_BrokerEngineItem::OnInstrumentQueryFinish(unsigned int day,E15_TradeTriger * triger)
{
	if( trading_day < day )
		trading_day = day;

	E15_Queue * expired = m_cache->ReSort(trading_day);
	m_store->Write();
	//更新状态
	query_day = trading_day;
	int flag;
	StatusReportEvt * e = (	StatusReportEvt * )status_cache->Head(0);
	while( e )
	{
		//const char * status_msg = get_time_status_info(e->status);
		if( e->type )
		{
			E15_QIF_Instrument * ins = OnInstrumentStatus(e->id.c_str(),e->status,e->day,e->t,flag,0);
			if( ins )
			{
				triger->OnInstrumentStatus(ins->info, e->status, e->day, e->t);
//				E15_Debug::PrintfNT(0, "[%u:%u] api=%s 合约 %s %s 当前交易状态为 %d (%s) \n",day,e->t,api_name,ins->info->id,ins->info->name,e->status,status_msg );
//				E15_Debug::Log(0, "合约 api=%s %s %s 当前交易状态为 %d (%s) \n",api_name,ins->info->id,ins->info->name,e->status,status_msg );
			}
		}
		else
		{
			E15_QIF_Product * p = OnProductStatus(e->id.c_str(),e->status,e->day,e->t,flag,0);
			if( p )
			{
				triger->OnProductStatus(&p->base, e->status, e->day, e->t);
//				E15_Debug::PrintfNT(0, "[%u:%u] api=%s 产品 %s %s 当前交易状态为 %d (%s)\n",day,e->t,api_name,p->id,p->name,e->status ,status_msg);
//				E15_Debug::Log(0, "api=%s 产品 %s %s 当前交易状态为 %d (%s)\n",api_name,p->id,p->name,e->status ,status_msg);
			}
		}
		e = (StatusReportEvt * )e->Next();
	}

	status_cache_map.Remove();
	status_cache->RemoveAll();

	return expired;
}

ExchangeTimeStamp * GetTimeStamp(TimeStampGroup * tg,int ExchangeId )
{
	ExchangeTimeStamp * ret = &tg->m_other_time;
	switch( ExchangeId )
	{
	case FUTURE_CN_CFFEX:	//中金
		ret = &tg->m_CFFEX_time;
		break;
	case FUTURE_CN_SHFE:	//上期
		ret = &tg->m_SHFE_time;
		break;
	case FUTURE_CN_DCE:	//大连
		ret = &tg->m_DCE_time;
		break;
	case FUTURE_CN_CZCE:	//郑商
		ret = &tg->m_CZCE_time;
		break;
	case FUTURE_CN_INE:	//能源
		ret = &tg->m_INE_time;
		break;
	case FUTURE_CN_GFEX:	//广期
		ret = &tg->m_GFEX_time;
		break;		
	default:
		break;
	}
	return ret;
}

ExchangeTimeStamp * E15_BrokerEngineItem::TimeSynchronous(E15_QIF_Product * p,unsigned int t,unsigned t_local,long diff)
{
	if( 0 == query_day )
		return 0;

	ExchangeTimeStamp * ret = GetTimeStamp(m_time_stamp,p->base.exchange_type);

	if( ret->TradingDay == trading_day && ret->timeStamp == t )
		return 0;

	ret->TradingDay = trading_day;
	ret->timeStamp = t;
	ret->diff = diff;

	if( diff > 2*60*1000)
		return 0; //2分钟以上，没有意义
	if( diff < -2*60*1000)
		return 0; //2分钟以上，没有意义

/*
	E15_Debug::Printf(0,"交易所[%s] 时间%u与本地时间误差为 %d (ms)\n",ret->exchange,ret->timeStamp,ret->diff);
	E15_Debug::Log(0,"交易所[%s] 时间%u与本地时间误差为 %d (ms)\n",ret->exchange,ret->timeStamp,ret->diff);
*/

	return ret;
}

int E15_BrokerEngineItem::CheckDiscard(E15_ContractInfo * info)
{
	return m_cache->Discard(info->base,info->product);
}

E15_QIF_DepthData * doCreateDepthData(const char * ins,E15_Queue * q)
{
	E15_QIF_DepthData * ret = (E15_QIF_DepthData *)q->RemoveHead(0);
	if( !ret )
		ret = Create_E15_QIF_DepthData(ins);
	else
	{
		ret->SetIns(ins);
	}
	return ret;
}

E15_QIF_DepthData * E15_BrokerEngineItem::OnDepth(E15_QIF_Instrument * ins,E15_String *& data,int qs)
{
	const char * id = data->c_str();
	E15_QIF_DepthData * depth = doCreateDepthData( id,depth_cache);
	if( !depth )
		return 0;

	depth->Exchange(data);
	if( !OnDepth(ins,depth,qs) )
		depth = 0;
	return depth;
}

E15_QIF_Instrument * E15_BrokerEngineItem::OnDepth(E15_QIF_Instrument * ins,E15_QIF_DepthData * depth,int from_server )
{
	if( !from_server )
	{ //不是来自行情服务器的数据，直接接口获取，需要判断是否修正
		//if( ins->info->exchange_type < FUTURE_HK_ )
		{
			//国内的交易系统交易日都会重新登录并且切换交易日
			if( trading_day > depth->depth->base.nTradeDay )
				depth->depth->base.nTradeDay = trading_day;
		}
		//修正平均价和成交额
		if( engine->AdjustDepth(ins->info,depth->depth,ins->depth) < 0 )
		{
			depth_cache->PutTail(depth); //资源回收
			return 0;//修正失败，表示该笔行情为无效数据，丢弃
		}
	}
	if( depth->depth->base.nTradeDay != ins->depth->base.nTradeDay )
	{	//交易日切换
		//昨收
		if( ins->depth->base.nTradeDay != 0 )
			m_store->UpdateInstrument(depth->id,ins->depth->base.nTradeDay,&ins->depth->base,&ins->depth->fix );

		m_store->UpdateInstrument(depth->id,depth->depth->base.nTradeDay,&depth->depth->base,&depth->depth->fix );
	}

	if(ins->nick_id != ins->info->base->id )
	{
		depth->SetIns(ins->nick_id);
	}

	return ins;
}

E15_TradeApi * E15_BrokerEngineItem::CreateTrade(User_Handler * user,const char * path,E15_BrokerApi * cb)
{
	E15_TradeApi * api = engine->CreateTrade(path);
	if( !api )
		return 0;

	cb->trade_ref = new UserHandlerRef;
	cb->trade_ref->user = user;
	cb->trade_ref->trade = api;
	cb->trade_ref->type = 0;

	trade_users->PutTail(cb->trade_ref);

	if( !cb->ins_ref )
	{
		cb->ins_ref = new UserHandlerRef;
		cb->ins_ref->user = user;
		cb->ins_ref->instrument = api;
		cb->ins_ref->type = 2;

		instrument_users->PutTail(cb->ins_ref);
	}

	return api;
}

E15_QuoteApi * E15_BrokerEngineItem::CreateQuote(User_Handler * user,E15_BrokerApi * cb)
{
	E15_String var_path;
	const char * runtime_temp_dir = getenv("E15_App_TempData");
	if( !runtime_temp_dir )
		runtime_temp_dir = "../temp_data";

	if( cb )
		var_path.Sprintf("%s/quote/%s/",runtime_temp_dir,cb->m_username.c_str());
	else
		var_path.Sprintf("%s/quote/_def_/",runtime_temp_dir);

	E15_QuoteApi * api = engine->CreateQuote( var_path.c_str() );
	if( !api )
		return 0;

	if( !user )
		return api;
	if( !cb )
		return api;

	cb->quote_ref = new UserHandlerRef;
	cb->quote_ref->user = user;
	cb->quote_ref->quote = api;
	cb->quote_ref->type = 1;
	instrument_users->PutTail(cb->quote_ref);
	do
	{
		if( cb->ins_ref )
			break;
		if( !engine->quote_mgr )
			break;
		if( !engine->quote_mgr->IsSupportQueryInstrument() )
			break;

		cb->ins_ref = new UserHandlerRef;
		cb->ins_ref->user = user;
		cb->ins_ref->instrument = api;
		cb->ins_ref->type = 2;

		instrument_users->PutTail(cb->ins_ref);
	}while(0);

	return api;
}

int E15_BrokerEngineItem::QueryInstrument(unsigned int day,E15_InstrumentApi * api,E15_InstrumentCallback * cb)
{
	if( api != ins_api )
		cb->Disable(1);
	if( day <= m_ins_req_day )
		return 0;
	if( day <= query_day )
		return 0;

	//内部出错的情况下，可能当天就不再查询合约了
	m_ins_req_day = day;
	cb->Disable(0);
	api->QueryInstrument(cb);
	ins_api = api;
	return 1;
}

#define BatchSubscribeLimitCount 4096

struct BatchSubscribeInfo
{
	const char * id_list[BatchSubscribeLimitCount];
	int cnt;
};

void E15_BrokerEngineItem::SubscribeMd(E15_QuoteApi * api,E15_QIF_Instrument * ins,int force,BatchSubscribeInfo * bsi)
{
	if( !ins )
		return ;
	if( ins->info->base->is_virtual )
		return ;
	if( E15_InstrumentType_customizedCombination == ins->info->product->type_e )
		return ;//自定义套利合约
	if( ins->subscribed && !force )
		return ;
	ins->subscribed = 1;
	if( !bsi )
	{
		api->SubscribeMarketData(ins->info->base->id,&ins->info->product->exchange_info);
		return ;
	}

	bsi->id_list[bsi->cnt] = ins->info->base->id;
	bsi->cnt++;
	if( bsi->cnt >= BatchSubscribeLimitCount)
	{
		api->SubscribeMarketData(bsi->id_list,bsi->cnt,&ins->info->product->exchange_info);
		bsi->cnt = 0;
	}
}

void E15_BrokerEngineItem::SubscribeMd(E15_QuoteApi * api,E15_QIF_Product * p,int force,BatchSubscribeInfo * bsi)
{
	if( E15_InstrumentType_customizedCombination == p->base.type_e )
		return ;//自定义套利合约
	if( !api->GetControl()->subscribe_depth(p->base.type))
		return; //不想订阅的合约
	do
	{
		if( p->base.exchange_type < FUTURE_CN_CFFEX )
			break;
		if( p->base.exchange_type >= FUTURE_HK_ )
			break;
		//国内不限制订阅数量的接口
		E15_QIF_Instrument * ins = (E15_QIF_Instrument *)p->instruments->Head(0);
		while( ins )
		{
			if( force || !ins->subscribed )
				SubscribeMd(api,ins,1, bsi);

			ins->subscribed = 1;
			ins = (E15_QIF_Instrument *)ins->Next();
		}
		return;
	}while(0);

	//外盘，限制数量
	E15_QIF_Instrument * ins = (E15_QIF_Instrument *)p->instruments->Head(0);

	int index = 0;
	while( index < 3 )
	{
		if( !ins )
			break;

		if( force || !ins->subscribed  )
		{
			ins->subscribed = 1;
			SubscribeMd(api,ins,1, bsi);
		}
		index++;
		ins = (E15_QIF_Instrument *)ins->Next();
	}
}


long E15_BrokerEngineItem::ReSubscribeMd(E15_QuoteApi * api,int force)
{
	E15_Debug::Printf(0, "E15_BrokerEngineItem::SubscribeMd api=%x ,product_cnt = %lu\n",api,m_cache->m_product->Count() );
	if( !api )
		return 0;

	BatchSubscribeInfo bsi;
	bsi.cnt = 0;

	E15_QIF_Product * p_last = 0;
	E15_QIF_Product * p = (E15_QIF_Product*)m_cache->m_product->Head(0);
	
	while( p )
	{
		p_last = p;
		SubscribeMd(api,p,force,&bsi);
		p = (E15_QIF_Product*)p->Next();
	}

	if( bsi.cnt > 0 )
	{
		api->SubscribeMarketData(bsi.id_list,bsi.cnt,&p->base.exchange_info);
		bsi.cnt = 0;
	}

	E15_Debug::Printf(0, "E15_BrokerEngineItem::SubscribeMd finish\n");
	return 0;
}

int update_dominant_sql(E15_QIF_Product * p,void * sql)
{
	const char * dominant = 0;
	const char * minor = 0;
	if( p->dominant.dominant )
		dominant = p->dominant.dominant->nick_id;
	if( p->dominant.minor )
		minor = p->dominant.minor->nick_id;

	if( !dominant )
		return 0;

	((E15_InstrumentStore*)sql)->UpdateProduct(p->depth_trade_day, &p->depth_time,p->id,dominant,minor);
	return 0;
}

int update_instrument_price(E15_QIF_Instrument * ins,void * sql)
{
	if( ins->depth->base.nTradeDay == 0 )
		return 0;//没有行情，直接返回
	((E15_InstrumentStore*)sql)->UpdateInstrument(ins->nick_id,ins->depth->base.nTradeDay,&ins->depth->base,&ins->depth->fix );
	return 0;
}

void E15_BrokerEngineItem::doUpdateDominant()
{
	m_cache->UpdateDominant(0,m_store);
	// E15_Debug::Printf(0,"debug 1\n");
	// m_cache->PrintDominant();
	// E15_Debug::Printf(0,"debug 1 end.\n");
	//更新数据库
	m_cache->Each(update_dominant_sql,m_store);
	m_cache->Each(update_instrument_price,m_store);
	//写入收盘价
	m_store->Write();
}

void E15_BrokerEngineItem::doCheckTime(unsigned int day,unsigned int ms)
{
	int lt = IsLoginTime(day, ms);
	do
	{	//确保到不可交易时间后重新登录系统
		if( quote_relogin_flag )
			break;
		if( !quote_api )
			break;
		if( lt )
			break;
		quote_api->Stop(); //非可交易时间，底层资源释放
		quote_relogin_flag = 1;
	}while(0);

	do
	{
		if( !quote_relogin_flag )
			break;
		if( !quote_api )
			break;
		if( !lt )
			break;
		quote_api->ReLogin(); //重新登录
	}while(0);

	if(  lt )
	{
		is_login_time = 1;
		return ;
	}
	if( !is_login_time )
		return ;

	is_login_time = 0;

	E15_Debug::Printf(0, "进入非交易时间，开始计算主力合约...\n");
	m_cache->UpdateDominant(0,m_store);
	//更新数据库
	m_cache->Each(update_dominant_sql,m_store);

	m_store->Write();
	//m_cache->PrintDominant();
	E15_Debug::Printf(0, "进入非交易时间，主力合约计算完毕\n");
}

void E15_BrokerEngineItem::OnQuoteDisconnected()
{
	do
	{
		if( !engine->quote_mgr )
			break;
		if( !quote_api )
			break;
		unsigned int day = 0;
		unsigned int ms = 0;
		E15_SystemApi::GetDayTime(&day,&ms);
		if( !engine->quote_mgr->IsLoginTime(day, ms) )
			break;
		quote_api->ReLogin();
		return ;
	}while(0);

	quote_relogin_flag = 1;
	if( !quote_api )
		return ;
	E15_Debug::Printf(0, "E15_BrokerEngineItem::OnQuoteDisconnected () 非交易时间，释放ctp资源\n");
	quote_api->Stop(); //非可交易时间，底层资源释放
}

void E15_BrokerEngineItem::OnQuoteConnected()
{

}

void E15_BrokerEngineItem::OnQuoteLoginOk(unsigned int day,unsigned int time,int day_is_change)
{
	if( day > trading_day )
		trading_day = day;
	quote_relogin_flag = 0;
	if( !quote_api )
		return ;

	ReSubscribeMd(quote_api, 1);
}

