#include <string.h>

#include "E15_stream.h"
#include "E15_debug.h"
#include "stock_msg.h"
#include "admin_server.h"

#include "admin_utils.h"
#include "price_info.h"
#include "position.h"
#include "E15_http_embed.h"

extern E15_HttpEmbed *g_http;

void TradeAdminServer::NotifyUE(AppItem *ue, E15_ServiceCmd *cmd, const char *data, int len, int safe_flag)
{
	cmd->receiver.id = ue->id.id;
	E15_String *s = 0;
	if( data && len > 0 )
	{
		s = new E15_String;
		s->Memcpy(data, len);
	}
	g_http->SelfData(cmd, s);
}

void TradeAdminServer::NotifyUE(AppItem * ue,  E15_ServiceCmd * cmd, E15_Value * v, int safe_flag )
{
	cmd->receiver.id = ue->id.id;
	E15_Value *s = 0;
	if( v )
	{
		s = new E15_Value;
		*s = *v ;
	}
	g_http->SelfData(cmd, s);
}

int TradeAdminServer::AdminNotifyDepth(AppItem *ue, int force)
{
	zip_buff->Reset();
	zip_buff->Sprintf("{");

	if (ue->user)
	{
		force |= ue->user->force_notify;

		if (ue->user->is_money_change || force)
			zip_buff->Append("\"trade\":{\"id\":\"%s\",\"m1\":%.2f,\"m2\":%.2f,\"m3\":%.2f},",
							 ue->user->login_name.c_str(), ue->user->m_money[0], ue->user->m_money[1], ue->user->m_money[2]);
	}

	if (ue->strategy)
	{
		force |= ue->strategy->force_notify;
	}

	zip_buff->Append("\"depth\":%s",depth_notify_data.c_str());


	zip_buff->Append("}");

	if (zip_buff->Length() < 13)
		return 0;

	if (force)
	{
		E15_Debug::Printf(0, "notify price %s\n", zip_buff->c_str());
	}

	cmd.cmd = Stock_Msg_LatestPrice;

	if (ue->is_web)
	{
		cmd.receiver.id = ue->id.id;
		g_http->SelfData(&cmd, zip_buff);
		zip_buff = new E15_String;
	}

	return 0;
}

int TradeAdminServer::AdminNotifyAccount()
{
	if( m_account_cache.Length() < 2 )
		return 0;

	cmd.cmd = Trade_Msg_ListUser;
	cmd.status = 0;
	//	NofityAccount2AllApp(admin,&cmd,m_account_cache.c_str(),m_account_cache.Length());
	AppRef *ref = (AppRef *)m_notify_account->Head(0);
	while (ref)
	{
		NotifyUE(ref->ue, &cmd, m_account_cache.c_str(), m_account_cache.Length());
		ref = (AppRef *)ref->Next();
	}
	return 0;
}

int TradeAdminServer::on_user_change(UserAdminItem *admin, AppItem *ue)
{
	// 通知配置
	if (admin->m_strategy_list_v.Count() > 0)
	{
		cmd.cmd = Trade_Msg_StrategeListStrategy;
		NotifyUE(ue, &cmd, &admin->m_strategy_list_v, 1);
	}
	// 最新价格
	AdminNotifyDepth(ue, 1);
	// 发送账户持仓信息
	cmd.cmd = Trade_Msg_UserPostion;
	NotifyUE(ue, &cmd, &admin->trade_pos_cache,1);
	// NotifyUserPosition(admin);
	cmd.status = 1; //发给选中的用户
	cmd.cmd = Trade_Msg_StrategePosInfo;
	NotifyUE(ue,&cmd,&admin->m_pos_cache_v,1);

	cmd.cmd = Trade_Msg_StrategeGetLimt;
	if ( admin->m_limit_cache_v.Count() > 0 )
		NotifyUE(ue,&cmd,&admin->m_limit_cache_v,1);
	else
	{
		cmd.status = admin->m_strategy_id;
		cmd.sender.id = ue->id.id;
		cmd.receiver.id = admin->user_id.id;
		Request(&admin->station_id,&cmd,0,0);
	}
	
	return 0;
}

