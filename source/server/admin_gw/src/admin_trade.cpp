#include <string.h>

#include "E15_debug.h"
#include "stock_msg.h"
#include "admin_server.h"
#include "admin_utils.h"

int stratety_2_trade(TradeAdminItem * admin,ForwardStrategySigInfo * sig)
{
	sig->service->Notify(&admin->station_id,sig->cmd,sig->json,1);
	return 0;
}

int build_trader_info(TradeAdminItem * obj,E15_Value * v)
{
	E15_Value * t = v->InsertS(obj->info->bus->name);
	t->SetSS("ip",obj->info->bus->ip);
	t->SetSI("port",obj->info->bus->port);
	return 0;
}

void TradeAdminServer::OnOpenTrade(E15_ServiceInfo * info,E15_String *& json)
{
	//交易服务器
	E15_TreeItem * ti;
	info->user->user_type = RemoteType_Trade;

	TradeAdminItem * admin = 0;
	ti = m_station.GetItem(AdminItem_Type_Trade,info->bus->name);
	if( !ti->user_obj )
	{
		admin = new TradeAdminItem;
		ti->user_obj = admin;
		m_trade->PutTail( admin );
		admin->type = RemoteType_Trade;
	}
	else
	{
		admin = (TradeAdminItem*)ti->user_obj;
	}
	admin->info = info;
	admin->station_name = info->bus->name;
	admin->station_id = info->base->id;
	info->user->user_obj = ti->user_obj;

	m_trader_info.Reset();
	m_trade->each((int (*)(E15_Object *,void *))build_trader_info,&m_trader_info);

	{
		E15_ServiceCmd cmd;
		cmd.cmd = 3;
		cmd.status = 1;
		NofityAllApp(&cmd,&m_trader_info );
	}
	
	//给交易服务器发送策略信息
	E15_Debug::Log(0,"trade %s 登陆成功 ,admin item = %p\n",info->bus->name,admin);

}

void TradeAdminServer::do_Trade_Notify(TradeAdminItem * trade,E15_ServiceInfo * info,E15_ServiceCmd * cmd,E15_String *& data)
{
	if( trade->station_id.l == 0 )
	{
		trade->station_id = info->base->id;
		trade->force_notify = 1;
	}	
	if( Trade_Msg_TraderUserlist == cmd->cmd )
	{

		//用户列表，[{\"n\":\"%s\",\"m\":%lu,\"mag\":%lu,\"h\":%u,\"l\":%u,\"ok\":%d}]
		trade->LoadUser(data,&m_station);
		BuildAccountInfo(1);
//		m_account_json.Print();
		//账户信息
		do
		{
			if( m_account_cache.Length() == 0 )
				break;
			AppItem * ue = (AppItem * )m_ue->Head(0);
			if( !ue )
				break;
			cmd->cmd = Trade_Msg_ListUser;
			cmd->status = 1;
			while( ue )
			{
				NotifyUE(ue,cmd,m_account_cache.c_str(),m_account_cache.Length(),1);
				ue = (AppItem * )ue->Next();
			}

		}while(0);

		return ;
	}

	UserAdminItem * user = 0;
	user = trade->FindUser(&cmd->sender);
	if( !user )
	{
		E15_Debug::Printf(0,"cmd=%u, user[%u:%u] not found\n",cmd->cmd,cmd->sender.h,cmd->sender.l);
		return ;
	}

	//策略or交易服务器发送的配置或者持仓/平仓信息
	switch(cmd->cmd)
	{
	case Trade_Msg_AccountInfo:
	{
		if( !user )
			break;
		E15_TreeItem * ti = m_station.PeekItem(AdminItem_Type_Trade,info->bus->name);
		if( !ti )
			break;
		E15_Value v;
		v.Json_decode( data->c_str() , data->Length() );

		v.Print();

		user->m_init_money = v.BaseS("money");
		const char * name = v.BytesS("name",0);
		user->m_magnification = v.BaseS("magnification");
		if( user->m_magnification <= 0 )
			user->m_magnification = 10000;


		if( name )
		{
			user->login_name.Strcpy(name);
		}
		user->force_notify = 1;
	}
		break;
	case Trade_Msg_StrategeOpen2://策略开平仓通知
	case Trade_Msg_StrategeClose2://策略开平仓通知
		{
			//首先更新本地缓存
			E15_Value v;
			const char * json_str = data->c_str();
			v.Json_decode(json_str,data->Length());
//			v.Print();
//			E15_Debug::Printf(0,"user[%u:%u] %s do task %u \n",cmd->sender.h,cmd->sender.l,user->login_name.c_str(),cmd->cmd);

			HandleTradeInfo(user,&v,cmd->cmd == Trade_Msg_StrategeClose2);
			BuildAcountPositionCache(user);
			BuildStrategyPositionCache(user);

			NofityAllApp(cmd,data->c_str(),data->Length());
			NotifyUserPosition(user);
		}
		break;
	case Trade_Msg_StrategeGetTradeInfo: //持仓表
	{
		user->m_ins_map.Remove(0);
		user->m_ins_list->RemoveAll();
		user->m_pos_list->RemoveAll();

		int i;

		E15_Value v;
		E15_Value *vt;
		E15_Key * key;
		v.Json_decode(data->c_str(),data->Length());

		int cnt = v.Count();

		for( i=0; i< cnt; i++)
		{
			vt = v.At(i,&key);
			HandleTradeInfo(user,vt,0);
		}

		user->force_notify = 1;

		BuildAcountPositionCache(user);

		NofityAllApp(cmd,data->c_str(),data->Length());
		BuildAccountInfo(1);
		NotifyUserPosition(user);
	}
		break;
	case Trade_Msg_StrategeListStrategy: //策略列表
	{
		E15_Key * key;
		E15_Value v;
		E15_Value * value;
		E15_Value * vt;
		E15_Value * strategy;
		v.Json_decode(data->c_str(), data->Length() );
		value = v.First(&key);
		while( value )
		{
			strategy = 0;
			vt = value;
			if( vt )
				strategy = vt->ValueS("s");
			if( strategy )
			{
				unsigned int sid = strategy->BaseS("id");

				user->strategy_set->ClearProduct(sid);
				user->strategy_set->ClearInstrument(sid);

				user->strategy_set->Set(sid, vt);

				strategy_set->Set(sid, vt);
			}
			value = v.Next(&key);
		}

		user->m_strategy_list_v.Reset();
		user->strategy_set->ListStrategy(&user->m_strategy_list_v);

		E15_Debug::PrintfNT(0,"%s 策略列表:\n",user->station_name.c_str(),zip_buff->c_str());
		user->m_strategy_list_v.Print();

		m_strategy_list_v.Reset();
		strategy_set->ListStrategy(&m_strategy_list_v);

		NofityAllApp(cmd,&user->m_strategy_list_v);

		zip_buff->Reset();
		user->m_limit_cache_v.Reset();
		user->strategy_set->Printf(user->m_strategy_id, m_price.cache, &user->m_limit_cache_v);
	}
		break;
	case Trade_Msg_PositionInfo:
		if( !user )
			break;
		HandlePosInfo(user,data);
		BuildAcountPositionCache(user);
		NotifyUserPosition(user);
		BuildAccountInfo(1);
		user->force_notify = 1;
		break;
	default:
		break;
	}
}