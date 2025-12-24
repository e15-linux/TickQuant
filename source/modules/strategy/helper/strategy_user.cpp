#include <string.h>

#include "E15_debug.h"

#include "E15_system.h"
#include "stock_msg.h"

#include "strategy_handler.h"
#include "E15_strategy_module.h"
#include "strategy_engine.h"
#include "strategy_evt.h"
#include "strategy_msg.h"

#include "strategy_ins.h"
#include "strategy_pos.h"

long StrategyHandler::OnUserEvent(E15_Msg * msg)
{
	E15_StrategyPosRef * ref = 0;
	E15_StrategyUserEvt * e =  (E15_StrategyUserEvt *)msg->params;
	const TradeUUID2  *uuid = 0;
	E15_Id * signal_id = 0;
	if( e->cb )
	{
		uuid = e->cb->uuid;
		signal_id = &e->cb->id;
	}
	do
	{
		if( msg->msg < StrategyHandler_MSG_User_OpenFailed )
			break;
		if( msg->msg > StrategyHandler_MSG_User_TaskCancel )
			break;

		ref = ((E15_StrategyPluginObjItem*)e->bundle->plugin)->pos->PeekRef(&e->id);

		if( !ref )
			break;
		uuid = &ref->pos->raw_uuid;
		signal_id = &ref->pos->signal_id;
	}while(0);

	switch( msg->msg )
	{
	case StrategyHandler_MSG_User_LoginOk:
		e->pi->plugin->OnLoginOk( thread_index, e->user,msg->submsg);
		break;
	case StrategyHandler_MSG_User_UserReady:
		e->pi->plugin->OnUserReady( thread_index, e->user,msg->submsg);
		break;
	case StrategyHandler_MSG_User_OpenQuotation:
		e->pi->plugin->OnOpenQuotation(thread_index,e->user,e->sync_time);
		break;
	case StrategyHandler_MSG_User_CloseQuotation:
		e->pi->plugin->OnCloseQuotation(thread_index,e->user,e->sync_time);
		break;
	case StrategyHandler_MSG_User_ExchangeTime:
		e->pi->plugin->OnExchangeTime(thread_index,e->user,e->sync_time);
		break;
	case StrategyHandler_MSG_User_SyncTimer:
		e->pi->plugin->OnSyncTimer(thread_index,e->user,e->sync_time);
		break;
	case StrategyHandler_MSG_User_HighSpeedDriver:
		e->pi->plugin->OnHighSpeedDriver(thread_index,e->user,e->sync_time);
		break;
	case StrategyHandler_MSG_User_OpenFailed:
		e->pi->plugin->OnOpenFailed(thread_index,e->user,e->bundle->info->bundle,uuid,signal_id);
		break;
	case StrategyHandler_MSG_User_OpenTrade:
		e->pi->plugin->OnOpenTrade(thread_index,e->user,e->bundle->info->bundle,e->price,e->Trade_Volume,e->cb->pos,uuid,signal_id);
		break;
	case StrategyHandler_MSG_User_CloseTrade:
		e->pi->plugin->OnCloseTrade(thread_index,e->user,e->bundle->info->bundle,e->price,e->Trade_Volume,e->cb->pos,uuid,signal_id);
		break;
	case StrategyHandler_MSG_User_OpenFinish:
		e->pi->plugin->OnOpenFinish(thread_index,e->user,e->bundle->info->bundle,e->cb->pos,uuid,signal_id);

		break;
	case StrategyHandler_MSG_User_TaskFinish:
		e->pi->plugin->OnTaskFinish(thread_index,e->user,e->bundle->info->bundle,e->cb->pos,uuid,signal_id);
		((E15_StrategyPluginObjItem*)e->bundle->plugin)->pos->lock.Lock();
		((E15_StrategyPluginObjItem*)e->bundle->plugin)->pos->res->Recycle(&e->id);
		((E15_StrategyPluginObjItem*)e->bundle->plugin)->pos->lock.Unlock();
		break;
	case StrategyHandler_MSG_User_TaskCancel:
		e->pi->plugin->OnCancel(thread_index,e->user,e->bundle->info->bundle,uuid,signal_id);

		break;
	default:
		break;
	}

	return 0;
}

