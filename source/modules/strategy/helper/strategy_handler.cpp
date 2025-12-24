#include <string.h>

#include "E15_debug.h"
#include "E15_system.h"

#include "E15_ini.h"

#include "E15_quote_api.h"

#include "strategy_handler.h"
#include "E15_strategy_module.h"

#include "strategy_pos.h"
#include "strategy_ins.h"
#include "strategy_evt.h"
#include "strategy_msg.h"
#include "strategy_engine.h"

#include "bundle.h"
#include "product_bundle.h"
#include "zip_store_api.h"

StrategyHandler::StrategyHandler(E15_StrategyModule * m,const char * path,int thd_index,E15_Dispatch * dp_ptr)
{
	module = m;

	cache = Create_E15_InstrumentCache();
	depth_cache = Create_E15_QIF_DepthData("");

	m_ranges = new E15_Queue(0,0);
	limit_group = new E15_Queue(0,0);

	cancel_limit.open_limit = 470;
	cancel_limit.force_close = 490;

	time_default.begin = 0;
	time_default.end = 240000000;
	time_default.close = 240000000;

	limit_default.current = &time_default;
	limit_default.current_state = TradeTimeType_Open;

	thread_index = thd_index;
	dp = dp_ptr;
	time_stamp.uuid = 0;
	m_unzip.Method("zstd");
	busy_status = 0;

	InitLimit(path);
}

StrategyHandler::~StrategyHandler()
{
	delete cache;
	delete depth_cache;
	delete m_ranges;
	delete limit_group;
}


int do_plugin_cmd(E15_StrategyPluginObjItem * qi,E15_StrategyAdminEvt * e)
{
	qi->plugin->OnCmd(e->thread_index,e->cmd);
	return 0;
}

long StrategyHandler::OnMessage(E15_Msg * msg)
{
	if( msg->msg >= StrategyHandler_MSG_User_LoginOk )
	{
		return OnUserEvent(msg);
	}
	switch( msg->msg )
	{
	case StrategyHandler_MSG_Init:
		((E15_StrategyPlugin*)msg->ptr)->OnThreadInit(thread_index,dp);
		break;
	case StrategyHandler_MSG_Depth: //
		if( msg->submsg )
		{
			return OnMinBlock(msg,(E15_StrategyModuleEvent * )msg->params);
		}
		else
		{
			return OnTick(msg,(E15_StrategyModuleEvent * )msg->params);
		}
		break;
	case StrategyHandler_MSG_ZipDepth:
		return OnZipTick(msg,(E15_StrategyModuleEvent * )msg->params);
	case StrategyHandler_MSG_DiaGroup:
		return OnDiaGroup(msg,(E15_StrategyModuleEvent * )msg->params);
	case StrategyHandler_MSG_Dia:
		return OnDia(msg,(E15_StrategyModuleEvent * )msg->params);

	case StrategyHandler_MSG_RemoveInstrument:
		OnRemoveInstrument((E15_StrategyModuleEvent*)msg->params);
		break;

	case StrategyHandler_MSG_DominantChange:
		OnDomainChange((E15_StrategyModuleEvent*)msg->params);
		break;

	case StrategyHandler_MSG_Eanble:
		doEnable((E15_StrategyModuleEvent*)msg->params,msg->submsg);
		break;

	case StrategyHandler_MSG_InitInstrument:
		return OnInitInstrument((E15_StrategyModuleEvent*)msg->params);
	case StrategyHandler_MSG_ReInitInstrument:
		//需要清理仓位
		//
		//重置策略状态
		return OnReInitInstrument((E15_StrategyModuleEvent*)msg->params);
		break;

	case StrategyHandler_MSG_ProductStatus:
		doProductStatus( (E15_ProductInsStatusEvt *)msg->params);
		break;
	case StrategyHandler_MSG_InstrumentStatus:
		doInstrumentStatus((E15_ProductInsStatusEvt *)msg->params);
		break;

	case StrategyHandler_MSG_InstrumentThreadHash:
	{
		E15_StrategyBundle * bundle = (E15_StrategyBundle *)msg->params;
		bundle->plugin->plugin->SetThread(thread_index,bundle->info->bundle);
	}
		break;
	case StrategyHandler_MSG_InitThread:
		if( !msg->params )
			break;
		break;
	case StrategyHandler_MSG_StopThread:
		((E15_StrategyPlugin*)msg->ptr)->OnThreadStop(thread_index);
		break;
	case StrategyHandler_MSG_DelObject:
	{
		E15_StrategyModuleDelObj * e = (E15_StrategyModuleDelObj*)msg->params;
		msg->params = 0;

		e->index++;
		if( e->index >= e->cnt)
		{
			delete e;
			return 0;
		}
		E15_Dispatch * dispatch = e->dispatch[e->index];
		dispatch->Push(0,0,StrategyHandler_MSG_DelObject,0,e);
		break;
	}
	case StrategyHandler_MSG_Close:
	{
		E15_StrategyModuleEvent3 * e = (E15_StrategyModuleEvent3*)msg->params;
		E15_StrategySignal sig;
		sig.tick_seq.day = e->info->bundle->ins->depth->base.nTradeDay;
		sig.tick_seq.time = e->info->bundle->ins->depth->base.nTime;
		sig.strategy_price = 0;
		sig.order_price = 0;
		sig.reason = -1;//手动

		e->triger->CloseTask(e->info->bundle, msg->receiver, &e->uuid, &sig, 0);
	}
		break;
	case StrategyHandler_MSG_ReOrder:
	{
		E15_StrategyModuleEvent3 * e = (E15_StrategyModuleEvent3*)msg->params;
		E15_StrategySignal sig;
		sig.tick_seq.day =e->info->bundle->ins->depth->base.nTradeDay;
		sig.tick_seq.time = e->info->bundle->ins->depth->base.nTime;
		sig.strategy_price = 0;
		sig.order_price = 0;
		sig.reason = -1;//手动

		((E15_StrategyPosMgr*)e->triger)->ReOrder(e->info->bundle, msg->receiver, &e->uuid,&sig);
	}
		break;
	case StrategyHandler_MSG_Admin_Cmd:
	{
		E15_StrategyAdminEvt * e = (E15_StrategyAdminEvt*)msg->params;
		e->plugins->each((int (*)(E15_Object * ,void * ))do_plugin_cmd,(void *)e);
	}
		break;
	default:
		break;
	}
	return 0;
}

