#include <string.h>

#include "E15_debug.h"
#include "stock_msg.h"
#include "admin_server.h"
#include "admin_utils.h"

#include "position.h"

#include "E15_http_embed.h"

extern E15_HttpEmbed * g_http;

int do_send_pos_to_web(StrategyAdminItem * admin,AppItem * web_ue)
{
	E15_ServiceCmd cmd;
	cmd.cmd = Trade_Msg_StrategeGetTradeInfo;
	cmd.receiver.id = web_ue->id.id;
	E15_Value *v = new E15_Value;
	*v = admin->m_pos_cache_v;
	g_http->SelfData(&cmd, v);
	return 0;
}

int do_notify_strategy_info(StrategyAdminItem * admin,AppItem * web_ue)
{
	if( !admin->strategy_info)
		return 0;
	if( admin->strategy_info->Length() == 0 )
		return 0;
	
	E15_ServiceCmd cmd;
	cmd.cmd = Trade_Msg_StrategeSetUser;
	cmd.receiver.id = web_ue->id.id;

	E15_String *v = new E15_String;
	*v = *admin->strategy_info;
	g_http->SelfData(&cmd, v);
	return 0;
}

void TradeAdminServer::OnOpenStrategy(E15_ServiceInfo * info,E15_String *& json)
{
	E15_TreeItem * ti;
		//策略服务器
	info->user->user_type = RemoteType_Strategy;

	ti = m_station.GetItem(AdminItem_Type_Strategy,info->bus->name);
	if( !ti->user_obj )
	{
		ti->user_obj = new StrategyAdminItem;
		m_strategy->PutTail( (E15_QueueItem * )ti->user_obj );
	}

	info->user->user_obj = ti->user_obj;
	StrategyAdminItem * admin = (StrategyAdminItem*)ti->user_obj;
	admin->station_name.Strcpy(info->bus->name);
	admin->station_id = info->base->id;
	admin->N = info->bus->N;
	admin->info = info;
	admin->force_notify = 1;

	admin->type = RemoteType_Strategy;
	E15_Debug::Log(0,"strategy %s 登陆成功\n",info->bus->name);
	E15_Debug::Printf(0,"strategy %s 登陆成功\n",info->bus->name);
}


