#include <stdio.h>
#include <stdlib.h>

#include "E15_debug.h"
#include "E15_ini.h"
#include "E15_system.h"
#include "E15_dispatch.h"
#include "E15_file.h"
#include "E15_console.h"
#include "E15_finder.h"

#include "E15_quote_api.h"

#include "plugin_script.h"
#include "instrument_mgr.h"

void * (*func_CreateDB)(const void * app_data,int thd_index) = 0;
void (*func_ReleaseDB)(void * db_data,const void * app_data,int thd_index) = 0;

StrategyScriptPlugin::StrategyScriptPlugin(E15_StrategyPluginInitInfo * info)
{
	func_CreateDB = info->CreateDB;
	func_ReleaseDB = info->ReleaseDB;

	strategy_id = info->strategy_id;
	glue_api = 0;
	main_dir = info->plugin_dir;
	if( main_dir.tail(1)[0] != '/')
		main_dir.Addch('/');
	main_dir.Strcat("script");

    do
    {
		const char * type = "lua";
		E15_Finder ff;
		
		do
		{
			E15_String filter;
			filter.Sprintf( "%s/main.*" , main_dir.c_str());
			
			int cnt = ff.Find(filter.c_str());
			E15_File * fi = ff.First();
			while( fi )
			{
				if( !fi->IsDir() )
					break;
				fi = ff.Next();
			}
			if( !fi )
				break;
			type = fi->Suffix();
		} while (0);

		glue_api = info->script_glue_by_suffix(type);
		if( !glue_api )
		{
			E15_Debug::Log(0,"未找到 %s 对应的支持插件 \n",type);
			E15_Debug::Printf(0,"未找到 %s 对应的支持插件 \n",type);
		}
    } while (0);

	if( !glue_api )
		return;

    script.fn_main_s.Sprintf("%s/main.%s",main_dir.c_str(),glue_api->base->Type);
	script.fn_info_s.Sprintf("%s/info.%s",main_dir.c_str(),glue_api->base->Type);

	script.fn_main = script.fn_main_s.c_str();
	script.fn_info = script.fn_info_s.c_str();

	script.thd_data = 0;

	g_StrategyScriptApi.strategy_id = strategy_id;
	script.init.api = &g_StrategyScriptApi;
	if( info->CreateDB )
		g_StrategyScriptApi.db = info->CreateDB(0,0);

	script.init.dia_map = 0;
	script.init.name = &strategy.name;
	script.init.desc = &strategy.desc;
	script.init.levels = &strategy.levels;
	script.init.level_cnt = 0;
	script.init.trade_obj_cnt = 1;
	
	strategy.thread_cnt = 0;
	strategy.TradingDay = 0;
	depth_block_first = 1;
}

StrategyScriptPlugin::~StrategyScriptPlugin()
{
	int i;
	if( !glue_api )
		return;
	for( i=0; i< strategy.thread_cnt ; i++)
	{
		if( func_ReleaseDB && script.thd_data[i].data->api.db )
			func_ReleaseDB(script.thd_data[i].data->api.db,0,i);

		glue_api->base->Delete(script.thd_data[i].glue);
		Delete_E15_strategy_run_data(script.thd_data[i].data);
	}
	delete [] script.thd_data;
	if( func_ReleaseDB )
		func_ReleaseDB(script.init.api->db,0,0);
}


const char * StrategyScriptPlugin::Name() //策略名
{
	return strategy.name.c_str();
}

const char * StrategyScriptPlugin::Description() //策略描述
{
	return strategy.desc.c_str();
}

E15_Value * StrategyScriptPlugin::LevelInfo(DiaTypeMap * dia_driver) //级别描述，n = "x分钟"
{
	return &strategy.levels;
}