long StrategyHandler::OnRemoveInstrument(E15_StrategyModuleEvent * e)
{
	InstrumentStrategyInfoRef * ref = (InstrumentStrategyInfoRef *)e->info_list->Head(0);
	while( ref )
	{
		ref->info->app_bundle->plugin->plugin->OnInsRemove(thread_index,ref->info->bundle);
		do
		{
			E15_StrategyPluginObjItem * b = (E15_StrategyPluginObjItem *)ref->info->app_bundle->plugin;

			E15_TreeItem * ti = b->product.PeekItem(1,ref->info->bundle->ins->product->id);
			if( !ti )
				break ;
			ProductBundleRef * bref = (ProductBundleRef *)ti->user_obj;

			if( !bref->bundle->info.products[bref->index]->bundles[ref->info->bundle->group->info->bundle_pos]  )
				break;

			bref->bundle->info.products[bref->index]->bundle_cnt--;

			E15_StrategyBundle * bundle =
					(E15_StrategyBundleObj*)bref->bundle->info.products[bref->index]->bundles[bref->bundle->info.products[bref->index]->bundle_cnt];

			if( bundle == bref->bundle->info.products[bref->index]->bundles[ref->info->bundle->group->info->bundle_pos] )
			{
				bref->bundle->info.products[bref->index]->bundles[ref->info->bundle->group->info->bundle_pos] = 0;
				break;
			}
			bref->bundle->info.products[bref->index]->bundles[ref->info->bundle->group->info->bundle_pos] = bundle;
			((E15_Strategy_ProductGroupInfo *)bundle->group->info)->bundle_pos = ref->info->bundle->group->info->bundle_pos;
		}while(0);

		ref = (InstrumentStrategyInfoRef *)ref->Next();
	}
	return 0;
}