int TradeAdminServer::HandleTradeInfo(E15_Id * resid,StrategyAdminItem * user,E15_String * data,int close_flag,E15_Value * notify_data)
{
	TradeTaskRequest2 * req = 0;
	const char * id = GetInstrumentAndData(data->c_str(),data->Length(),(const char **)&req);

	if( close_flag )
	{
		E15_TreeItem * ti = user->m_ins_map.PeekItem(0,id);
		if( !ti )
			return 0;
		if( !ti->user_obj )
			return 0 ;

		StrategyPositionById * pos_list = (StrategyPositionById*)ti->user_obj;
		StrategyPositionItem *pos = (StrategyPositionItem *)pos_list->m_hash->Remove3(req->uuid.strategy_user,req->uuid.day_time,req->uuid.trade);

		int dir = req->uuid.Direct;
		long long price = 0;

		if( pos )
		{
			dir = pos->dir;
			price = pos->price;
		}
		else
		{
			E15_Debug::Printf(0, "平仓%s uuid=[%u,%u,%u,%u,%u,%d,%d,%u,%u],resid=[%u,%u] 未找到对应的仓位信息\n",
					id,
					req->uuid.src,req->uuid.strategy,req->uuid.date,req->uuid.time,req->uuid.level,req->uuid.seq,req->uuid.Direct,req->uuid.overweight,req->uuid.subpolicy,
					resid->h,resid->l);
		}
		do
		{
			if( !notify_data )
				break;
			notify_data->InsertS("ins")->SetData(id);
			notify_data->InsertS("dir")->SetData(dir);
			notify_data->InsertS("v")->SetData(0);
			notify_data->InsertS("o")->SetData(price);
			notify_data->InsertS("c")->SetData(req->strategy_price);
			E15_Value * uuid = notify_data->InsertS("uuid");
			FormatTradeUUID2V(&req->uuid,uuid);
			E15_Value * rid = notify_data->InsertS("resid");
			rid->AppendUInt(resid->h);
			rid->AppendUInt(resid->l);

		} while (0);

		delete pos;

		if( pos_list->m_hash->Count() == 0 )
		{
			ti->user_obj = 0;
			user->m_ins_map.Remove(0,id); //该合约没有持仓了

			AppRef *ref = (AppRef * )user->m_app_list->Head(0);
			while( ref )
			{
				ref->ue->UnSubscribeDepth(id);
				ref = (AppRef * )ref->Next();
			}

			delete pos_list; //删除该合约
		}
		//通知所有
		return Trade_Msg_StrategeCloseSignal;
	}

	//开仓

	E15_TreeItem * ti = user->m_ins_map.GetItem(0,id);

	StrategyPositionById * pos_list = (StrategyPositionById*)ti->user_obj;
	if( !ti->user_obj )
	{
		ti->user_obj = new StrategyPositionById;
		pos_list = (StrategyPositionById*)ti->user_obj;
		pos_list->price = m_price.price.GetPrice(id);
		pos_list->price->ref->Ref(m_price_ref);

		user->m_ins_list->PutTail( pos_list );

		AppRef *ref = (AppRef * )user->m_app_list->Head(0);
		while( ref )
		{
			ref->ue->SubscribeDepth(id,pos_list->price);
			ref = (AppRef * )ref->Next();
		}
	}
	//开仓信息

	StrategyPositionItem *pos = (StrategyPositionItem *)pos_list->m_hash->Lookup3(req->uuid.strategy_user,req->uuid.day_time,req->uuid.trade);
	if( !pos )
	{
		pos = new StrategyPositionItem;
		pos->uuid = req->uuid;
		pos->dir = req->uuid.Direct;
		pos->volume = req->volume;
		pos->price = req->strategy_price;
		pos->ins = pos_list->price;
		pos->resid.id = resid->id;

		FormatTradeUUID2V(&req->uuid,&pos->uuid_fmt);

		pos_list->m_hash->SetAt3(pos,req->uuid.strategy_user,req->uuid.day_time,req->uuid.trade);
		user->m_pos_list->PutTail( pos );
	}

	do
	{
		if( !notify_data )
			break;
		notify_data->InsertS("ins")->SetData(id);
		notify_data->InsertS("dir")->SetData((int)req->uuid.Direct);
		if( req->volume > 0 )
			notify_data->InsertS("v")->SetData(req->volume);
		else
			notify_data->InsertS("v")->SetData(1);
		notify_data->InsertS("o")->SetData(req->strategy_price);
		E15_Value * uuid = notify_data->InsertS("uuid");
		FormatTradeUUID2V(&req->uuid,uuid);
		E15_Value * rid = notify_data->InsertS("resid");
		rid->AppendUInt(resid->h);
		rid->AppendUInt(resid->l);
		E15_Debug::Printf(0, "策略开仓 ");
		notify_data->Print();
	} while (0);	

	return Trade_Msg_StrategeOpenSignal;
}

int TradeAdminServer::on_strategy_change(StrategyAdminItem * admin,AppItem * ue)
{
	cmd.cmd = Trade_Msg_StrategePosInfo;
	cmd.status = admin->m_strategy_id;
	NotifyUE(ue,&cmd,&admin->m_pos_cache_v);

	doSubscribeDepth(ue,ue->strategy);
	return 0;
}

void TradeAdminServer::BuildStrategyServerInfoCache()
{
	strategy_server_info_v.Reset();
	m_strategy->each( (int (*)(E15_Object *,void * ))fBuildStrategyServerInfoCache, &strategy_server_info_v);
}

void TradeAdminServer::BuildStrategyPositionCache(StrategyAdminItem * admin )
{
	admin->m_pos_cache_v.Reset();
	admin->m_pos_list->each((int (*)(E15_Object * ,void * ))json_pos,&admin->m_pos_cache_v);
}

void TradeAdminServer::doClearStrategyPosition(StrategyAdminItem * admin)
{
	StrategyPositionItem * pos = (StrategyPositionItem *)admin->m_pos_list->Head(0);
	if( !pos )
		return ;

	E15_String json;
	cmd.cmd = Trade_Msg_StrategyPosClose;
	cmd.status = 0;

	while( pos )
	{
		SerializeWithInstrumentID(&json,pos->ins->ref->ins_id,0);
		json.Memcat((const char *)&pos->uuid,sizeof(pos->uuid));

		cmd.receiver.h = pos->resid.h;
		cmd.receiver.l = pos->resid.l;

		Request(&admin->station_id,&cmd,json.c_str(),json.Length() );
		pos = (StrategyPositionItem *)pos->Next();
	}
}

int notify_money_2_ue(AppRef *ref,E15_Value *v,int isLast)
{
	if (ref->ue->is_web )
	{
		E15_ServiceCmd cmd;
		cmd.cmd = Trade_Msg_StrategeMoneyInfo;
		cmd.receiver.id = ref->ue->id.id;
		E15_Value * t = new E15_Value;
		*t = *v;
		g_http->SelfData(&cmd,t);
		return 0;
	}
	return 0;
}