void StrategyScriptPlugin::OnInit(int thd_index,DiaTypeMap * map,const char * ini ,int thd_cnt)
{
	//第一个被调用的函数
	strategy.thread_cnt = thd_cnt;
	script.thd_data = new strategy_thread_data[thd_cnt];

	int i;
	for( i=0; i< strategy.thread_cnt ; i++)
	{
		script.thd_data[i].glue = 0;
		script.thd_data[i].data = 0;
		script.thd_data[i].dp = 0;
		script.thd_data[i].script_thread_data = 0;
		script.thd_data[i].msg.stack = &script.thd_data[i].StackInfo;
	}

	script.init.dia_map = map;

	temp_str.Reset();
	//E15_SystemApi::ExePath(&temp_str);

	const char * ffi_root = getenv("E15_Script_FFI_Path");
	if( !ffi_root )
		ffi_root = "../ffi/";

	temp_str.Append("%s/%s",ffi_root,glue_api->base->Type);

	E15_script_thd_data * script_thread_data = glue_api->base->thd_api->OnThreadInit(thd_index);

	glue_api->base->thd_api->PrepareCall(script_thread_data);
	glue_api->base->SetMainDir("%s",main_dir.c_str());

	E15_script_glue * glue = glue_api->base->Create(temp_str.c_str());
	glue_api->base->Run(glue,script.fn_info,(E15_script_runtime_data*)&script.init,0);
	glue_api->base->Delete(glue);
//	glue_api->base->thd_api->PostCall(script_thread_data);
	glue_api->base->thd_api->OnThreadExit(thd_index,script_thread_data);
}

void StrategyScriptPlugin::OnThreadInit(int thd_index, E15_Dispatch * dp)
{
	if( thd_index >= strategy.thread_cnt )
		return ;
	if (script.thd_data[thd_index].glue )
		return;

	const char * ffi_root = getenv("E15_Script_FFI_Path");
	if( !ffi_root )
		ffi_root = "../ffi/";
	temp_str.Reset();
	temp_str.Append("%s/%s",ffi_root,glue_api->base->Type);

	if( !script.thd_data[thd_index].script_thread_data )
	{
		script.thd_data[thd_index].script_thread_data = glue_api->base->thd_api->OnThreadInit(thd_index);
		glue_api->base->thd_api->PrepareCall(script.thd_data[thd_index].script_thread_data);
		//glue_api->base->SetMainDir("%s",main_dir.c_str());
	}
	else
		glue_api->base->thd_api->PrepareCall(script.thd_data[thd_index].script_thread_data);

	script.thd_data[thd_index].data = Create_E15_strategy_run_data();
	script.thd_data[thd_index].data->api.strategy_id = strategy_id;
	script.thd_data[thd_index].dp = dp;

	script.thd_data[thd_index].glue = glue_api->base->Create(temp_str.c_str() );
	script.thd_data[thd_index].msg.api = &script.thd_data[thd_index].data->api;
	
	script.thd_data[thd_index].data->api.db = 0;
	if( func_CreateDB )
		script.thd_data[thd_index].data->api.db = func_CreateDB(0,thd_index);	

	glue_api->base->Run(script.thd_data[thd_index].glue,script.fn_main,(E15_script_runtime_data*)script.thd_data[thd_index].data,(struct E15_dispatch_ **)script.thd_data[thd_index].dp->cObj);	
	glue_api->base->thd_api->PostCall(script.thd_data[thd_index].script_thread_data);
}

void StrategyScriptPlugin::OnThreadStop(int thd_index)
{
	if( !script.thd_data[thd_index].script_thread_data )
		return;
	glue_api->base->thd_api->PrepareCall(script.thd_data[thd_index].script_thread_data);
	glue_api->base->thd_api->OnThreadExit(thd_index,script.thd_data[thd_index].script_thread_data);
	script.thd_data[thd_index].script_thread_data = 0;
}

long long StrategyScriptPlugin::call_strategy(int thd_index,int msg_index,int msg_ext,void * ptr,long long ret_def )
{
	// if( thd_index >= strategy.thread_cnt )
	// 	return ;
	E15_script_msg * msg = glue_api->msg->CreateMsg();
	msg->msg_type = msg_index; 
	msg->msg_ext = msg_ext;
	msg->ptr = ptr;
	msg->ret = ret_def;

	long long *ret = &msg->ret;
	glue_api->base->thd_api->PrepareCall(script.thd_data[thd_index].script_thread_data);
	glue_api->msg->PushMsg(script.thd_data[thd_index].glue,&msg);
	glue_api->base->thd_api->PostCall(script.thd_data[thd_index].script_thread_data);
	return *ret;
}