long StrategyHandler::OnDomainChange(E15_StrategyModuleEvent * e)
{
	InstrumentStrategyInfoRef * ref = (InstrumentStrategyInfoRef *)e->info_list->Head(0);
	while( ref )
	{
		do
		{
			E15_StrategyPluginObjItem * b = (E15_StrategyPluginObjItem *)ref->info->app_bundle->plugin;

			if ( !ref->info->bundle->ins->info->base->master_flag_e )
				break;
			E15_TreeItem * ti = b->product.PeekItem(1,ref->info->bundle->ins->product->id);
			if( !ti )
				break ;
			ProductBundleRef * bref = (ProductBundleRef *)ti->user_obj;

			if( ref->info->bundle->ins->info->base->master_flag == 1 )
				bref->bundle->info.products[bref->index]->dominant = ref->info->bundle;
			else
				bref->bundle->info.products[bref->index]->minor = ref->info->bundle;
		}while(0);

		int is_need = ref->info->is_need;
		ref->info->is_need = ref->info->app_bundle->plugin->plugin->OnDominantChange(thread_index,ref->info->bundle);
		do
		{
			if( is_need == ref->info->is_need )
				break;
			if( !ref->info->app_bundle->triger )
				break;
			ref->info->app_bundle->triger->NeedChange(module,ref->info->app_bundle,ref->info->is_need);
		}while(0);

		ref = (InstrumentStrategyInfoRef *)ref->Next();
	}
	return 0;
}

long StrategyHandler::doEnable(E15_StrategyModuleEvent * e,int flag)
{
	InstrumentStrategyInfoRef * ref = (InstrumentStrategyInfoRef *)e->info_list->Head(0);
	while( ref )
	{
		E15_StrategyBundleObj * bo = (E15_StrategyBundleObj *)ref->info->bundle;

		if( bo->m_limit.disable.ins->buy == (!flag) )
		{
			ref = (InstrumentStrategyInfoRef *)ref->Next();
			continue;
		}

		bo->m_limit.disable.ins->buy = !flag;
		bo->m_limit.disable.ins->sell = !flag;

		if( !flag )
			E15_Debug::Printf(0, "合约 %s 禁止开仓\n",ref->info->bundle->ins->nick_id);
		else
			E15_Debug::Printf(0, "合约 %s 允许开仓\n",ref->info->bundle->ins->nick_id);

		int is_need = ref->info->is_need;


		ref->info->is_need = ref->info->app_bundle->plugin->plugin->Enable(thread_index,ref->info->bundle,flag);
		do
		{
			if( is_need == ref->info->is_need )
				break;
			if( !ref->info->app_bundle->triger )
				break;
			ref->info->app_bundle->triger->NeedChange(module,ref->info->app_bundle,ref->info->is_need);
		}while(0);

		ref = (InstrumentStrategyInfoRef *)ref->Next();
	}
	return 0;
}

struct dia_item_cbdata
{
	E15_StrategyModuleEvent * e;
	E15_StrategyPlugin * plugin;

	E15_Queue * data;
	E15_Queue * old;
	DiaItem * cur;
};

int client_handler_diagram_item(E15_Key * key,E15_Value * info,dia_item_cbdata * cb);


long StrategyHandler::OnInitInstrument(E15_StrategyModuleEvent * e)//初始化合约
{
	InstrumentStrategyInfoRef * ref = (InstrumentStrategyInfoRef *)e->info_list->Head(0);
	while( ref )
	{
		E15_QIF_Instrument * ins = cache->CheckInstrument(ref->info->bundle->ins->info->base,ref->info->bundle->ins->info->product) ;
		if( ins )
		{
			ins->SetData(ref->info->bundle,0);
			E15_StrategyTradeItem * item = (E15_StrategyTradeItem * )ref->info->pos_list->Head(0);
			int is_need = ref->info->is_need;
			ref->info->depth_ins = ins;

			E15_StrategyBundleObj * bo = (E15_StrategyBundleObj *)ref->info->bundle;

			//处理时间和撤单信息
			bo->m_limit.cancel = &cancel_limit;

			E15_TreeItem * pi = m_tree.PeekItem(2, ins->product->id);//product
			do
			{
				if( pi )
					break;
				pi = m_tree.PeekItem(1, "default");
			}while(0);
			if( pi )
			{
//				bo->m_limit.time_info = ((TradeTimeRangeGroup*)pi->user_obj)->info;//
				bo->m_limit.tg = (TradeTimeRangeGroup*)pi->user_obj;
				bo->m_limit.time_info = bo->m_limit.tg->info;
			}
			else
			{
				bo->m_limit.time_info = &limit_default;
				bo->m_limit.tg = 0;
			}
			bo->m_limit.pre_state = bo->m_limit.time_info->current_state;
			ref->info->bundle->thread_index = thread_index;
			ref->info->is_need = ref->info->app_bundle->plugin->plugin->OnInit(thread_index,ref->info->bundle,item,e->m_driver);

			do
			{
				if( is_need == ref->info->is_need )
					break;
				if( !ref->info->app_bundle->triger )
					break;
				ref->info->app_bundle->triger->NeedChange(module,ref->info->app_bundle,ref->info->is_need);
			}while(0);

			ref->info->init_ok = 1;
		}
		ref = (InstrumentStrategyInfoRef *)ref->Next();
	}

	return 0;
}