void TradeAdminServer::doSubscribeDepth(AppItem *ue, StrategyAdminItem *admin)
{
	if (!admin)
		return;

	StrategyPositionById *pos = (StrategyPositionById *)admin->m_ins_list->Head(0);
	while (pos)
	{
		ue->SubscribeDepth(pos->price->ref->ins_id, pos->price);
		pos = (StrategyPositionById *)pos->Next();
	}

	if (admin->type == AdminItem_Type_User)
	{
		UserAdminItem *user = (UserAdminItem *)admin;
		ue->is_subscribe_pos = 1;
		PositionItem *pos2 = (PositionItem *)user->m_account_pos->Head(0);
		while (pos2)
		{
			ue->SubscribeDepth(pos2->price->ref->ins_id, pos2->price);
			pos2 = (PositionItem *)pos2->Next();
		}
	}

	AdminNotifyDepth(ue, 1);
}

void TradeAdminServer::doUnSubscribeDepth(AppItem *ue, StrategyAdminItem *admin)
{
	if (!admin)
		return;

	if (admin->type == AdminItem_Type_User)
	{
		ue->is_subscribe_pos = 0;
	}

	StrategyPositionById *pos = (StrategyPositionById *)admin->m_ins_list->Head(0);

	while (pos)
	{
		ue->UnSubscribeDepth(pos->price->ref->ins_id);
		pos = (StrategyPositionById *)pos->Next();
	}

	if (admin->type == AdminItem_Type_User)
	{
		UserAdminItem *user = (UserAdminItem *)admin;

		PositionItem *pos = (PositionItem *)user->m_account_pos->Head(0);
		while (pos)
		{
			ue->UnSubscribeDepth(pos->price->ref->ins_id);

			pos = (PositionItem *)pos->Next();
		}
	}

	AdminNotifyDepth(ue, 1);
}

void TradeAdminServer::HandTradeItemChange(AppItem *ue, const char *id,long strategy_id)
{
	E15_Debug::Printf(0, "%x:%x 切换用户到%s,strategy id = %ld\n", ue->id.h, ue->id.l, id,strategy_id);
	E15_TreeItem *ti = m_station.PeekItem(AdminItem_Type_User, id);
	if (!ti)
		return;
	if (ti->user_obj != ue->user)
	{
		ue->ref_by_account->Remove();
		doUnSubscribeDepth(ue, ue->user);
		ue->user = (UserAdminItem *)ti->user_obj;
		ue->user->m_app_list->PutTail(ue->ref_by_trade);
	}
	if( ue->user->m_strategy_id != strategy_id)
		ue->user->m_limit_cache_v.Reset();
	ue->user->m_strategy_id = strategy_id;//
	on_user_change(ue->user, ue);
}

void TradeAdminServer::HandStrategyItemChange(AppItem *ue, const char *id)
{
	E15_TreeItem *ti = m_station.PeekItem(AdminItem_Type_Strategy, id);
	if (!ti)
		return;
	if (ti->user_obj != ue->strategy)
	{
		doUnSubscribeDepth(ue, ue->strategy);
		ue->strategy = (StrategyAdminItem *)ti->user_obj;
		ue->strategy->m_app_list->PutTail(ue->ref_by_strategy);
	}

	on_strategy_change(ue->strategy, ue);
}

void TradeAdminServer::OnSubscribeAccount(AppItem *ue)
{
	if( m_account_cache.Length() < 2 )
		return ;

	ue->is_subscribe_pos = 1;

	m_notify_account->PutTail(ue->ref_by_account);
	cmd.cmd = Trade_Msg_ListUser;
	cmd.status = 0;
	NotifyUE(ue, &cmd, m_account_cache.c_str(), m_account_cache.Length(), 1);
}

