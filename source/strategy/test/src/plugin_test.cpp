#include <stdio.h>
#include "E15_debug.h"
#include "E15_ini.h"

#include "plugin_test.h"
#include "instrument_mgr.h"


StrategyTestPlugin::StrategyTestPlugin()
{
	levels = new E15_Value;
	day = 0;
	TradingDay = 0;

	trade_sig[0].signal_id.l = 0;
	uuid[0].src = 0;
	uuid[0].level = 1 ;
	last_open[0] = 0;
	trade_sig[0].trade_mode = 2; //对价扫	
	trade_sig[0].order_price = 0;	
	kindex[0] = 0;

	trade_sig[1].signal_id.l = 0;
	uuid[1].src = 0;
	uuid[1].level = 2 ;
	last_open[1] = 0;
	trade_sig[1].trade_mode = 2; //对价扫	
	trade_sig[1].order_price = 0;	
	kindex[1] = 0;
}

StrategyTestPlugin::~StrategyTestPlugin()
{
	delete levels;
}


const char * StrategyTestPlugin::Name() //策略名
{
	return "日内波动狙击手";
}

const char * StrategyTestPlugin::Description() //策略描述
{
	return "根据合约短期波动速率埋伏狙击";
}

E15_Value * StrategyTestPlugin::LevelInfo(DiaTypeMap * dia_driver) //级别描述，n = "x分钟"
{
	return levels;
}

int build_level(DiaType * dt,E15_Value * table )
{
	if( dt->parent_index )
		return 0;

	if( dt->type_index < 1 )
		return 0;
	if( dt->type_index > 2 )
		return 1;

	unsigned int l = dt->type_index - 1;

	E15_Value * v =	table->SetIS(l, "");//dt->name);
	v->GetString()->Sprintf("%d%s",dt->param,dt->name);

	return 0;
}

void StrategyTestPlugin::OnInit(int thd_index ,DiaTypeMap * map,const char * ini ,int thread_cnt)
{
}


int StrategyTestPlugin::OnCmd( int thd_index ,E15_String * cmd  )
{
	E15_Debug::Printf(0, "OnCmd(%s)\n",cmd->c_str() );
	return 1;
}

void StrategyTestPlugin::OnLoginOk(E15_TradeUser * user,unsigned int trading_day)
{
	E15_Debug::Printf(0, "当前交易日 %u \n",trading_day);
	if( trading_day == TradingDay )
		return ;

	TradingDay = trading_day;
	//交易日改变，//所有数据需要初始化
}


void StrategyTestPlugin::OnInsRemove(int thd_index,E15_StrategyBundle * bundle)
{
	if( !bundle->data )
		return ;

	bundle->SetData(0, 0);
}

int StrategyTestPlugin::OnDominantChange(int thd_index,E15_StrategyBundle * bundle)
{
	E15_Debug::Printf(0, "OnDominantChange (%s)\n",bundle->ins->nick_id);
	return 1;

}

int StrategyTestPlugin::Enable(int thd_index,E15_StrategyBundle * bundle,int flag)
{
	return 1;

}

int StrategyTestPlugin::OnInit(int thd_index,E15_StrategyBundle * bundle,E15_StrategyTradeItem * first_pos,DiaTypeMap * dia_driver)
{
	E15_Debug::Printf(0, "OnInstrumentInit (%s) ,头寸配置=%d ,limit=%d,%d,pos=%d\n",bundle->ins->nick_id,bundle->group->info->vol,
			bundle->group->info->trade_limit.group,bundle->group->info->trade_limit.ins,bundle->group->info->bundle_pos);
	E15_Debug::Log(0, "OnInstrumentInit (%s) ,头寸配置=%d ,limit=%d,%d,pos=%d\n",bundle->ins->nick_id,bundle->group->info->vol,
			bundle->group->info->trade_limit.group,bundle->group->info->trade_limit.ins,bundle->group->info->bundle_pos);
	return 1;
}

int StrategyTestPlugin::OnReInit(int thread_index,E15_StrategyBundle * bundle,E15_StrategyTradeItem * first_pos,DiaTypeMap * dia_driver)
{
	return 1;
}

void StrategyTestPlugin::DeInit(int thd_index,E15_StrategyBundle * bundle)
{

}

void StrategyTestPlugin::OnDepth(int thd_index,E15_StrategyBundle * bundle,const MarketDepthFull * depth,int history_flag )
{
	//E15_Debug::Printf(0, "[%u:%09u] OnDepth (%s) \n",depth->base->nActionDay,depth->base->nTime,bundle->ins->nick_id);
}