long StrategyHandler::OnReInitInstrument(E15_StrategyModuleEvent * e)//初始化合约
{
	InstrumentStrategyInfoRef * ref = (InstrumentStrategyInfoRef *)e->info_list->Head(0);
	while( ref )
	{
		E15_QIF_Instrument * ins = cache->CheckInstrument(ref->info->bundle->ins->info->base,ref->info->bundle->ins->info->product) ;
		if( ins )
		{
			ins->SetData(ref->info->bundle,0);
			int is_need = ref->info->is_need;
			ref->info->depth_ins = ins;
			ref->info->app_bundle->plugin->plugin->OnReInit(thread_index,ref->info->bundle,0,e->m_driver);

			ref->info->total_profit = 0;
			ref->info->bundle->total_profit = 0;
			ref->info->app_bundle->total_profit = 0;

			do
			{
				if( is_need == ref->info->is_need )
					break;
				if( !ref->info->app_bundle->triger )
					break;
				ref->info->app_bundle->triger->NeedChange(module,ref->info->app_bundle,ref->info->is_need);
			}while(0);

			ref->info->init_ok = 1;
		}
		ref = (InstrumentStrategyInfoRef *)ref->Next();
	}

	return 0;
}

//void Each(int (*)(E15_QIF_Instrument * ins,void * obj),void * callback_obj) = 0;

struct product_status_callback
{
	E15_ProductInsStatusEvt * e;
	int thread_index;
};

int strategy_product_ins_status(E15_QIF_Instrument * ins,product_status_callback * cb)
{
	if( !ins->data )
		return 0;
	cb->e->pi->plugin->OnInstrumentStatus(cb->thread_index,(E15_StrategyBundle *)ins->data,cb->e->status);
	return 0;
}

void StrategyHandler::doProductStatus(E15_ProductInsStatusEvt * e)
{
	E15_QIF_Product * p = cache->PeekProduct(e->id.c_str());
	if( !p )
		return;

	product_status_callback cb;
	cb.e = e;
	cb.thread_index = thread_index;

	p->Each( (int (*)(E15_QIF_Instrument *,void *))strategy_product_ins_status,&cb);
}

void StrategyHandler::doInstrumentStatus(E15_ProductInsStatusEvt * e)
{
	E15_QIF_Instrument * ins = cache->PeekInstrument(e->id.c_str());
	if( !ins )
		return;

	if( !ins->data )
		return;
	e->pi->plugin->OnInstrumentStatus(thread_index,(E15_StrategyBundle *)ins->data,e->status);
}


int do_check_time_range(TradeTimeRangeGroup * tg,E15_QIF_Instrument * ins);

long long do_calc_profit(InstrumentStrategyInfoRef * ref,long long price)
{
	long long profit_ret = 0;
	long long profit_item = 0;
	E15_StrategyPos * pos = (E15_StrategyPos * )ref->info->pos_list->Head(0);
	while( pos )
	{
		if( pos->req2->Direct < 0 )
		{
			profit_item = ( pos->req2->strategy_price - price ) * ref->info->bundle->ins->info->product->Multiple ;
		}
		else
		{
			profit_item = ( price - pos->req2->strategy_price ) * ref->info->bundle->ins->info->product->Multiple ;
		}
		if( pos->req2->volume > 1 )
			profit_item *= pos->req2->volume;
		profit_ret += profit_item;//
		pos = (E15_StrategyPos * )pos->Next();
	}
	if( profit_ret == 0 )
		return 0;

	profit_ret /= ref->info->bundle->ins->info->product->magnification;
	return profit_ret;
}