struct web_notify_params
{
	E15_ServiceCmd *cmd;
	union
	{
		const char *data;
		E15_Value * v;
	};
	int len;
	
};

int do_notify_web(E15_TreeItem * obj,web_notify_params * p,int isLast)
{
	p->cmd->receiver.id = ((AppItem*)obj->user_obj)->id.id;
	E15_String *s = 0;
	
	if( p->data && p->len > 0 )
	{
		s = new E15_String;
		s->Memcpy(p->data, p->len);
	}
	g_http->SelfData(p->cmd, s);	
	return 0;
}

int do_notify_web_v(E15_TreeItem * obj,web_notify_params * p,int isLast)
{
	p->cmd->receiver.id = ((AppItem*)obj->user_obj)->id.id;
	E15_Value *s = 0;
	
	if( p->v )
	{
		s = new E15_Value;
		*s = *p->v;
	}
	g_http->SelfData(p->cmd, s);	
	return 0;
}

void TradeAdminServer::NofityAllApp( E15_ServiceCmd *cmd, const char *data, int len)
{
	// 通知所有客户端配置已更改
	web_notify_params params;
	params.cmd = cmd;
	params.data = data;
	params.len = len;

	web_hash.Each(0, (int (*)(E15_TreeItem *,void * ,int ))do_notify_web,&params);
}

void TradeAdminServer::NofityAllApp(E15_ServiceCmd * cmd,E15_Value * v )
{
	web_notify_params params;
	params.cmd = cmd;
	params.v = v;
	params.len = 0;

	web_hash.Each(0, (int (*)(E15_TreeItem *,void * ,int ))do_notify_web_v,&params);
}

void TradeAdminServer::NotifyStrategyServerList()
{
	if( strategy_server_info_v.Count() == 0 )
		return;
	cmd.cmd = Stock_Msg_StrategyList;
	web_notify_params params;
	params.cmd = &cmd;
	params.v = &strategy_server_info_v;

	web_hash.Each(0, (int (*)(E15_TreeItem *,void * ,int ))do_notify_web_v,&params);
}

void TradeAdminServer::NotifyUserPosition(UserAdminItem *user)
{
	cmd.cmd = Trade_Msg_UserPostion;
	AppRef *ref = (AppRef *)user->m_app_list->Head(0);
	while (ref)
	{
		NotifyUE(ref->ue, &cmd, &user->trade_pos_cache,1);
		ref = (AppRef *)ref->Next();
	}
}

struct ClearPositionInfo
{
	int tree_type;
	const char *info;
};

ClearPositionInfo clear_pos[] =
{
	{AdminItem_Type_Trade, "清理当前选中交易服务器仓位"},
	{AdminItem_Type_Strategy, "清理当前选中策略服务器的仓位"},
	{AdminItem_Type_Strategy, "清理所有策略的仓位"},
};

void TradeAdminServer::ClearPosition(AppItem *ue, E15_ServiceCmd * cmd, E15_String * data)
{
	E15_Value v;
	v.Json_decode( data->c_str(),data->Length());
	const char * user =  v.BytesS("user",0);
	if( !user )
	{
		StrategyAdminItem * strategy_item = by_strategy_id(cmd->status);
		if( !strategy_item )
			return;

		doClearStrategyPosition(strategy_item);
		return;
	}

	E15_TreeItem *ti = m_station.PeekItem(AdminItem_Type_User, user);
	if (!ti)
		return;
	if( !ti->user_obj )
		return;
	doClearTradePosition((UserAdminItem *)ti->user_obj);
}

