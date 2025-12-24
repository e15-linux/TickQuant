#include <string.h>

#include "E15_debug.h"
#include "stock_msg.h"
#include "admin_server.h"
#include "admin_utils.h"

#include "position.h"
#include "price_info.h"


void TradeAdminServer::HandlePosInfo(UserAdminItem * admin,E15_String * s)
{
	E15_Value *v;
	E15_Value json;
	json.Json_decode(s->c_str(), s->Length() );

	//首先，清理原来的订阅
	AppRef * ref = (AppRef * )admin->m_app_list->Head(0);
	while( ref )
	{
		ref->ue->UnSubscribeTradeDepth( admin);
		ref = (AppRef * )ref->Next();
	}

	admin->m_account_pos->RemoveAll();
	admin->m_ins_map.Remove(1);

	v = json.ValueS("base");
	if( v )
		admin->m_base_money = v->GetDouble();
	v = json.ValueS("Frozen");
	if( v )
		admin->m_frozen = v->GetDouble();

	v = json.ValueS("profit");
	if( v )
		admin->m_profit = v->GetDouble();

	v = json.ValueS("charge");
	if( v )
	{
		admin->m_charge = v->GetDouble();
	}
	E15_Debug::Printf(0, "%s %.2f %.2f %lld %.2f\n",admin->login_name.c_str(),admin->m_base_money,admin->m_frozen,admin->m_profit,admin->m_charge);

	v = json.ValueS("pos");
	if( !v )
		return;
	E15_Value * vt = v;

	E15_Key * key;
	E15_Value * item;

	E15_Value * vm;
	E15_TreeItem * ti;

	PositionItem *pos_list = 0;
	item = vt->First( &key) ;
	unsigned long cnt;
	while( item )
	{
		const char * id = item->BytesS("id",0);
		ti = admin->m_ins_map.GetItem(1, id);
		pos_list = (PositionItem*)ti->user_obj;
		if( !ti->user_obj )
		{
			ti->user_obj = new PositionItem;
			pos_list = (PositionItem*)ti->user_obj;

			pos_list->price = m_price.price.GetPrice(id);
			pos_list->price->ref->Ref(m_price_ref);

			admin->m_account_pos->PutTail( (E15_QueueItem *) ti->user_obj  );
		}
		PositionItem * pi = (PositionItem *)ti->user_obj;

		pi->price->LongMargin = item->BaseS("LM");
		pi->price->ShortMargin = item->BaseS("SM");

		pos_list->price->Settlement = item->BaseS("S");
		pos_list->price->Multiple = item->BaseS("multi");

		if( !pos_list->price->ref->ins )
		{
			pos_list->price->price_notify = item->BaseS("o");
			pos_list->price->price_calc = pos_list->price->price_notify;

		}
		else if( pos_list->price->ref->ins->depth->base.nPrice == 0 )
		{
			MarketDepthData2 * depth = (MarketDepthData2*)pos_list->price->ref->ins->depth;
			depth->base.nPrice = item->BaseS("P");
			depth->fix.PreSettlementPrice = item->BaseS("S");
			depth->fix.SettlementPrice = pos_list->price->ref->ins->depth->fix.PreSettlementPrice;
		}

		vm = item->ValueS("pre");
		if( vm )
		{
			cnt = 0;
			unsigned long * vol = vm->GetULongArray(&cnt);
			if( cnt == 4 )
			{
				pi->pre.volume_sell =vol[0];
				pi->pre.sell_price = vol[1];

				pi->pre.volume_buy =vol[2];
				pi->pre.buy_price = vol[3];
			}
		}
		vm = item->ValueS("today");
		if( vm )
		{
			cnt = 0;
			long * vol = vm->GetLongArray(&cnt);
			if( cnt == 4 )
			{
				pi->today.volume_sell =vol[0];
				pi->today.sell_price = vol[1];

				pi->today.volume_buy =vol[2];
				pi->today.buy_price = vol[3];
			}
		}

		// E15_Debug::PrintfNT(0, "%s %lld %lld %lld 昨[空(%u/%lu) 多(%u/%lu)]  今[空(%u/%lu) 多(%u/%lu)]\n",
		// 		id,pi->price->Multiple,pi->price->LongMargin,pi->price->ShortMargin,
		// 		pi->pre.volume_sell,pi->pre.sell_price,pi->pre.volume_buy,pi->pre.buy_price,
		// 		pi->today.volume_sell,pi->today.sell_price,pi->today.volume_buy,pi->today.buy_price);
		item = vt->Next(&key);
	}
	ref = (AppRef * )admin->m_app_list->Head(0);
	while( ref )
	{
		ref->ue->SubscribeTradeDepth(admin);
		ref = (AppRef * )ref->Next();
	}
}

