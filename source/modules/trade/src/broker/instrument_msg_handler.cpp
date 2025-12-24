#include <string.h>
#include <stdio.h>

#include "user_helper.h"
#include "E15_debug.h"
#include "E15_server.h"
#include "E15_system.h"
#include "E15_tree.h"

#include "trade_handler.h"

#include "broker_msg.h"

#include "trade_instrument.h"
#include "E15_quote_api.h"

#include "E15_trade.h"
#include "user_data.h"
#include "broker_ctrl.h"

struct QueryRateIdleParams
{
	E15_Tree * product_map;
	MarginCommisionQryMgr * mgr;
	unsigned int day;
	E15_Id id;
};


int check_query_rate(InstrumentTradeInfo * item,QueryRateIdleParams * pp)
{
	if( item->bundle->ins->info->base->is_virtual )
		return 0;
	if( item->bundle->info.rate->charge->day >= pp->day )
		return 0;

	if( item->bundle->query_tring )
		return 0;

	if( item->bundle->ins->info->product->exchange_id >= FUTURE_HK_ )
	{
		//外盘接口，对数量有限制，目前只操作每个产品前3个合约即可
		if( item->bundle->ins->index_in_prodoct > 2 )
			return 0;
	}
	E15_TreeItem * ti = pp->product_map->PeekItem(0, item->bundle->ins->product->id);
	if( !ti )
		return 0;
	if(!ti->user_obj )
		return 0;
	//需要重新查询了
	RateQueryDelayItem * q = new RateQueryDelayItem;
	q->task = (MarginCommisionQueryTask*)pp->mgr->task->Alloc(0,&q->task_id);

	q->task->item = q;
	q->task->query_type = 0; //查合约
	q->task->qry_id = item->bundle->ins->id;
	q->task->bundle.ins = item->bundle;
	q->task->bundle.product = (ProductUserDataBundle *)ti->ext_obj;

	pp->mgr->list->PutTail(q);

	item->bundle->query_tring = 1;

	return 0;
}

int init_ins_bundle_rate_by_product(E15_TreeItem * ti,ProductUserDataBundle * product)
{
	((InstrumentUserDataBundle*)ti->user_obj)->rate.charge = product->rate.charge;
	((InstrumentUserDataBundle*)ti->user_obj)->rate.margin = product->rate.margin;
	return 0;
}

int check_query_rate_by_product(E15_TreeItem * ti,QueryRateIdleParams * pp)
{
	if( !ti->ext_obj )
		return 0;

	ProductUserDataBundle * product = (ProductUserDataBundle *)ti->ext_obj;
	if( product->rate.charge->day >= pp->day )
		return 0;

	if( product->query_tring != 0 )
		return 0; //查询中
		
	//需要重新查询了
	RateQueryDelayItem * q = new RateQueryDelayItem;
	q->task = (MarginCommisionQueryTask*)pp->mgr->task->Alloc(0,&q->task_id);

	q->task->item = q;
	q->task->query_type = 1; //查品种
	q->task->qry_id = product->id;
	q->task->bundle.ins = 0;
	q->task->bundle.product = product;
	
	product->query_tring = 1;

	product->ins_list.Each(0,(int (*)(E15_TreeItem *,void *))init_ins_bundle_rate_by_product,product);

	pp->mgr->list->PutTail(q);

	return 0;
}


void Trade_Handler::OnInstrumentQueryFinish(unsigned int day)
{
	if( !user->broke.m_trade )
		return ; //quote only
	if( !task_load_ok )
	{
		LoadTask();
		task_load_ok = 1;
	}
	if( m_ins_day >= day )
		return ;
	m_ins_day = day;
	user->module->triger->Printf(0,"%s Trade_Handler::OnInstrumentQueryFinish(%u)\n",user->data->info->username,day );
	if ( !confirm_ok )
		return ; //api查询完成，但是账户还未正常登录(多用户情况下，有的账户先查询完毕)

	if( m_ins_day >= m_tradingday )
	{
		doQueryInstrument();
		BuildRateReqList(day);
		instrument_ok = 1;
	}

	InitQuery(day);

}

