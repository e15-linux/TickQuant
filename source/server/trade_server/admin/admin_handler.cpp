#include <stdio.h>
#include <unistd.h>
#include <stdlib.h>
#include <time.h>
#include <string.h>

#include "E15_debug.h"
#include "E15_file.h"

#include "trade_server.h"

#include "stock_msg.h"
#include "E15_system.h"

#include "stock_modules.h"
#include "callback_obj.h"
#include "trade_server_msg.h"

#include "trade_limit.h"

#include "admin_inf.h"

void E15_TradeServer::Admin_Online(const E15_Id * id)
{
	admin_gw.id = id->id;
	E15_ServiceCmd cmd;
	cmd.cmd = Trade_Msg_TraderUserlist;
	cmd.status = 1;

	Notify(id,&cmd,&json_user_list,1 );

	E15_TradeUserCallback * cb = (E15_TradeUserCallback *)m_modules->users->Head(0);
	if( !cb )
		return ;

	while( cb )
	{
		cb->json_cache.task.Reset();
		cmd.cmd = Trade_Msg_StrategeGetTradeInfo;
		cmd.sender.id = cb->user->data->info->uuid->id;
		build_json_task(cb->user,&cb->json_cache.task);
		Notify(&admin_gw,&cmd,&cb->json_cache.task,1);

		cmd.cmd = Trade_Msg_PositionInfo;
		cb->json_cache.position.Reset();
		build_json_position(cb->user,&cb->json_cache.position);

		Notify(&admin_gw,&cmd,&cb->json_cache.position,1);

		cb = (E15_TradeUserCallback *)cb->Next();
	}
}

int sc_json_task_once(TS_TaskItem * task,E15_Value * v)
{
	v->InsertS("ins")->SetData(task->ins->nick_id);
	v->InsertS("dir")->SetData(task->Direct);
	v->InsertS("v")->SetData(task->Volume_Opened);
	v->InsertS("p")->SetData(task->order_price);
	v->InsertS("o")->SetData(task->task_open_price);
	v->InsertS("c")->SetData(task->task_close_price);
	E15_Value * uuid = v->InsertS("uuid");
	FormatTradeUUID2V(&task->uuid,uuid);
	return 0;
}

int sc_json_task(TS_TaskItem * task,E15_Value * json)
{
	E15_Value * v = json->InsertAt(-1);
	sc_json_task_once(task,v);
	return 0;
}

long E15_TradeServer::doAdminMsg(E15_ServiceInfo * info, E15_ServiceCmd * cmd, E15_String *& data)
{
	switch( cmd->cmd )
	{
	case Trade_Msg_StrategeForceClose:
	case Trade_Msg_StrategeForceClose2:
	case Trade_Msg_StrategyPosRemove:
		m_modules->trade->doRequest(cmd->cmd, cmd->status, &cmd->receiver, data);
		return 0;
	default:
		break;
	}
	E15_TradeUser * user = m_modules->trade->FindUser(&cmd->receiver);
	if( !user )
		return 0;
	long long id = cmd->sender.id;
	cmd->sender.id = user->data->info->uuid->id;
	cmd->receiver.id = id;
	
	switch( cmd->cmd )
	{
	case Trade_Msg_StrategeGetTradeInfo: //获取策略开仓列表
	{
		if( !user->data->cb )
			return 0;
		temp_json.Reset();
		user->data->cb->tasks->each( (int (*)(E15_Object *,void *))sc_json_task, &temp_json);
		Response(&info->bus->id,cmd,&temp_json );
	}
		break;
	case Trade_Msg_StrategeGetLimt:			//获取策略开仓配置信息
	{
		temp_json.Reset();
		user->data->limit->Printf( cmd->status,m_modules->cache, &temp_json);
		Response(&info->bus->id,cmd,&temp_json );
	}
		break;
	case Trade_Msg_StrategeSetUser:		//设置用户总开仓限制
	{
		E15_Debug::Log(0,"Trade_Msg_StrategeSetUser,策略id=%u,内容=%s\n",cmd->status,data->c_str() );
		user->data->limit->SetStrategy(cmd->status, data);
		temp_json.Reset();
		user->data->limit->Printf(cmd->status, m_modules->cache, &temp_json);
		Response(&info->bus->id,cmd,&temp_json);
	}
		break;
	case Trade_Msg_StrategeSetProduct:		//设置品种开仓限制
	{
		E15_Debug::Log(0,"Trade_Msg_StrategeSetProduct,策略id=%u,内容=%s\n",cmd->status,data->c_str() );
		user->data->limit->SetProduct(cmd->status, data);

		temp_json.Reset();
		user->data->limit->PrintfProduct(cmd->status, m_modules->cache, &temp_json );
		Response(&info->bus->id,cmd, & temp_json );
	}
		break;
	case Trade_Msg_StrategeSetInstrument://设置合约开仓限制
	{
		E15_Debug::Log(0,"Trade_Msg_StrategeSetInstrument,策略id=%u,内容=%s\n",cmd->status,data->c_str() );
		user->data->limit->SetInstrument(cmd->status, data);
		temp_json.Reset();
		user->data->limit->PrintfInstrument(cmd->status, m_modules->cache, &temp_json);
		Response(&info->bus->id,cmd,&temp_json );
	}
	break;
	case Trade_Msg_StrategeListStrategy:
		{
			temp_json.Reset();
			user->data->limit->ListStrategy(&temp_json);
			Response(&info->bus->id,cmd,&temp_json );
		}
		break;
	case Trade_Msg_GetHistoryTrade:
		break;
	case Trade_Msg_StrategeCtrlS:
		user->data->limit->SetStrategy(cmd->status, data);
		temp_json.Reset();
		user->data->limit->Printf(cmd->status, m_modules->cache, &temp_json );
		Response(&info->bus->id,cmd,&temp_json );		
		break;
	case Trade_Msg_StrategeCtrlP:
	{
		temp_json.Reset();
		temp_json.Json_decode(data->c_str(),data->Length());
		E15_Value * ctrl = temp_json.ValueS("ctrl");
		if( !ctrl )
			break;
		user->data->limit->SetItem(cmd->status, ctrl);
		temp_json.Reset();
		user->data->limit->Printf(cmd->status, m_modules->cache, &temp_json );
		Response(&info->bus->id,cmd,&temp_json );
	}
		break;
	case Trade_Msg_StrategyPosClose:
	{
		if( !data )
			break;
		m_modules->trade->doRequest(cmd->cmd, cmd->status, &cmd->receiver, data);
	}
		break;
	default:
		break;
	}
	return 0;
}