int StrategyScriptPlugin::OnCmd(int thd_index, E15_String * cmd  )
{
	if( thd_index >= strategy.thread_cnt )
		return 0;

	if( cmd->Equal("reload") )
	{
		glue_api->base->Reload(script.thd_data[thd_index].glue,script.fn_main);	
		script.thd_data[thd_index].msg.s = &main_dir;
		int ret = call_strategy(thd_index,10,0,&script.thd_data[thd_index].msg);
		return 1;
	}

	int ret = call_strategy(thd_index,9,0,&script.thd_data[thd_index].msg);
	return ret;
}

void strategy_ins_cache_del(StrategyInsCacheData * c)
{
	delete c;
}

int StrategyScriptPlugin::OnInit(int thd_index,E15_StrategyBundle * bundle,E15_StrategyTradeItem * first_pos,DiaTypeMap * dia_driver)
{
	script.thd_data[thd_index].msg.bundle = bundle;
	script.thd_data[thd_index].msg.init.first_pos = first_pos;
	script.thd_data[thd_index].msg.init.dia_driver = dia_driver;
	script.thd_data[thd_index].msg.init.level_cnt = script.init.level_cnt;

	script.thd_data[thd_index].msg.level = 0;

	long long def = 0;
	if( bundle->ins->info->base->master_flag == 1 )
		def = 1;

	int ret = call_strategy(thd_index,1,0,&script.thd_data[thd_index].msg,def);


	StrategyInsCacheData * cache = new StrategyInsCacheData;
	cache->level = script.thd_data[thd_index].msg.level;
	bundle->SetData(cache,(void (*)(void *))strategy_ins_cache_del);
	return ret;
}

void StrategyScriptPlugin::SetThread(int thd_index,E15_StrategyBundle * bundle)
{
	script.thd_data[thd_index].msg.bundle = bundle;
	if( bundle->data )
		script.thd_data[thd_index].msg.level = ((StrategyInsCacheData	 *)bundle->data)->level;
	else
		script.thd_data[thd_index].msg.level = 0;
	call_strategy(thd_index,1,1,&script.thd_data[thd_index].msg);
}

void StrategyScriptPlugin::OnInsRemove(int thd_index,E15_StrategyBundle * bundle)
{
	script.thd_data[thd_index].msg.bundle = bundle;
	script.thd_data[thd_index].msg.level = ((StrategyInsCacheData	 *)bundle->data)->level;
	call_strategy(thd_index,1,2,&script.thd_data[thd_index].msg);
}

int StrategyScriptPlugin::OnDominantChange(int thd_index,E15_StrategyBundle * bundle)
{
	script.thd_data[thd_index].msg.bundle = bundle;
	script.thd_data[thd_index].msg.level = ((StrategyInsCacheData	 *)bundle->data)->level;
	long long def = 0;
	if( bundle->ins->info->base->master_flag == 1 )
		def = 1;
	return call_strategy(thd_index,1,3,&script.thd_data[thd_index].msg,def);
}

int StrategyScriptPlugin::Enable(int thd_index,E15_StrategyBundle * bundle,int flag)
{
	script.thd_data[thd_index].msg.bundle = bundle;
	script.thd_data[thd_index].msg.data.flag = flag;
	script.thd_data[thd_index].msg.level = ((StrategyInsCacheData	 *)bundle->data)->level;
	return call_strategy(thd_index,1,4,&script.thd_data[thd_index].msg,flag);
}


int StrategyScriptPlugin::OnReInit(int thd_index,E15_StrategyBundle * bundle,E15_StrategyTradeItem * first_pos,DiaTypeMap * dia_driver)
{
	if( !bundle->data )
		return 0;
	script.thd_data[thd_index].msg.bundle = bundle;
	script.thd_data[thd_index].msg.init.first_pos = first_pos;
	script.thd_data[thd_index].msg.init.dia_driver = dia_driver;
	script.thd_data[thd_index].msg.level = ((StrategyInsCacheData	 *)bundle->data)->level;

	long long def = 0;
	if( bundle->ins->info->base->master_flag == 1 )
		def = 1;	
	int ret = call_strategy(thd_index,1,5,&script.thd_data[thd_index].msg,def );

	((StrategyInsCacheData	 *)bundle->data)->level = script.thd_data[thd_index].msg.level;
	return ret;
}