void do_update_profit(InstrumentStrategyInfoRef * ref,E15_TradeRecord * r,long long price,unsigned int day,unsigned int t)
{
	long long profit;
	E15_StrategyPos * pos = (E15_StrategyPos * )ref->info->pos_list->Head(0);
	while( pos )
	{
		if( pos->req2->Direct < 0 )
		{
			profit = (pos->req2->strategy_price - price)* ref->info->bundle->ins->info->product->Multiple;
		}
		else
		{
			profit = ( price - pos->req2->strategy_price ) * ref->info->bundle->ins->info->product->Multiple ;
		}
		if( pos->req2->volume > 1 )
			profit *= pos->req2->volume ;
		profit /= ref->info->bundle->ins->info->product->magnification;

		r->UpdateProfit(ref->info->bundle->ins->nick_id, &pos->req2->uuid, day, t, profit);
		pos = (E15_StrategyPos * )pos->Next();
	}
}

long StrategyHandler::OnTick(E15_Msg * msg,E15_StrategyModuleEvent * e)
{
/*	E15_QIF_Instrument * ins = cache->PeekInstrument(e->data->c_str() ) ;
	if( !ins )
		return 0;*/
	InstrumentStrategyInfoRef * ref = (InstrumentStrategyInfoRef *)e->info_list->Head(0);
	if ( !ref )
		return 0;
	CheckBusy( msg,ref);
	if( !e->data )
	{
		ref->info->app_bundle->plugin->plugin->OnFinish(thread_index,ref->info->bundle);
		ref->info->bundle->cbdata->si->app_bundle->triger->OnTestFinish(ref->info->bundle->cbdata->si->app_bundle);
		return 0;
	}
	E15_QIF_Instrument * ins = ref->info->depth_ins;
	depth_cache->Exchange(e->data);
	depth_cache = ins->Replace(depth_cache);


	do
	{
		/* code */
		if( ins->depth->base.nTradeDay < time_stamp.day )
			break;
		if( ins->depth->base.nTime <= time_stamp.time  )
			break;
		//时间必须递增，避免出现状态波动
		time_stamp.uuid = ins->depth->base.suid.uuid;
		limit_group->each( (int (*)(E15_Object *,void *))do_check_time_range, ins);
	} while (0);
	
	int update_profit = 0;
	if( (ins->depth->base.nTime / 100000 ) != (ins->pre_tick->base.nTime / 100000) )
	{
		update_profit = 1;
	}

	while( ref )
	{
		E15_StrategyBundleObj * bo = (E15_StrategyBundleObj *)ref->info->bundle;

		//((E15_StrategyPosMgr*)ref->info->bundle->triger)->
		if( update_profit )
			do_update_profit(ref,((E15_StrategyPosMgr*)ref->info->bundle->triger)->m_record,ins->depth->base.nPrice,ins->depth->base.nActionDay,ins->depth->base.nTime);

		ref->info->app_bundle->plugin->plugin->OnDepth(thread_index,ref->info->bundle, ins->depth_data->info, e->history_flag);
		bo->m_limit.pre_state = ref->info->bundle->trade_limit->time_info->current_state;

		ref = (InstrumentStrategyInfoRef *)ref->Next();
	}

	return 0;
}

void StrategyHandler::CheckBusy(E15_Msg * msg,InstrumentStrategyInfoRef * ref)
{
	if( msg->msg_cnt_in_queue > 4096 )
	{
		if( busy_status  == 0)
		{
			busy_status = 1;
			ref->info->bundle->cbdata->si->app_bundle->triger->OnBusyStatus(ref->info->bundle->cbdata->si->app_bundle,msg->msg_cnt_in_queue);
		}
	}
	else if( busy_status )
	{
		if( msg->msg_cnt_in_queue < 1024 )
		{
			busy_status = 0;
			ref->info->bundle->cbdata->si->app_bundle->triger->OnBusyStatus(ref->info->bundle->cbdata->si->app_bundle,msg->msg_cnt_in_queue);
		}
	}
}

