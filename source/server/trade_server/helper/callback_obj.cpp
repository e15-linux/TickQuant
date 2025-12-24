#include "E15_trade.h"
#include "callback_obj.h"


E15_DiaCallback::E15_DiaCallback()
{
	history_flag = 0;
	data = new E15_Queue(0,0);
	old = new E15_Queue(0,0);
	cur = 0;
}

E15_DiaCallback::~E15_DiaCallback()
{
	delete data;
	delete old;
}

void E15_DiaCallback::Clear()
{
	cur = 0;
	data->RemoveAll();
	old->RemoveAll();
}

DiaItem * E15_DiaCallback::GetItem(DiaType * dt,unsigned long long uuid)
{
	do
	{
		if( !cur )
			break;
		if( cur->id.uuid != uuid )
			break;

		if( cur->type->type_index != dt->type_index)
			break;
		if( cur->type->parent_index != dt->parent_index )
			break;
		if( cur->type->param != dt->param )
			break;
		return cur;
	}while(0);

	cur = CreateDiaItem();

	cur->type = dt;

	cur->id.uuid = uuid;

	data->PutTail(cur);
	return cur;
}

DiaItem * E15_DiaCallback::PeekItem(DiaType * dt,unsigned long long uuid)
{
	do
	{
		if( !cur )
			break;
		if( cur->id.uuid != uuid )
			break;
		if( cur->type->type_index != dt->type_index)
			break;
		if( cur->type->parent_index != dt->parent_index )
			break;
		if( cur->type->param != dt->param )
			break;
		return cur;
	}while(0);

	return 0;
}

InstrumentUserInfo::InstrumentUserInfo()
{
	is_need = 0;
	price = 0;
	dia.bundle = 0;
	bundle_cnt = 0;
	m_pos_free = new E15_Queue(0,0);
	for( int i=0; i< 1024; i++ )
	{
		strategy[i] = 0;//Create_E15_StrategyBundle();
		bundle[i] = 0;
	}
}

InstrumentUserInfo::~InstrumentUserInfo()
{
	delete dia.bundle;
	bundle_cnt = 0;
	for( int i=0; i< 1024; i++ )
		delete strategy[i];

	delete m_pos_free;
}

void Delete_InstrumentUserInfo(void * obj)
{
	delete (InstrumentUserInfo*)obj;
}

E15_TradeUserCallback::E15_TradeUserCallback()
{
	selected = 0;
	user = 0;
	strategy_triger = 0;		//策略信号响应,下单/显示
	plugin = 0;

	tasks = new E15_Queue(0,0);
	orders = new E15_Queue(0,0);
	position = new E15_Queue(0,0);

	print_task = new E15_Queue(0,0);
	print_order = new E15_Queue(0,0);

	followed = 0;

	im_day = 0;
	im_ms = 0;
}

E15_TradeUserCallback::~E15_TradeUserCallback()
{
	delete strategy_triger;

	delete print_task;
	delete print_order;

	delete tasks;
	delete orders;
	delete position;

}


StrategyCallbackInfo::StrategyCallbackInfo()
{
	bundle =0 ;
	cb = 0;
}

StrategyCallbackInfo::~StrategyCallbackInfo()
{
	delete bundle;
	delete cb;
}

int InitTradeCallback(E15_TradeUserCallback * cb,InitTradeCallbackParams * p)
{
	if( cb->user->data->info->index > 1023)
		return 0;
	if( !p->ins->user_obj )
		return 0;
	InstrumentUserInfo * iu = p->ins->user_obj;
	if( iu->strategy[cb->user->data->info->index] )
		return 0;

	iu->strategy[cb->user->data->info->index] = new StrategyCallbackInfo;
	iu->strategy[cb->user->data->info->index]->bundle = Create_E15_StrategyBundle(cb->plugin,p->ins);
	iu->strategy[cb->user->data->info->index]->cb = new E15_StrategyCallback;
	iu->strategy[cb->user->data->info->index]->cb->si = iu;

	iu->strategy[cb->user->data->info->index]->bundle->triger = cb->strategy_triger;
	iu->strategy[cb->user->data->info->index]->bundle->log = cb->user->data->log;
	iu->strategy[cb->user->data->info->index]->bundle->trade = cb->user->GetInstrumentInfo(p->ins->nick_id);

	iu->bundle[iu->bundle_cnt] = iu->strategy[cb->user->data->info->index]->bundle;
	iu->bundle_cnt++;

	iu->strategy[cb->user->data->info->index]->bundle->triger_cbdata = iu;
	p->strategy->InitInstrument(iu->strategy[cb->user->data->info->index]->bundle);

	return 0;
}

int InitInsTradeCB(E15_QIF_Instrument * ins,InitTradeCallbackParams * p)
{
	p->ins = ins;
	InitTradeCallback(p->cb,p);
	return 0;
}

InstrumentInitEvt::InstrumentInitEvt()
{
	e = new E15_Event;
	trade_ins = 0;
	ins = 0;
}

InstrumentInitEvt::~InstrumentInitEvt()
{
	delete e;
}

DepthEvt::DepthEvt()
{
	ins = 0;
	depth = 0;
}

DepthEvt::~DepthEvt()
{
	delete depth;
}

TS_PrintItem::TS_PrintItem()
{
	ref = 0;
}

TS_PrintItem::~TS_PrintItem()
{
	if( ref )
		ref->item = 0;
	ref = 0;
}


TS_PrintItemRef::TS_PrintItemRef(TS_PrintItem * it)
{
	item = it;
	it->ref = this;
}

TS_PrintItemRef::~TS_PrintItemRef()
{
	if( item )
		item->ref = 0;
}


TS_OrderItem::TS_OrderItem()
{
}

TS_OrderItem::~TS_OrderItem()
{
}