void TradeAdminServer::BatchReOrder(AppItem *ue, unsigned int strategy_id, int type, const char *filter, int len)
{
	cmd.cmd = Trade_Msg_BatchReOrder; //
	cmd.status = type;
	if (0 != strategy_id)
	{
		if (!ue->strategy)
			return;
		if (ue->strategy->m_strategy_id != strategy_id)
			return;

		E15_Debug::Printf(0, "type=%d,策略 %u/%s 批量补仓@%s\n", type, strategy_id, ue->strategy->station_name.c_str(), filter);
		Request(&ue->strategy->station_id, &cmd, filter, len);
		return;
	}

	E15_Debug::Printf(0, "type=%d 所有策略 批量补仓@%s \n", type, filter);

	StrategyAdminItem *strategy = (StrategyAdminItem *)m_strategy->Head(0);
	while (strategy)
	{
		Request(&strategy->station_id, &cmd, filter, len);
		strategy = (StrategyAdminItem *)strategy->Next();
	}
}

StrategyAdminItem * TradeAdminServer::by_strategy_id( long long id)
{
	E15_String s;
	s.Sprintf("%llu",id);
	E15_TreeItem * ti = m_station.PeekItem(AdminItem_Type_StrategyId,s.c_str());
	if( !ti )
	{
		return 0;
	}
	if( !ti->user_obj )
		return 0;
	return (StrategyAdminItem *)ti->user_obj;
}