long StrategyHandler::OnMinBlock(E15_Msg * msg,E15_StrategyModuleEvent * e)
{
	InstrumentStrategyInfoRef * ref = (InstrumentStrategyInfoRef *)e->info_list->Head(0);
	if ( !ref )
		return 0;
	CheckBusy( msg,ref);
	if( !e->data )
	{
		ref->info->app_bundle->plugin->plugin->OnFinish(thread_index,ref->info->bundle);
		ref->info->bundle->cbdata->si->app_bundle->triger->OnTestFinish(ref->info->bundle->cbdata->si->app_bundle);
		return 0;
	}

	E15_DepthMinBlock min_block;
	min_block.AttachBuffer(e->data,e->min_block_item_cnt);
	E15_QIF_Instrument * ins = ref->info->depth_ins;
	MarketDepthFull depth;
	MarketDepthMinuteInfo minute;
	depth.minute = &minute;
	ins->SetDepth(min_block.At(&depth,e->min_block_item_cnt - 1));

	do
	{
		/* code */
		if( ins->depth->base.nTradeDay < time_stamp.day )
			break;
		if( ins->depth->base.nTime <= time_stamp.time  )
			break;
		//时间必须递增，避免出现状态波动
		time_stamp.uuid = ins->depth->base.suid.uuid;
		limit_group->each( (int (*)(E15_Object *,void *))do_check_time_range, ins);
	} while (0);

	while( ref )
	{
		//((E15_StrategyPosMgr*)ref->info->bundle->triger)->m_record->SetTradingDay(ins->depth->base.nTradeDay);

		E15_StrategyBundleObj * bo = (E15_StrategyBundleObj *)ref->info->bundle;
		do_update_profit(ref,((E15_StrategyPosMgr*)ref->info->bundle->triger)->m_record,ins->depth->base.nPrice,ins->depth->base.nActionDay,ins->depth->base.nTime);

		ref->info->app_bundle->plugin->plugin->OnDepth(thread_index,ref->info->bundle, &min_block, e->history_flag);
		bo->m_limit.pre_state = ref->info->bundle->trade_limit->time_info->current_state;

		ref = (InstrumentStrategyInfoRef *)ref->Next();
	}

	return 0;
}

struct StrategyHandler_ZipDepthCallbackData
{
	StrategyHandler * handler;
	E15_StrategyModuleEvent * e;
	E15_QIF_Instrument * ins;
};

int StrategyHandler_on_unzip_depth(const char *ins_id,MarketDepthFull * depth,StrategyHandler_ZipDepthCallbackData * cb)
{
	depth->minute->minute = cb->ins->product->Minute(depth->base->nTime);
	cb->handler->doTickOnce(cb,ins_id,depth);

	return 0;
}

void StrategyHandler::doTickOnce(StrategyHandler_ZipDepthCallbackData * cb,const char *ins_id,const MarketDepthFull * depth)
{
	InstrumentStrategyInfoRef * ref = (InstrumentStrategyInfoRef *)cb->e->info_list->Head(0);
	cb->ins->SetDepth(depth);

	do
	{
		/* code */
		if( cb->ins->depth->base.nTradeDay < time_stamp.day )
			break;
		if( cb->ins->depth->base.nTime <= time_stamp.time  )
			break;
		//时间必须递增，避免出现状态波动
		time_stamp.uuid = cb->ins->depth->base.suid.uuid;
		limit_group->each( (int (*)(E15_Object *,void *))do_check_time_range, cb->ins);
	} while (0);
	int update_profit = 0;
	if( (cb->ins->depth->base.nTime / 100000 ) != (cb->ins->pre_tick->base.nTime / 100000) )
	{
		update_profit = 1;
	}

	while( ref )
	{
		E15_StrategyBundleObj * bo = (E15_StrategyBundleObj *)ref->info->bundle;

		//((E15_StrategyPosMgr*)ref->info->bundle->triger)->
		if( update_profit )
			do_update_profit(ref,((E15_StrategyPosMgr*)ref->info->bundle->triger)->m_record,cb->ins->depth->base.nPrice,cb->ins->depth->base.nActionDay,cb->ins->depth->base.nTime);

		ref->info->app_bundle->plugin->plugin->OnDepth(thread_index,ref->info->bundle, cb->ins->depth_data->info, cb->e->history_flag);
		bo->m_limit.pre_state = ref->info->bundle->trade_limit->time_info->current_state;

		ref = (InstrumentStrategyInfoRef *)ref->Next();
	}
}