int TradeAdminServer::CalcMoney(UserAdminItem * admin,int force)
{
	PostionProfit pp = {0};
	pp.force = force | admin->force_notify;

	admin->is_money_change = 0;
	if( pp.force )
		pp.is_change = 1;

	admin->m_account_pos->each((int (*)(E15_Object *,void *))do_calc_money, &pp);

	admin->m_money[0] = admin->m_base_money +  admin->m_profit - admin->m_charge + ((double)(pp.settlement ))/admin->m_magnification;
	admin->m_money[1] = ((double)pp.total) / admin->m_magnification;
	admin->m_money[2] = admin->m_money[0] - (pp.margin/ 10000000000.0) - admin->m_frozen;

	admin->is_money_change = pp.is_change;
	return pp.is_change;
}

int TradeAdminServer::BuildAccountInfo(TradeAdminItem * trade,E15_Value * json,int force)
{
	//计算资金
	UserAdminItem * item;
	E15_Value * v;
	item = (UserAdminItem*)trade->m_users->Head(0);
	while( item )
	{
		if( !item->remove_flag )
		{
			if( CalcMoney(item,force) )
				accont_cache_cnt++;
			v = json->InsertAt(-1);
			v->InsertS("id")->SetData(item->login_name.c_str());
			v->InsertS("name")->SetData(item->login_name.c_str());
			v->InsertS("status")->SetData(item->status);

			v->InsertS("m0")->SetData(item->m_init_money);
			v->InsertS("m1")->SetData(item->m_money[0]);
			v->InsertS("m2")->SetData(item->m_money[1]);
			v->InsertS("m3")->SetData(item->m_money[2]);
			v->InsertS("station")->SetData(trade->info->bus->name);
		}

		item = (UserAdminItem*)item->Next();
	}
	return accont_cache_cnt;
}

void TradeAdminServer::BuildAccountInfo(int force)
{
	accont_cache_cnt = 0;
	TradeAdminItem * trade = (TradeAdminItem*)m_trade->Head(0);
	if( !trade )
		return ;
	m_account_json.Reset();
	while( trade )
	{
		BuildAccountInfo(trade,&m_account_json,force);
		trade = (TradeAdminItem*)trade->Next();
	}

	m_account_cache.Reset();
	m_account_json.Dump(&m_account_cache);
}

void TradeAdminServer::PrintAccountInfo()
{
	TradeAdminItem * trade = (TradeAdminItem*)m_trade->Head(0);
	if( !trade )
		return ;

	while( trade )
	{
		UserAdminItem * item;
		item = (UserAdminItem*)trade->m_users->Head(0);
		//计算资金
		while( item )
		{
			if( CalcMoney(item,1) )

			E15_Debug::PrintfNT(0,"[%s/%s/%d] 本金:%.3f 万 权益:%.3f 万,持盈:%ld \n",
				item->login_name.c_str() ,item->station_name.c_str(), item->status ,
				((double)item->m_init_money)/10000,item->m_money[0] / 10000.0,(long )item->m_money[1]);

			item = (UserAdminItem*)item->Next();
		}
		trade = (TradeAdminItem*)trade->Next();
	}
}