void TradeAdminServer::do_ue_request(AppItem * ue,E15_ServiceInfo * info,E15_ServiceCmd * cmd,E15_String * data)
{
	E15_Debug::Printf(0, "OnRequest(%u:%d) \n",cmd->cmd,cmd->status);
	switch(cmd->cmd)
	{
	case Stock_Msg_StrategyChange:
		HandStrategyItemChange(ue,data->c_str() );
		return;
	case Stock_Msg_AccountChange:
	{
		E15_Value v;
		v.Json_decode( data->c_str(),data->Length());
		const char * user =  v.BytesS("user",0);
		if( !user )
			break;
		HandTradeItemChange(ue,user,cmd->status);
		ue->is_subscribe_pos = 1;
		m_notify_account->PutTail(ue->ref_by_account);
	}
		return;
	case Stock_Msg_StrategyTestSetSpeed:
	case Stock_Msg_StrategyTestRange:
		if( history_net.id == 0 )
			break;
		Request(&history_net,cmd,(E15_String *)0);
		break;
	case Stock_Msg_StrategyTestStopPush:
		//历史行情，图表，策略
		if( history_net.id == 0 )//行情
			break;
		Request(&history_net,cmd,(const E15_String *)0);

		if( strategy_net.id != 0 )
			Request(&strategy_net,cmd,(const E15_String *)0);
		if( dia_net.id != 0 )
			Request(&dia_net,cmd,(const E15_String *)0);
		break;
	case Stock_Msg_StrategyTestStartPush:
		if( history_net.id == 0 )
			break; //历史tick服务器不在线，无法回测
		//首先停止其他任务
		{
			E15_ServiceCmd tempcmd;
			tempcmd.cmd = Stock_Msg_StrategyTestStopPush;
			Request(&history_net,&tempcmd,(const E15_String *)0);

			//图表服务器
			if(dia_net.id != 0 )
				Request(&dia_net,&tempcmd,(const E15_String *)0);
			//策略服务器
			if( strategy_net.id != 0 )
				Request(&strategy_net,&tempcmd,(const E15_String *)0);
		}

		//开始测试
		if( dia_net.id == 0 )
			break;
		if( strategy_net.id == 0 )
			break;

		//图表，策略，历史行情
		{
			value_buf.Json_decode(data->c_str(),data->Length());
			value_buf.Print();
			E15_Value * id_list = value_buf.ValueS("id_list");
			if( !id_list )
				break;
			E15_StringArray * sa = id_list->GetStringArray();
			if( !sa )
				break;
			E15_String * s = sa->At(0);
//			Request(&dia_net,cmd,s);
			Request(&strategy_net,cmd,s);
//			Request(&history_net,cmd,s);
		}
		//首先给策略服务器发送开始测试指令
		break;
	case Stock_Msg_DiaSet:
		if(dia_net.id == 0 )
			break;
		Request(&dia_net,cmd,data);
		break;
	case Trade_Msg_SubscribAccount:	//订阅持仓和权益:
		OnSubscribeAccount(ue);
		return;
	case Trade_Msg_UnSubscribAccount:	//取消订阅持仓和权益:
		ue->ref_by_account->Remove();
		return;
	case Stock_Msg_SubscribeDepthByTradePos:
		doSubscribeDepth(ue,ue->user);	//订阅行情信息
		return;
	case Stock_Msg_SubscribeDepthByStrategyPos:
		doSubscribeDepth(ue,ue->strategy);	//订阅行情信息
		return;
	case Stock_Msg_UnSubscribeDepthByTradePos:
		doUnSubscribeDepth(ue,ue->user);
		return;
	case Stock_Msg_UnSubscribeDepthByStrategyPos:
		doUnSubscribeDepth(ue,ue->strategy);
		return;

	case Trade_Msg_BatchReOrder: //批量重新开仓
		BatchReOrder(ue,cmd->receiver.l,cmd->status,data->c_str(),data->Length());
		return;
	case Trade_Msg_StrategeCtrlS:
	case Trade_Msg_StrategeCtrlP:
	case Trade_Msg_StrategyPosClose: 	//平策略仓位
	case Trade_Msg_StrategyPosReopen:	//补仓操作
		{
			if( !data )
				break;
			E15_Value v;
			v.Json_decode( data->c_str(),data->Length());
			const char * user =  v.BytesS("user",0);
			E15_Id * station_id = 0;

			UserAdminItem * user_admin = 0;
			do
			{
				if( user )
				{
					E15_TreeItem *ti = m_station.PeekItem(AdminItem_Type_User, user);
					if (!ti)
						break;
					if( !ti->user_obj )
						break;
					cmd->receiver.id = ((UserAdminItem *)ti->user_obj)->user_id.id;
					station_id = &((UserAdminItem *)ti->user_obj)->station_id;
					user_admin = (UserAdminItem *)ti->user_obj;
					break;
				}
				StrategyAdminItem * strategy_item = by_strategy_id(cmd->status);
				if( !strategy_item )
					break;

				station_id = &strategy_item->station_id;
			} while (0);
			if( !station_id )
				break;
			if( cmd->cmd == Trade_Msg_StrategeCtrlS || cmd->cmd == Trade_Msg_StrategeCtrlP)
			{
				Request(station_id, cmd, data);
				break;
			}
			unsigned long req_len = 0;
			const char *req = v.BytesS("req",&req_len);
			if( !req )
				break;
			if( !user_admin )
			{
				Request(station_id, cmd, req,req_len);
				break;
			}
			const char * ins = 0;
			TradeUUID2 *uuid = 0;
			int data_len = Decode_InstrumentPreData(req,req_len,&ins,(const char **)&uuid);
			if( data_len != sizeof(TradeUUID2))
				return;
			StrategyPositionItem *pos = FindUserPos(user_admin,ins,uuid);
			if( !pos )
				break;
			{
				E15_String s;
				TradeTaskRequest2 * req = (TradeTaskRequest2 *)SerializeWithInstrumentID(&s,pos->ins->ref->ins_id,sizeof(TradeTaskRequest2));
				
				req->uuid = pos->uuid;

				req->version = 2;
				req->order_price = 0;
				req->strategy_price = pos->ins->price_notify;
				req->stop_price = pos->ins->price_notify;
				req->magnification = user_admin->m_magnification;
				cmd->cmd = Trade_Msg_StrategeForceClose2;
				cmd->status = 0;
				Request(&user_admin->station_id,cmd,s.c_str(),s.Length() );
			}
		}
		break;
	case Trade_Msg_ClearPosition: //清理仓位
	{
		ClearPosition(ue,cmd,data);
	}
		return;
	default:
		break;
	}

	if( cmd->cmd < Trade_Msg_StrategyMsg )
	{
		//发送给交易服务器的
		if( !ue->user )
			//还没有正确选择用户前，只能以下3个操作
			return ;
		switch(cmd->cmd)
		{
		case Trade_Msg_StrategeGetLimt:
			if( ue->user->m_strategy_id != (unsigned int)cmd->status )
			{
				ue->user->m_strategy_id = (unsigned int)cmd->status;

				zip_buff->Reset();
				ue->user->m_limit_cache_v.Reset();
				ue->user->strategy_set->Printf(ue->user->m_strategy_id, m_price.cache, &ue->user->m_limit_cache_v);
				E15_Debug::Printf(0,"!!!!!!!!!!debug \n");
				//ue->user->m_limit_cache_v.Print();

			}
			if( ue->is_web )
			{

			}
			else
				Response(&info->base->id,cmd,&ue->user->m_limit_cache_v);

			break;
		case Trade_Msg_StrategeSetUser:
		case Trade_Msg_StrategeSetProduct://
		case Trade_Msg_StrategeSetInstrument://
		case Trade_Msg_StrategeForceClose://平仓
		case Trade_Msg_StrategeForceClose2://平仓
		case Trade_Msg_GetHistoryTrade:
		case Trade_Msg_UserOpen:				//人工开仓(由用户自行平仓)
		case Trade_Msg_UserClose:			//人工平指定合约的指定仓位，与策略无关
			if( ue->user->station_id.l == 0 )
			{
				if( ue->is_web )
				{
					
				}
				else				
					Response(&info->base->id,cmd,(E15_Value *)0);
				return ;
			}
			//转发请求

			cmd->sender.h = ue->id.h;
			cmd->sender.l = ue->id.l;

			cmd->receiver.id = ue->user->user_id.id;
			Request(&ue->user->station_id,cmd,data);
			break; //直接转发到对应服务器，然后等服务器结果后再更新本地服务器
		case Trade_Msg_StrategyPosRemove:
		{
			cmd->receiver = cmd->sender;
			cmd->sender = info->base->id;
			cmd->receiver.id = ue->user->user_id.id;

			ForwardPosRemove(&ue->user->station_id,cmd,data);
		}
			break;
		case Trade_Msg_StrategeGetTradeInfo:
			//Trade_Msg_StrategePosInfo
			if( ue->is_web )
			{
				
			}
			else			
				Response(&info->base->id,cmd,&ue->user->m_pos_cache_v);
			break;
		case Trade_Msg_StrategeListStrategy:
		{
			//ue->user->strategy_set->ListStrategy(s)
			if( ue->is_web )
			{
				
			}
			else			
				Response(&info->base->id,cmd,&ue->user->m_strategy_list_v);
		}
			break;
		case Trade_Msg_SubscribAccount:	//订阅持仓和权益:
			OnSubscribeAccount(ue);
			break;
		case Trade_Msg_UnSubscribAccount:	//订阅持仓和权益:
			ue->ref_by_account->Remove();
			break;
		default:
			break;
		}
	}
	else
	{	
		if( !ue->strategy )
			return ;//还没有选择正确的策略服务器

		switch(cmd->cmd )
		{
		case Trade_Msg_StrategyFilter:		//设置开仓过滤模式（管理工具发送给策略服务器）
		case Trade_Msg_StrategyPlugin:		//传递给策略的json（管理工具发送给策略服务器）
		case Trade_Msg_StrategyHistory:		//查询历史开仓（管理工具发送给策略服务器）
			cmd->sender.h = ue->id.h;
			cmd->sender.l = ue->id.l;
			Request(&ue->strategy->station_id,cmd,data);
			break;
		case Trade_Msg_BatchReOrder:
			return;
		default:
			break;
		}
	}
}