void StrategyScriptPlugin::DeInit(int thd_index,E15_StrategyBundle * bundle)
{
	script.thd_data[thd_index].msg.bundle = bundle;
	script.thd_data[thd_index].msg.level = ((StrategyInsCacheData	 *)bundle->data)->level;
	call_strategy(thd_index,1,6,&script.thd_data[thd_index].msg);

	delete (StrategyInsCacheData	 *)bundle->data;
	bundle->data = 0;
}

void StrategyScriptPlugin::OnDepth(int thd_index,E15_StrategyBundle * bundle,const MarketDepthFull * depth,int history_flag )
{
	script.thd_data[thd_index].msg.bundle = bundle;
	script.thd_data[thd_index].msg.data.depth = depth;
	script.thd_data[thd_index].msg.data.flag = history_flag;
	script.thd_data[thd_index].msg.level = ((StrategyInsCacheData	 *)bundle->data)->level;

	call_strategy(thd_index,0,0,&script.thd_data[thd_index].msg);
}

void StrategyScriptPlugin::OnDia(int thd_index,E15_StrategyBundle * bundle,const MarketDepthFull * depth,DiaItem * di,int history_flag )
{
	script.thd_data[thd_index].msg.bundle = bundle;
	script.thd_data[thd_index].msg.data.depth = depth;
	script.thd_data[thd_index].msg.data.di = di;
	script.thd_data[thd_index].msg.data.flag = history_flag;

	script.thd_data[thd_index].msg.level = ((StrategyInsCacheData	 *)bundle->data)->level;

	call_strategy(thd_index,0,1,&script.thd_data[thd_index].msg);
}


void StrategyScriptPlugin::OnDepth(int thd_index,E15_StrategyBundle * bundle,const E15_DepthMinBlock * min_block,int history_flag )
{
	DepthMinBlockData data;
	data.info = min_block->info;
	data.items = &min_block->items;
	script.thd_data[thd_index].msg.bundle = bundle;
	script.thd_data[thd_index].msg.data.min_block = &data;
	script.thd_data[thd_index].msg.data.flag = history_flag;
	script.thd_data[thd_index].msg.level = ((StrategyInsCacheData	 *)bundle->data)->level;

	if( depth_block_first )
	{
		depth_block_first = 0;
		//E15_Debug::Printf(0,"$$$$$$$$$$$$$$$$$ StrategyScriptPlugin::OnDepth,%u:%u\n",min_block->info->minute.day,min_block->info->minute.time );
	}
	call_strategy(thd_index,0,2,&script.thd_data[thd_index].msg);
}


void StrategyScriptPlugin::OnInstrumentStatus(int thd_index,E15_StrategyBundle * bundle,int status)
{
	script.thd_data[thd_index].msg.bundle = bundle;
	script.thd_data[thd_index].msg.data.status = status;
	script.thd_data[thd_index].msg.level = ((StrategyInsCacheData	 *)bundle->data)->level;
	call_strategy(thd_index,0,3,&script.thd_data[thd_index].msg);
}

void StrategyScriptPlugin::OnLoginOk(int thd_index,E15_TradeUser * user,unsigned int trading_day)
{
	script.thd_data[thd_index].msg.trade.user = user;
	script.thd_data[thd_index].msg.trade.tradingDay = trading_day;

	call_strategy(thd_index,2,0,&script.thd_data[thd_index].msg);

}

void StrategyScriptPlugin::OnUserReady(int thd_index,E15_TradeUser * user,unsigned int trading_day)
{
	script.thd_data[thd_index].msg.trade.user = user;
	script.thd_data[thd_index].msg.trade.tradingDay = trading_day;

	call_strategy(thd_index,2,3,&script.thd_data[thd_index].msg);
}

void StrategyScriptPlugin::OnCancel(int thd_index,E15_TradeUser * user,E15_StrategyBundle * bundle,const TradeUUID2 * uuid,const E15_Id * id)
{
	script.thd_data[thd_index].msg.trade.user = user;
	script.thd_data[thd_index].msg.bundle = bundle;
	script.thd_data[thd_index].msg.trade.uuid = uuid;
	script.thd_data[thd_index].msg.trade.id = id;
	script.thd_data[thd_index].msg.level = ((StrategyInsCacheData	 *)bundle->data)->level;
	script.thd_data[thd_index].msg.data.depth = bundle->ins->depth_data->info;

	call_strategy(thd_index,2,1,&script.thd_data[thd_index].msg);
}