StrategyPositionItem * TradeAdminServer::FindUserPos(UserAdminItem * admin,const char * ins,TradeUUID2 * uuid)
{
	E15_TreeItem * ti = admin->m_ins_map.PeekItem(0,ins);
	if( !ti )
		return 0;
	if( !ti->user_obj )
		return 0;

	StrategyPositionById * pos_list = (StrategyPositionById*)ti->user_obj;
	StrategyPositionItem *pos = (StrategyPositionItem *)pos_list->m_hash->Remove3(uuid->strategy_user,uuid->day_time,uuid->trade);
	return pos;
}

void TradeAdminServer::HandleTradeInfo(StrategyAdminItem * admin,E15_Value * vt,int close_flag)
{
	const char * id = vt->BytesS("ins",0);
	if( !id )
		return ;

	TradeUUID2 trade_id;
	E15_Value *uuid;
	uuid = vt->ValueS("uuid");
	if( !uuid )
		return ;

	unsigned long cnt;
	long *uuid_a = uuid->GetLongArray(&cnt);
	if( cnt < 8 )
		return ;

	trade_id.subpolicy = 0;
	trade_id.src = uuid_a[0]; //admin->N
	trade_id.strategy = uuid_a[1];
	trade_id.date = uuid_a[2];
	trade_id.time = uuid_a[3];
	trade_id.level = uuid_a[4];
	trade_id.seq = uuid_a[5];
	trade_id.Direct = uuid_a[6];
	trade_id.overweight = uuid_a[7];
	if( cnt == 9 )
		trade_id.subpolicy = uuid_a[8];

	if( close_flag )
	{
		E15_TreeItem * ti = admin->m_ins_map.PeekItem(0,id);
		if( !ti )
			return;
		if( !ti->user_obj )
			return;

		StrategyPositionById * pos_list = (StrategyPositionById*)ti->user_obj;
		StrategyPositionItem *pos = (StrategyPositionItem *)pos_list->m_hash->Remove3(trade_id.strategy_user,trade_id.day_time,trade_id.trade);

		delete pos;

		if( pos_list->m_hash->Count() == 0 )
		{
			ti->user_obj = 0;
			admin->m_ins_map.Remove(0,id); //该合约没有持仓了


			AppRef *ref = (AppRef * )admin->m_app_list->Head(0);
			while( ref )
			{
				ref->ue->UnSubscribeDepth(id);
				ref = (AppRef * )ref->Next();
			}

			delete pos_list; //删除该合约
		}
		//通知所有
		return ;
	}

	E15_TreeItem * ti = admin->m_ins_map.GetItem(0,id);

	StrategyPositionById * pos_list = (StrategyPositionById*)ti->user_obj;
	if( !ti->user_obj )
	{
		ti->user_obj = new StrategyPositionById;
		pos_list = (StrategyPositionById*)ti->user_obj;

		pos_list->price = m_price.price.GetPrice(id);
		pos_list->price->ref->Ref(m_price_ref);

		admin->m_ins_list->PutTail( pos_list );

		AppRef *ref = (AppRef * )admin->m_app_list->Head(0);
		while( ref )
		{
			ref->ue->SubscribeDepth(id,pos_list->price);
			ref = (AppRef * )ref->Next();
		}
		//
	}
	//开仓信息

	StrategyPositionItem *pos = (StrategyPositionItem *)pos_list->m_hash->Lookup3(trade_id.strategy_user,trade_id.day_time,trade_id.trade);
	if( pos )
	{
		pos->volume = vt->BaseS("v");
		pos->price = vt->Int64S("o");
		return ;
	}
	pos = new StrategyPositionItem;
	pos->uuid = trade_id;
	pos->dir = vt->BaseS("dir");
	pos->volume = vt->BaseS("v");
	pos->price = vt->Int64S("o");
	pos->ins = pos_list->price;

	do
	{
		E15_Value *resid_v = vt->ValueS("resid");
		if( !resid_v )
			break;
		long *resid_a = resid_v->GetLongArray(&cnt);
		if( cnt != 2 )
			break;

		pos->resid.h = resid_a[0];
		pos->resid.l = resid_a[1];

	}while(0);


	FormatTradeUUID2V(&trade_id,&pos->uuid_fmt);

	pos_list->m_hash->SetAt3(pos,trade_id.strategy_user,trade_id.day_time,trade_id.trade);

	E15_Debug::Printf(0, "%s 开仓 %s ",admin->login_name.c_str(), id);
	pos->uuid_fmt.Print();

	admin->m_pos_list->PutTail( pos );

}