void E15_TradeServer::Admin_OnUserReady(E15_TradeUser * user)
{
	E15_ServiceCmd cmd;
	cmd.sender.id = user->data->info->uuid->id;
	user->data->cb->json_cache.task.Reset();
	cmd.cmd = Trade_Msg_StrategeGetTradeInfo;
	build_json_task(user,&user->data->cb->json_cache.task);
	if( admin_gw.l != 0 )
		Notify(&admin_gw,&cmd,&user->data->cb->json_cache.task,1);
//	E15_Debug::Printf(0, "%s 发送策略持仓(%s)给管理网关 \n",user->data->info->username,json.c_str());

	cmd.cmd = Trade_Msg_PositionInfo;
	user->data->cb->json_cache.position.Reset();
	build_json_position(user,&user->data->cb->json_cache.position);
	if( admin_gw.l != 0 )
	{
		Notify(&admin_gw,&cmd,&user->data->cb->json_cache.position,1);
	}
//	E15_Debug::Printf(0, "%s 发送账户持仓(%s)给管理网关 \n",user->data->info->username,position_cache.c_str());


}

void E15_TradeServer::Admin_OnUserPositionChange(E15_TradeUser * user)
{
	E15_ServiceCmd cmd;
	cmd.sender.id = user->data->info->uuid->id;
	cmd.cmd = Trade_Msg_PositionInfo;
	user->data->cb->json_cache.position.Reset();
	build_json_position(user,&user->data->cb->json_cache.position);
	if( admin_gw.l != 0 )
		Notify(&admin_gw,&cmd,&user->data->cb->json_cache.position,1);

	do_notify_web(Trade_Msg_PositionInfo,0,&user->data->cb->json_cache.position);
}

void E15_TradeServer::Admin_OnTask(E15_TradeUser * user,TS_TaskItem * task,int status)
{

	E15_Value v;
	E15_ServiceCmd cmd ;
	cmd.sender.id = user->data->info->uuid->id;
	cmd.receiver.h = task->ins->depth->base.nTradeDay;
	cmd.receiver.l = task->ins->depth->base.nTime;
	cmd.status = task->uuid.strategy;

	sc_json_task_once(task,&v);

	if( status >= 0 )
		cmd.cmd = Trade_Msg_StrategeOpen2;
	else
		cmd.cmd = Trade_Msg_StrategeClose2;

	if( admin_gw.id != 0 )
		Notify(&admin_gw,&cmd,&v,1);

	do_notify_web(cmd.cmd,0,&v);
}