long StrategyHandler::OnZipTick(E15_Msg * msg,E15_StrategyModuleEvent * e)
{
	InstrumentStrategyInfoRef * ref = (InstrumentStrategyInfoRef *)e->info_list->Head(0);
	if ( !ref )
		return 0;
	
	CheckBusy( msg,ref);
	if( !e->data )
	{
		ref->info->app_bundle->plugin->plugin->OnFinish(thread_index,ref->info->bundle);
		ref->info->bundle->cbdata->si->app_bundle->triger->OnTestFinish(ref->info->bundle->cbdata->si->app_bundle);
		return 0;
	}
	
	StrategyHandler_ZipDepthCallbackData cb;
	cb.handler = this;
	cb.e = e;
	cb.ins = ref->info->depth_ins;

	E15_StockZipHelper::UnzipDepth(&cb,(on_unzip_depth)StrategyHandler_on_unzip_depth,e->data->c_str(),e->data->Length());
	return 0;
}

long StrategyHandler::OnDia(E15_Msg * msg,E15_StrategyModuleEvent * e)
{
	InstrumentStrategyInfoRef * ref = (InstrumentStrategyInfoRef *)e->info_list->Head(0);
	if ( !ref )
		return 0;
	CheckBusy( msg,ref);
	E15_QIF_Instrument * ins = ref->info->depth_ins;	
	depth_cache->Exchange(e->data);

	int calc_profit = 0;
	long long calc_price = 0;
	if( e->dia->type->parent_index == 0 )
	{
		if( e->dia->data->_state == 2 )
		{
			//数据完成，用来统计盈亏，方便绘制策略曲线
			calc_profit = 1;
			calc_price = e->dia->data->_value;
		}
	}

	while( ref )
	{
		E15_StrategyBundleObj * bo = (E15_StrategyBundleObj *)ref->info->bundle;
		ref->info->app_bundle->plugin->plugin->OnDia(thread_index,ref->info->bundle,depth_cache->info,e->dia, e->history_flag);

		if( calc_profit )
		{
//			ref->info->bundle->total_profit; //合约的平仓盈亏
			//持仓盈亏
			long long profit = do_calc_profit(ref,calc_price);//depth_cache->info->base->nPrice);
			temp_str.Sprintf("{cmd:1,info:{ins:\"%s\",dia:%u,day:%u,id:%lld,close:%lld,pos:%lld}}",
				ref->info->bundle->ins->nick_id, e->dia->type->type_index,
				e->dia->data->suid.day,e->dia->data->suid.uuid,
				ref->info->bundle->total_profit,profit	);
			ref->info->app_bundle->triger->Notify(ref->info->app_bundle,temp_str.c_str(),temp_str.Length());

		}
		bo->m_limit.pre_state = bo->trade_limit->time_info->current_state;
		ref = (InstrumentStrategyInfoRef *)ref->Next();
	}
	return 0;
}

long StrategyHandler::OnDiaGroup(E15_Msg * msg,E15_StrategyModuleEvent * e)
{
	const char * id = 0;
	const char * data_ptr = 0;
	int data_len = Decode_InstrumentPreData(e->data->c_str(),e->data->Length(),&id,&data_ptr);

	E15_QIF_Instrument * ins = cache->PeekInstrument(id) ;
	if( !ins )
		return 0;

	m_unzip_buffer.Reset();
	m_unzip.unzip_start(&m_unzip_buffer);
	m_unzip.unzip(data_ptr,data_len);
	m_unzip.unzip_end();

	m_vt.Import(m_unzip_buffer.c_str(),m_unzip_buffer.Length());

	unsigned long depth_len = 0;
	MarketDepthData2 * depth = (MarketDepthData2 *)m_vt.BytesS("depth",&depth_len);
	if( depth_len != sizeof(MarketDepthData2))
		return 0; //有错误

	ins->SetDepth(depth);

	E15_Value * dia =  m_vt.ValueS("dia");
	dia_item_cbdata cb;
	if( dia )
	{

		cb.e = e;
		cb.cur = 0;
		cb.data = m_data;
		cb.old = m_old;

		m_data->RemoveAll();
		m_old->RemoveAll();

		dia->each((int (*)(E15_Key * key,E15_Value * info,void *) )client_handler_diagram_item, &cb);
	}

	InstrumentStrategyInfoRef * ref = (InstrumentStrategyInfoRef *)e->info_list->Head(0);
	if( ref )
		CheckBusy( msg,ref);
	while( ref )
	{
		ref->info->app_bundle->plugin->plugin->OnDepth(thread_index,ref->info->bundle, ins->depth_data->info, e->history_flag);

		if ( dia )
		{
			DiaItem * item = (DiaItem *)cb.old->Head(0);
			while( item )
			{
				ref->info->app_bundle->plugin->plugin->OnDia(thread_index,ref->info->bundle,ins->depth_data->info,item, e->history_flag);
				item = (DiaItem *)item->Next();
			}

			item = (DiaItem *)cb.data->Head(0);
			while( item )
			{
				ref->info->app_bundle->plugin->plugin->OnDia(thread_index,ref->info->bundle,ins->depth_data->info,item, e->history_flag);
				if( item->type->parent_index == 0 )
				{
					if(item->data->_state == 2 )
					{
						//数据完成，用来统计盈亏，方便绘制策略曲线
						long long profit = do_calc_profit(ref,depth_cache->info->base->nPrice);
						temp_str.Sprintf("{\"close\":%lld,\"pos\":%lld}",ref->info->bundle->total_profit,profit);
						ref->info->app_bundle->triger->Notify(ref->info->app_bundle,temp_str.c_str(),temp_str.Length());
					}
				}

				item = (DiaItem *)item->Next();
			}
		}

		ref = (InstrumentStrategyInfoRef *)ref->Next();
	}

	return 0;
}