void Trade_Handler::BuildRateReqList(unsigned int day)
{
	if( user->module->quote_only)
		return ;
//	user->module->triger->Printf(0, "%s BuildRateReqList(%u)\n",user->info->username,day);
	QueryRateIdleParams p;
	p.product_map = user->product_info;
	p.mgr = &user->query_mgr;
	p.day = day;
	user->query_mgr.type = 0;

	do
	{
		/* code */
		E15_BrokerCtrl * ctrl = user->broke.m_trade->GetControl();
		if( !ctrl )
			break;
		// if( ctrl->info->api_ver_index < 1 )
		// 	break;//老版本不支持
		if( ctrl->info->QryMarginCommissionType != 1)
			break; //仅通过配置来管理，避免版本判断引起麻烦

		if( !ctrl->broker->BaseS("QryMarginCommissionType") )
			break;
			
		user->query_mgr.type = 1;//品种
		user->product_info->Each(0,(int (*)(E15_TreeItem *,void *))check_query_rate_by_product,&p);
		return;
	} while (0);
	
	user->trade_info_list->each( (int (*)(E15_Object * ,void * ))check_query_rate,&p);
}

void Trade_Handler::StartRateReq( int first)
{
	if( user->module->quote_only )
		return ;
	if( first )
	{
		user->module->triger->OnInitOk(user,m_tradingday);
	}
	if( !position_ok )
		return ;
	int cnt = user->query_mgr.list->Count();
	if( first )
	{
		E15_Debug::Printf(0,"%s %lu 个合约等待查询手续费 \n",user->data->info->username,cnt);
		E15_Debug::Log(0,"%s %lu 个合约等待查询手续费 \n",user->data->info->username,cnt);
	}
	else if( cnt == 0 )
	{
		user->module->triger->Printf(0,"%s 手续费查询完成 \n",user->data->info->username );
		E15_Debug::Log(0,"%s 手续费查询完成\n",user->data->info->username);

	}
	if( cnt == 0 )
		return;


	RateQueryDelayItem * query = (RateQueryDelayItem*)user->query_mgr.list->Head(0);
	while( query )
	{
		if( query->task->query_type == 0 )
		{
			//按合约查询
			if( query->task->bundle.ins->rate.charge->day < m_tradingday )
			{
				break; //需要查询
			}
			query->task->bundle.ins->query_tring = 0;
		}
		else
		{
			//按品种查询
			if( query->task->trading_day < m_tradingday )
				break;
		}
		user->query_mgr.task->Recycle(&query->task_id);
		delete query;
		query = (RateQueryDelayItem*)user->query_mgr.list->Head(0);
		//处理i2被挂起的手续费计算
	}

	if( !query )
	{
		E15_Debug::Printf(0,"%s :  合约手续费查询完毕 \n", user->data->info->username );
		return ;
	}

	if( first )
	{
		int ms = user->broke.m_trade->GetDelayBetweenReq();
		if( !user->delay_req(E15_Broker_Trade_Msg_Timer_QueryMarginRate,ms,&query->task_id) )
		{
			query_Margin_all = user->broke.m_trade->QueryAllMargin();
			if( !query_Margin_all )
				user->broke.m_trade->QueryMargin(query->task->qry_id,query->task->bundle.product->exchange,&query->task_id);
		}
	}
	else if( !query_Commission_all )
	{
		//启动下一个查询
		int ms = user->broke.m_trade->GetDelayBetweenReq();

		if( !user->delay_req(E15_Broker_Trade_Msg_Timer_QueryMarginRate,ms,&query->task_id) )
			user->broke.m_trade->QueryMargin(query->task->qry_id,query->task->bundle.product->exchange,&query->task_id );
		return;
	}
	// user->query_mgr.task->Recycle(&query->task_id);
	// delete query;
}


void Trade_Handler::OnInstrumentStatus(const char * id,int status ,unsigned int day,unsigned int t)
{
	if( TradingTime_Continous != status )
		return ;

	InstrumentUserDataBundle * ins = user->FindBundle( id );
	if( !ins )
		return ;
	m_mgr.doRetry(ins, status, 0);
}