void StrategyTestPlugin::OnDia(int thd_index,E15_StrategyBundle * bundle,const MarketDepthFull * depth,DiaItem * di,int history_flag )
{
static int print_state_n2 = 1;

	if( di->data->_state != 2 )
	{
		if( !print_state_n2 )
			return ;
		
		print_state_n2 = 0;
		//printf("!!!!!!!!!!!!!! OnDia (%s) --- %s:%ld \n",bundle->ins->nick_id,di->type->name,di->type->param);
		return ; //记录数据
	}
	//E15_Debug::Printf(0, "OnDia (%s) --- %s:%ld \n",bundle->ins->nick_id,di->type->name,di->type->param);
	int idx = (di->type->type_index - 1 ) & 0x1;
	kindex[idx]++;

	if( kindex[idx] & 0x3f )
		return ;
	trade_sig[idx].tick_seq.uuid = depth->base->suid.uuid;	//信号对应的行情时点（可以用来核对行情以及在看盘软件上显示买卖点）
	trade_sig[idx].dia_seq.uuid = di->data->suid.uuid;	//信号对应的图表元素，用来在看盘软件上显示买卖信号。		
	trade_sig[idx].strategy_price = depth->base->nPrice;		
	if( last_open[idx]  )
	{

		bundle->triger->CloseTask(bundle,&req_id[idx], &uuid[idx],&trade_sig[idx],di->type );
		last_open[idx] = 0;
		return ;
	}

	if( trade_sig[idx].Direct > 0 )
	{
		trade_sig[idx].volume = depth->base->bid_ask.BidVolume / 2 ;
		trade_sig[idx].Direct = -1;
	}
	else
	{
		trade_sig[idx].Direct = 1;
		trade_sig[idx].volume = depth->base->bid_ask.AskVolume / 2 ;
	}
	if( trade_sig[idx].volume < 1 )
		trade_sig[idx].volume = 1;

	uuid[idx].date = depth->base->nTradeDay;
	uuid[idx].time = depth->base->nTime;

	//按价格高低排序
	last_open[idx] = trade_sig[idx].Direct;
	req_id[idx] = bundle->triger->OpenTask(bundle,&uuid[idx], &trade_sig[idx],di->type );

	
}

void StrategyTestPlugin::OnOpenFailed(int thd_index,E15_TradeUser * user,E15_StrategyBundle * bundle,const TradeUUID2 * uuid,const E15_Id * id)
{
	E15_Debug::Printf(0, "[%08x:%08x] %s OnOpenFailed \n",id->h,id->l,bundle->ins->nick_id);
	E15_Debug::Log(0, "[%08x:%08x] %s OnOpenFailed \n",id->h,id->l,bundle->ins->nick_id);

}

void StrategyTestPlugin::OnOpenTrade(int thd_index,E15_TradeUser * user,E15_StrategyBundle * bundle,long long price,int Trade_Volume,const TradeTaskStatus * pos,const TradeUUID2 * uuid,const E15_Id * id)
{
	E15_Debug::Printf(0, "[%08x:%08x] %s OnOpenTrade %lld/%d Position=[%d/%d/%d/%d]\n",
			id->h,id->l,bundle->ins->nick_id,price,Trade_Volume,
			pos->Task_Volume,pos->Volume_Opened,pos->Volume_Closed,pos->Volume_Closing);
	E15_Debug::Log(0, "[%08x:%08x] %s OnOpenTrade %lld/%d Position=[%d/%d/%d/%d]\n",
			id->h,id->l,bundle->ins->nick_id,price,Trade_Volume,
			pos->Task_Volume,pos->Volume_Opened,pos->Volume_Closed,pos->Volume_Closing);

}

void StrategyTestPlugin::OnCloseTrade(int thd_index,E15_TradeUser * user,E15_StrategyBundle * bundle,long long price,int Trade_Volume,const TradeTaskStatus * pos,const TradeUUID2 * uuid,const E15_Id * id)
{
/*	E15_Debug::Printf(0, "[%08x:%08x] %s OnCloseTrade %lld/%d Position=[%d/%d/%d/%d]\n",
		id->h,id->l,bundle->ins->nick_id,price,Trade_Volume,
		pos->Task_Volume,pos->Volume_Opened,pos->Volume_Closed,pos->Volume_Closing);
	E15_Debug::Log(0, "[%08x:%08x] %s OnCloseTrade %lld/%d Position=[%d/%d/%d/%d]\n",
		id->h,id->l,bundle->ins->nick_id,price,Trade_Volume,
		pos->Task_Volume,pos->Volume_Opened,pos->Volume_Closed,pos->Volume_Closing);*/
}

void StrategyTestPlugin::OnOpenFinish(int thd_index,E15_TradeUser * user,E15_StrategyBundle * bundle,const TradeTaskStatus * pos,const TradeUUID2 * uuid,const E15_Id * id)
{
	E15_Debug::Printf(0, "[%08x:%08x] %s OnOpenFinish Position=[%d/%d/%d/%d]\n",
		id->h,id->l,bundle->ins->nick_id,
		pos->Task_Volume,pos->Volume_Opened,pos->Volume_Closed,pos->Volume_Closing);
	E15_Debug::Log(0, "[%08x:%08x] %s OnOpenFinish Position=[%d/%d/%d/%d]\n",
		id->h,id->l,bundle->ins->nick_id,
		pos->Task_Volume,pos->Volume_Opened,pos->Volume_Closed,pos->Volume_Closing);
}

void StrategyTestPlugin::OnTaskFinish(int thd_index,E15_TradeUser * user,E15_StrategyBundle * bundle,const TradeTaskStatus * pos,const TradeUUID2 * uuid,const E15_Id * id)
{
	E15_Debug::Printf(0, "[%08x:%08x] %s OnTaskFinish Position=[%d/%d/%d/%d]\n",
		id->h,id->l,bundle->ins->nick_id,
		pos->Task_Volume,pos->Volume_Opened,pos->Volume_Closed,pos->Volume_Closing);
	E15_Debug::Log(0, "[%08x:%08x] %s OnTaskFinish Position=[%d/%d/%d/%d]\n",
		id->h,id->l,bundle->ins->nick_id,
		pos->Task_Volume,pos->Volume_Opened,pos->Volume_Closed,pos->Volume_Closing);

}

extern "C"
{
	//该函数必须由插件开发者实现
	E15_Strategy_API E15_StrategyPlugin * Create_E15_StrategyPlugin(E15_StrategyPluginInitInfo * info)
	{
		return new StrategyTestPlugin();
	}
}
