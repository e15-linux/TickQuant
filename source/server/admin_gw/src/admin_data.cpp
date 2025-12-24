#include <string.h>
#include "E15_debug.h"
#include "admin_data.h"
#include "price_info.h"
#include "position.h"

#include "E15_service.h"

AppItem::AppItem()
{
	is_subscribe_pos = 0;
	id.l = 0;
	user = 0;		//当前选中的用户
	strategy = 0;	//当前选中的策略服务器
	is_web = 0;

	ref_by_account = new AppRef(this);
	ref_by_trade = new AppRef(this);
	ref_by_strategy = new AppRef(this);
	ref_dia = new AppRef(this);
	memset(&dbreq,0,sizeof(dbreq));
	
}

AppItem::~AppItem()
{
	delete ref_by_account;
	delete ref_by_trade;
	delete ref_by_strategy;
	delete ref_dia;
}

void AppItem::UnSubscribeDepth(const char * id )
{
	E15_TreeItem * ti  = m_ins.PeekItem(0, id);
	if( !ti )
		return;
	InstrumentPriceRef *ref = (InstrumentPriceRef * )ti->user_obj;
	m_ins.Remove(0, id);

	if( !ref )
		return;

	ref->UnRef();

	delete ref;
}

void AppItem::SubscribeDepth(const char * id,InstrumentQuoteInfo * price )
{
	E15_TreeItem * ti = m_ins.GetItem(0, id);
	InstrumentPriceRef * ref;
	if( !ti->user_obj )
	{
		ti->user_obj = new InstrumentPriceRef;
		((InstrumentPriceRef * )ti->user_obj)->ins = price->ref->ins;
	}

	ref = (InstrumentPriceRef * )ti->user_obj;
	ref->Ref(0);
}


void AppItem::UnSubscribeTradeDepth(UserAdminItem * t)
{
	PositionItem * pos = (PositionItem *)t->m_account_pos->Head(0);
	while( pos )
	{
		UnSubscribeDepth(pos->price->ref->ins_id);
		pos = (PositionItem *)pos->Next();
	}
}

void AppItem::SubscribeTradeDepth(UserAdminItem * t)
{
	PositionItem * pos = (PositionItem *)t->m_account_pos->Head(0);
	while( pos )
	{
		SubscribeDepth(pos->price->ref->ins_id,pos->price);
		pos = (PositionItem *)pos->Next();
	}
}

SubscribeAccountItem::SubscribeAccountItem()
{
	ue = 0;
}

SubscribeAccountItem::~SubscribeAccountItem()
{

}


TradeAdminItem::TradeAdminItem()
{
	m_users = new E15_Queue(0,0);
}

TradeAdminItem::~TradeAdminItem()
{
	delete m_users;
}

UserAdminItem * TradeAdminItem::FindUser(E15_Id * id)
{
	return (UserAdminItem *)m_hash.Lookup2(id->h,id->l);
}

void TradeAdminItem::LoadUser(E15_Value * user,E15_Tree * tree)
{
	if( !user )
		return ;
	//用户列表，{\"n\":\"%s\",\"m\":%lu,\"mag\":%lu,\"h\":%u,\"l\":%u,\"ok\":%d}
	const char * name = user->BytesS("n",0);
	if( !name )
		return ;

	long long magnification = user->BaseS("mag");
	if( !magnification )
		return ;

	UserAdminItem * item = 0;
	E15_TreeItem * ti = tree->PeekItem(AdminItem_Type_User, name);
	do
	{
		if(!ti )
			break;
		if( ti->user_obj )
		{
			item = (UserAdminItem *)ti->user_obj;
			break;
		}
		tree->Remove(AdminItem_Type_User, name);
		ti = 0;
	}while(0);

	user->SetSS("station",info->bus->name);
	unsigned int h = user->BaseS("h");
	unsigned int l = user->BaseS("l");

	if( !item )
	{
		item = new UserAdminItem(this);
		ti = tree->GetItem(AdminItem_Type_User, name);
		ti->user_obj = item;
	}
	m_users->PutTail(item);
	m_hash.SetAt2(item, h,l);
	item->user_id.h = h;
	item->user_id.l = l;
	item->trade_server = this;

	item->login_name.Strcpy(name);
	item->m_init_money = user->BaseS("m");
	item->m_magnification = magnification;

	item->status = user->BaseS("ok");
	item->station_id.id = station_id.id;
}

void TradeAdminItem::LoadUser(E15_String * data,E15_Tree * tree)
{
	//用户列表，[{\"n\":\"%s\",\"m\":%lu,\"mag\":%lu,\"h\":%u,\"l\":%u,\"ok\":%d}]
	int i;
	E15_Key * key;
	E15_Value * t;
	E15_Value json;
	json.Json_decode(data->c_str(), data->Length() );

	int cnt = json.Count();

	json.Print();

	for( i=0; i< cnt; i++)
	{
		t = json.At(i,&key);
		LoadUser(t,tree);
	}
}

void TradeAdminItem::OnOffline()
{
	UserAdminItem * item = (UserAdminItem * )m_users->Head(0);
	while( item )
	{
		item->status = 0; //标志为离线
		item = (UserAdminItem * )item->Next();
	}

	m_hash.RemoveAll();
}

StrategyAdminItem::StrategyAdminItem()
{
	m_account_pos = new E15_Queue(0,0);
	m_app_list = new E15_Queue(0,0);
	m_pos_list = new E15_Queue(0,0);
	m_ins_list = new E15_Queue(0,0);

	force_notify = 0;

	remove_flag = 0;

	strategy_info = 0;
	m_magnification = 10000;
	m_strategy_id = 0;
}

StrategyAdminItem::~StrategyAdminItem()
{
	delete m_app_list;
	delete m_pos_list;
	delete m_ins_list;

	delete strategy_info ;
	delete m_account_pos;

}

UserAdminItem::UserAdminItem(TradeAdminItem * trade)
{
	type = RemoteType_User;
	trade_server = trade;
	strategy_set = Create_E15_TradeLimit();
	m_base_money = 0;	//权益金基础
	m_frozen = 0; 		//冻结
	m_profit = 0;		//平仓盈亏
	m_charge = 0;		//手续费

	status  = 0;		//柜台连接状态
}

UserAdminItem::~UserAdminItem()
{
	delete strategy_set;
}