int StrategyScriptPlugin::OnPositionChange(int thd_index,E15_TradeUser * user,E15_StrategyBundle * bundle)
{
	script.thd_data[thd_index].msg.trade.user = user;
	script.thd_data[thd_index].msg.bundle = bundle;
	script.thd_data[thd_index].msg.level = ((StrategyInsCacheData	 *)bundle->data)->level;
	script.thd_data[thd_index].msg.data.depth = bundle->ins->depth_data->info;

	return call_strategy(thd_index,2,2,&script.thd_data[thd_index].msg);
}


void StrategyScriptPlugin::OnOpenFailed(int thd_index,E15_TradeUser * user,E15_StrategyBundle * bundle,const TradeUUID2 * uuid,const E15_Id * id)
{
	script.thd_data[thd_index].msg.bundle = bundle;
	script.thd_data[thd_index].msg.level = ((StrategyInsCacheData	 *)bundle->data)->level;

	script.thd_data[thd_index].msg.trade.user = user;
	
	script.thd_data[thd_index].msg.trade.uuid = uuid;
	script.thd_data[thd_index].msg.trade.id = id;

	script.thd_data[thd_index].msg.data.depth = bundle->ins->depth_data->info;

	call_strategy(thd_index,2,4,&script.thd_data[thd_index].msg);
}

void StrategyScriptPlugin::OnOpenTrade(int thd_index,E15_TradeUser * user,E15_StrategyBundle * bundle,long long price,int Trade_Volume,const TradeTaskStatus * pos,const TradeUUID2 * uuid,const E15_Id * id)
{
	script.thd_data[thd_index].msg.bundle = bundle;
	script.thd_data[thd_index].msg.level = ((StrategyInsCacheData	 *)bundle->data)->level;

	script.thd_data[thd_index].msg.trade.user = user;
	script.thd_data[thd_index].msg.trade.uuid = uuid;
	script.thd_data[thd_index].msg.trade.id = id;
	script.thd_data[thd_index].msg.trade.pos = pos;
	script.thd_data[thd_index].msg.trade.price = price;
	script.thd_data[thd_index].msg.trade.Trade_Volume = Trade_Volume;

	script.thd_data[thd_index].msg.data.depth = bundle->ins->depth_data->info;

	call_strategy(thd_index,2,5,&script.thd_data[thd_index].msg);
}

void StrategyScriptPlugin::OnCloseTrade(int thd_index,E15_TradeUser * user,E15_StrategyBundle * bundle,long long price,int Trade_Volume,const TradeTaskStatus * pos,const TradeUUID2 * uuid,const E15_Id * id)
{
	script.thd_data[thd_index].msg.bundle = bundle;
	script.thd_data[thd_index].msg.level = ((StrategyInsCacheData	 *)bundle->data)->level;

	script.thd_data[thd_index].msg.trade.user = user;
	script.thd_data[thd_index].msg.trade.uuid = uuid;
	script.thd_data[thd_index].msg.trade.id = id;
	script.thd_data[thd_index].msg.trade.pos = pos;
	script.thd_data[thd_index].msg.trade.price = price;
	script.thd_data[thd_index].msg.trade.Trade_Volume = Trade_Volume;
	script.thd_data[thd_index].msg.data.depth = bundle->ins->depth_data->info;

	call_strategy(thd_index,2,6,&script.thd_data[thd_index].msg);
}

void StrategyScriptPlugin::OnOpenFinish(int thd_index,E15_TradeUser * user,E15_StrategyBundle * bundle,const TradeTaskStatus * pos,const TradeUUID2 * uuid,const E15_Id * id)
{
	script.thd_data[thd_index].msg.bundle = bundle;
	script.thd_data[thd_index].msg.level = ((StrategyInsCacheData	 *)bundle->data)->level;

	script.thd_data[thd_index].msg.trade.user = user;
	script.thd_data[thd_index].msg.trade.uuid = uuid;
	script.thd_data[thd_index].msg.trade.id = id;
	script.thd_data[thd_index].msg.trade.pos = pos;

	script.thd_data[thd_index].msg.data.depth = bundle->ins->depth_data->info;

	call_strategy(thd_index,2,7,&script.thd_data[thd_index].msg);
}