int notify_signal_2_ue(AppRef *ref,E15_Value *v,int isLast)
{
	if (ref->ue->is_web )
	{
		E15_ServiceCmd cmd;
		cmd.cmd = Trade_Msg_StrategeDisplayInfo;
		cmd.receiver.id = ref->ue->id.id;
		E15_Value * t = new E15_Value;
		*t = *v;
		g_http->SelfData(&cmd,t);
		return 0;
	}
	return 0;
}

int notify_mark_2_ue(AppRef *ref,E15_String *v,int isLast)
{
	if (ref->ue->is_web )
	{
		E15_ServiceCmd cmd;
		cmd.cmd = Stock_Msg_MarkData;
		cmd.receiver.id = ref->ue->id.id;
		E15_String * t = new E15_String;
		*t = *v;
		g_http->SelfData(&cmd,t);
		return 0;
	}
	return 0;
}

//转发策略信号到交易服务器 TradeAdminItem
int stratety_2_trade(TradeAdminItem * admin,ForwardStrategySigInfo * sig);
int notify_dia_2_ue(AppRef *ref,E15_Value *v,int isLast);

void TradeAdminServer::do_Strategy_Notify(StrategyAdminItem * strategy_item,E15_ServiceInfo * sf,E15_ServiceCmd * cmd,E15_String *& data)
{
	if( strategy_item->station_id.l == 0 )
	{
		strategy_item->station_id = sf->base->id;
		strategy_item->force_notify = 1;
	}
	//策略or交易服务器发送的配置或者持仓/平仓信息
	switch(cmd->cmd)
	{
	case Stock_Msg_PluginNotifyJson :
	{
		//"{cmd:1,info:{ins:\"%s\",dia:%u,idh:%u,idl:%u,pclose:%lld,ppos:%lld}}
		E15_Value * v = new E15_Value ;
		v->Json_decode(data->c_str(),data->Length());
		int nc = v->BaseS("cmd");
		if( nc != 1 )
		{
			delete v;
			return;
		}
		E15_Value * info = v->ValueS("info");
		if( !info )
		{
			delete v;
			return;
		}

		//需要写缓存数据库了
		E15_Value * v2 = new E15_Value ;
		*v2 = *info;
		dbreq.json_input = v2;
		dbreq.templateid = 401; //写money数据
		dbreq.json_input_need_del = 1;
		db_module->Request(0,&dbreq,0,0,0);
		dbreq.json_input_need_del = 0;

		do
		{
			const char * id = info->BytesS("ins",0);
			if( !id )
				break;
			E15_QIF_Instrument * stock = m_price.cache->PeekInstrument(id);
			if( !stock )
				break;
			stock->quote_obj->m_subscribe->each( (int (*)(E15_Object *,void *,int ))notify_money_2_ue,info);
		} while (0);

		delete v;
		return;
	}
		break;
	case Stock_Msg_MarkData:
	{
		DiaMarkInfo * mark_info = 0;
		int len = data->Length();
		const char * ptr = data->c_str();
		const char * id = GetInstrumentAndData(ptr,len,(const char **)&mark_info);
		E15_QIF_Instrument * stock = m_price.cache->PeekInstrument(id);
		if( !stock )
			break;
		if( !mark_info )
			break;
		int offset = (const char *)mark_info - ptr;
		if( (len - offset ) < sizeof(DiaMarkInfo) )
			break;

		if(mark_info->mark_uuid.uuid != 0 )
		{
			//需要处理储存
			E15_Value * json_input = new E15_Value ;
			json_input->SetSS("ins",id);
			json_input->SetSI("dia",mark_info->dia_type);
			json_input->SetSI("day",mark_info->dia_seq.day);
			json_input->InsertS("id")->SetInt64(mark_info->mark_uuid.uuid);

			if( mark_info->mode == 0 )
			{
				//删除
				dbreq.templateid = 501;
			}
			else
			{
				//修改或添加
				dbreq.templateid = 502;
				json_input->InsertS("json")->GetString()->Memcpy(ptr,len);
			}
			dbreq.json_input = json_input;
			dbreq.json_input_need_del = 1;
			db_module->Request(0,&dbreq,0,0,0);
			dbreq.json_input_need_del = 0;
		}
		//转发请求到ue
		stock->quote_obj->m_subscribe->each( (int (*)(E15_Object *,void *,int ))notify_mark_2_ue,data);
		return;
	}
		break;
	case Trade_Msg_StrategeSetUser://策略服务器发送过来的策略描述
	{		
		if( strategy_item->m_strategy_id != cmd->status)
		{
			if( strategy_item->strategy_id_str.Length() > 0 )
			{
				m_station.Remove(AdminItem_Type_StrategyId,strategy_item->strategy_id_str.c_str());
			}
		}
		strategy_item->m_strategy_id = cmd->status;
		delete strategy_item->strategy_info;
		strategy_item->strategy_info = data;

		strategy_item->strategy_id_str.Sprintf("%lu",strategy_item->m_strategy_id);
		E15_TreeItem * ti = m_station.GetItem(AdminItem_Type_StrategyId,strategy_item->strategy_id_str.c_str());
		ti->user_obj = strategy_item;

		strategy_set->SetStrategy(cmd->status, data);

		BuildStrategyServerInfoCache();

		NotifyStrategyServerList();

		ForwardStrategySigInfo fi;
		fi.service = this;
		fi.cmd = cmd;
		fi.json = data;
		m_trade->each((int (*)(E15_Object *,void *))stratety_2_trade,&fi);

		data = 0;
	}
		break;
	case Trade_Msg_StrategeOpen2://策略开平仓通知
	case Trade_Msg_StrategeClose2://策略开平仓通知
		{
			//生成图表显示用的数据
			//首先，转发给交易服务器
			ForwardStrategySigInfo fi;
			fi.service = this;
			fi.cmd = cmd;
			fi.json = data;
			m_trade->each((int (*)(E15_Object *,void *))stratety_2_trade,&fi);

			//保存到数据库
			TradeTaskRequest2 * req = 0;
			const char * id = GetInstrumentAndData(data->c_str(),data->Length(),(const char **)&req);
			E15_QIF_Instrument * stock = m_price.cache->PeekInstrument( id );

			TradeDisplayInfo display_info;
			TradeDisplayInfo * trade_info = &display_info;
			trade_info->direct = req->uuid.Direct;
			trade_info->volume = req->volume;
			trade_info->price = req->strategy_price;
			trade_info->open_close = cmd->cmd == Trade_Msg_StrategeOpen2 ? 1 : 0;
			trade_info->datetime.uuid = req->tick_seq.uuid;
			trade_info->dia_type = cmd->receiver.h;
			trade_info->dia_seq.uuid = req->dia_seq.uuid;
			trade_info->taskId =  req->uuid;

			E15_Value * json_input = new E15_Value;

			json_input->SetSS("ins",id);
			json_input->SetSI("day",req->tick_seq.day);
			json_input->SetSI("openclose",trade_info->open_close);
			json_input->InsertS("id1")->SetInt64(req->uuid.id_arr[0]);
			json_input->InsertS("id2")->SetInt64(req->uuid.id_arr[1]);
			json_input->InsertS("id3")->SetInt64(req->uuid.id_arr[2]);
			E15_Value * sig = json_input->InsertS("sig");
			sig->Init(E15_Value::Value_STRING);
			sig->GetString()->Memcpy( (char *)trade_info,sizeof(TradeDisplayInfo));

			dbreq.json_input = json_input;
			dbreq.templateid = 102; //写dia数据

			stock->quote_obj->m_subscribe->each( (int (*)(E15_Object *,void *,int ))notify_signal_2_ue,json_input);

			dbreq.json_input_need_del = 1;
			db_module->Request(0,&dbreq,0,0,0);
			dbreq.json_input_need_del = 0;
			
			E15_Value v;
			cmd->receiver.h = req->day;
			cmd->receiver.l = req->time;	

			//通知给监控终端	
			//从策略服务器发送的不一样
			cmd->cmd = HandleTradeInfo(&cmd->sender,strategy_item,data,cmd->cmd == Trade_Msg_StrategeClose2,&v);
			BuildStrategyPositionCache(strategy_item);
			NofityAllApp(cmd,&v);
		}
		break;
	case Trade_Msg_StrategeGetTradeInfo: //持仓表
	{
		strategy_item->m_ins_map.Remove(0);
		strategy_item->m_ins_list->RemoveAll();
		strategy_item->m_pos_list->RemoveAll();

		int i;

		E15_Value v;
		E15_Value *vt;
		E15_Key * key;
		v.Json_decode(data->c_str(),data->Length());

		int cnt = v.Count();

		for( i=0; i< cnt; i++)
		{
			vt = v.At(i,&key);
			HandleTradeInfo(strategy_item,vt,0);
		}

		strategy_item->force_notify = 1;
		BuildStrategyPositionCache(strategy_item);

		NofityAllApp(cmd,data->c_str(),data->Length());
	}
		break;
	case Stock_Msg_StrategyTestFinish:
		NofityAllApp(cmd,data->c_str(),data->Length());
		break;
	default:
		break;
	}
}