DiaItem * get_item(dia_item_cbdata * cb,DiaType * dt,unsigned long long uuid)
{
	do
	{
		if( !cb->cur )
			break;
		if( cb->cur->id.uuid != uuid )
			break;

		if( cb->cur->type->type_index != dt->type_index)
			break;
		if( cb->cur->type->parent_index != dt->parent_index )
			break;
		if( cb->cur->type->param != dt->param )
			break;
		return cb->cur;
	}while(0);

	cb->cur = CreateDiaItem();

	cb->cur->type = dt;

	cb->cur->id.uuid = uuid;

	cb->cur->content = new E15_String;
	cb->data->PutTail(cb->cur);
	return cb->cur;

}


DiaItem * peek_item(dia_item_cbdata * cb,DiaType * dt,unsigned long long uuid)
{
	do
	{
		if( !cb->cur )
			break;
		if( cb->cur->id.uuid != uuid )
			break;

		if( cb->cur->type->type_index != dt->type_index)
			break;
		if( cb->cur->type->parent_index != dt->parent_index )
			break;
		if( cb->cur->type->param != dt->param )
			break;
		return cb->cur;
	}while(0);

	return 0;
}
int client_handler_diagram_item(E15_Key * key,E15_Value * info,dia_item_cbdata * cb)
{
	unsigned int parent_index = info->BaseS("pi");
	unsigned int index = info->BaseS("di");
	DiaType * dt = cb->e->m_type_src->Peek(index,parent_index);
	if( !dt )
		return 0;
	if( !dt->alias )
		return 0;

	E15_String * s = info->ValueS("data")->GetString();
	if( !s )
		return 0;

	const char * ptr = s->c_str() ;
	if( DiaType_Invalid == dt->alias->parent_index )
	{
		if( s->Length() < (long)sizeof(DiaDataBase) )
			return 0;

		DiaDataBase * db = (DiaDataBase*)s->c_str();
		DiaItem * di = get_item(cb,dt->alias,db->uuid);
		di->mode = info->BaseS("mode");
		di->content->Memcpy(s->c_str(),s->Length());
		di->data = (DiaDataBase *)di->content->c_str();
		di->ext = di->content->c_str() + sizeof(DiaDataBase);
		di->ext_len = di->content->Length() - sizeof(DiaDataBase);

		return 0;
	}

	DiaTagBase * tb = (DiaTagBase *)ptr;
	DiaType * pt = cb->e->m_driver->Peek(dt->alias->parent_index);
	if( !pt )
		return 0;

	DiaItem * di = peek_item(cb, pt, tb->uuid);
	DiaItem * ti = 0;
	if( !di )
	{
		//操作的是历史的数据
		ti = CreateDiaItem() ;
	}
	else
		ti = di->GetTag(dt->alias, tb->uuid);

	ti->type = dt->alias;
	ti->id.uuid = tb->uuid;
	ti->mode = info->BaseS("mode");

	if( ti->mode == 0 )
		return 0;
	ti->content = new E15_String ;
	ti->content->Memcpy(s->c_str(), s->Length());

	cb->old->PutTail(ti);

	ti->tag = (DiaTagBase *)ti->content->c_str();
	ti->ext = di->content->c_str() + sizeof(DiaTagBase);
	ti->ext_len = di->content->Length() - sizeof(DiaTagBase);

	return 0;
}