void StrategyScriptPlugin::OnTaskFinish(int thd_index,E15_TradeUser * user,E15_StrategyBundle * bundle,const TradeTaskStatus * pos,const TradeUUID2 * uuid,const E15_Id * id)
{
	script.thd_data[thd_index].msg.bundle = bundle;
	script.thd_data[thd_index].msg.level = ((StrategyInsCacheData	 *)bundle->data)->level;

	script.thd_data[thd_index].msg.trade.user = user;
	script.thd_data[thd_index].msg.trade.uuid = uuid;
	script.thd_data[thd_index].msg.trade.id = id;
	script.thd_data[thd_index].msg.trade.pos = pos;
	script.thd_data[thd_index].msg.data.depth = bundle->ins->depth_data->info;

	call_strategy(thd_index,2,8,&script.thd_data[thd_index].msg);
}

void StrategyScriptPlugin::OnOpenQuotation(int thd_index ,E15_TradeUser * user,ExchangeTimeStamp * sync_time)
{
	script.thd_data[thd_index].msg.bundle = 0;
	script.thd_data[thd_index].msg.level = 0;

	script.thd_data[thd_index].msg.exchange.user = user;
	script.thd_data[thd_index].msg.exchange.sync_time = sync_time;
	call_strategy(thd_index,3,0,&script.thd_data[thd_index].msg);
}

//收盘信号
//该函数所有线程逐一执行
void StrategyScriptPlugin::OnCloseQuotation(int thd_index ,E15_TradeUser * user,ExchangeTimeStamp * sync_time)
{
	script.thd_data[thd_index].msg.bundle = 0;
	script.thd_data[thd_index].msg.level = 0;	
	script.thd_data[thd_index].msg.exchange.user = user;
	script.thd_data[thd_index].msg.exchange.sync_time = sync_time;
	call_strategy(thd_index,3,1,&script.thd_data[thd_index].msg);
}
//交易所时间信息
//该函数所有线程逐一执行
void StrategyScriptPlugin::OnExchangeTime(int thd_index ,E15_TradeUser * user,ExchangeTimeStamp * sync_time )//交易所时间同步,diff是本地时间与交易所时间差,ms
{
	script.thd_data[thd_index].msg.bundle = 0;
	script.thd_data[thd_index].msg.level = 0;	
	script.thd_data[thd_index].msg.exchange.user = user;
	script.thd_data[thd_index].msg.exchange.sync_time = sync_time;
	call_strategy(thd_index,3,2,&script.thd_data[thd_index].msg);
}
//同步定时器
//该函数所有线程逐一执行
void StrategyScriptPlugin::OnSyncTimer(int thd_index ,E15_TradeUser * user,ExchangeTimeStamp * sync_time)
{
	script.thd_data[thd_index].msg.bundle = 0;
	script.thd_data[thd_index].msg.level = 0;	
	script.thd_data[thd_index].msg.exchange.user = user;
	script.thd_data[thd_index].msg.exchange.sync_time = sync_time;
	call_strategy(thd_index,3,3,&script.thd_data[thd_index].msg);
}
//高速交易驱动
//该函数所有线程逐一执行
void StrategyScriptPlugin::OnHighSpeedDriver(int thd_index ,E15_TradeUser * user,ExchangeTimeStamp * sync_time)
{
	script.thd_data[thd_index].msg.bundle = 0;
	script.thd_data[thd_index].msg.level = 0;	
	script.thd_data[thd_index].msg.exchange.user = user;
	script.thd_data[thd_index].msg.exchange.sync_time = sync_time;
	call_strategy(thd_index,3,4,&script.thd_data[thd_index].msg);
}


extern "C"
{
	//该函数必须由插件开发者实现
	E15_Strategy_API E15_StrategyPlugin * Create_E15_StrategyPlugin(E15_StrategyPluginInitInfo * info)
	{
		if( !info->script_glue_by_suffix )
			return 0;
		return new StrategyScriptPlugin(info);
	}
}