void TradeAdminServer::ForwardPosRemove(E15_Id * id,E15_ServiceCmd * cmd,E15_String * data)
{
	const char * ins = data->c_str();
	const char * data_ptr = 0;
	int data_len = Decode_InstrumentPreData(data->c_str(),data->Length(),&ins,&data_ptr);

	E15_Value v;
	E15_Value *vt = &v;
	E15_Value *uuid;
	v.Json_decode( data_ptr, data_len);

	uuid = vt->ValueS("uuid");
	if( !uuid )
		return ;

	unsigned long cnt;
	long *uuid_a = uuid->GetLongArray(&cnt);
	if( cnt < 8 )
		return ;

	int task_len = data->Length() - data_len + sizeof(TradeTaskRequest2);
	data->Resize(task_len, 0 );

	TradeTaskRequest2 * req = (TradeTaskRequest2*)data->tail(sizeof(TradeTaskRequest2)) ;
	req->uuid.subpolicy = 0;
	
	req->uuid.src = uuid_a[0]; //一定是测试来的id
	req->uuid.strategy = uuid_a[1];
	req->uuid.date = uuid_a[2];
	req->uuid.time = uuid_a[3];
	req->uuid.level = uuid_a[4];
	req->uuid.seq = uuid_a[5];
	req->uuid.Direct = uuid_a[6];
	req->uuid.overweight = uuid_a[7];
	if( cnt == 9 )
		req->uuid.subpolicy = uuid_a[8];

	Request(id,cmd,data->c_str(),data->Length());
}

void TradeAdminServer::BuildAcountPositionCache(StrategyAdminItem * admin)
{
	if( admin->type != RemoteType_User )
		return ;

	admin->trade_pos_cache.Reset();
	if( admin->m_account_pos->Count() == 0 )
		return ;

	if( admin->m_account_pos->Count() > 0 )
	{
		admin->m_account_pos->each((int (*)(E15_Object *, void *)) do_account_pos_json, &admin->trade_pos_cache);
	}
}

void TradeAdminServer::doClearTradePosition(StrategyAdminItem * admin)
{
	StrategyPositionItem * pos = (StrategyPositionItem *)admin->m_pos_list->Head(0);
	if( !pos )
		return ;

	E15_String json;
	cmd.cmd = Trade_Msg_StrategeForceClose2;
	cmd.status = 0;
	cmd.receiver.h = 0;
	cmd.receiver.l = 0;

	while( pos )
	{
		json.Reset();
		TradeTaskRequest2 * req = (TradeTaskRequest2 *)SerializeWithInstrumentID(&json,pos->ins->ref->ins_id,sizeof(TradeTaskRequest2));
		
		req->uuid = pos->uuid;

		req->version = 2;
		req->order_price = 0;
		req->strategy_price = pos->ins->price_notify;
		req->stop_price = pos->ins->price_notify;
		req->magnification = admin->m_magnification;

		Request(&admin->station_id,&cmd,json.c_str(),json.Length() );

		pos = (StrategyPositionItem *)pos->Next();
	}
}
