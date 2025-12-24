#include <string.h>

#include "user_data.h"
#include "engine_item.h"
#include "trade_instrument.h"

#include "E15_trade.h"
#include "user_handler.h"

E15_UserTradeData::E15_UserTradeData()
{
	m_tasks = 0; //所有的开仓任务
	position = 0;		//所有持仓
	m_orders = 0;
	trade_record = 0;
	m_order_hash = 0;
	m_limit = 0;

	m_FrozenMoney = 0;
}

E15_UserTradeData::~E15_UserTradeData()
{
	delete m_orders;

	delete m_tasks;
	delete position;
	delete trade_record;

	delete m_limit;
	delete m_order_hash;
}

void E15_UserTradeData::Init(int quote_only)
{
	if( quote_only )
		return ;

	m_tasks = new E15_Queue(0,0); //所有的开仓任务
	position = new E15_Queue(0,0);		//所有持仓
	m_orders = new E15_Queue(0,0);
	trade_record = Create_E15_TradeRecord();
	m_order_hash = new E15_Strmap();
	m_limit = Create_E15_TradeLimit();

}

void E15_UserTradeData::Clear()
{
	if( m_order_hash )
		m_order_hash->RemoveAll();
	if( m_tasks)
		m_tasks->RemoveAll();
	if( position )
		position->RemoveAll();
	if( m_orders )
		m_orders->RemoveAll();
}


UserHandlerRef::UserHandlerRef()
{
	callback = 0;
	user = 0;
	type = -1;
}

UserHandlerRef::~UserHandlerRef()
{
	if( !callback )
		return ;
	switch(type)
	{
	case 0:
		callback->trade_ref = 0;
		break;
	case 1:
		callback->quote_ref = 0;
		break;
	case 2:
		callback->ins_ref = 0;
		break;
	default:
		break;
	}
}

void Del_InstrumentUserInfo(void * obj )
{
	delete (InstrumentUserInfo*)obj;
}



E15_Object * CreateInstrumentUserDataBundle(void * p)
{
	return new InstrumentUserDataBundle((User_Handler * )p);
}

InstrumentUserInfo::InstrumentUserInfo()
{
	app_ins = 0;
	users = new E15_Pool(CreateInstrumentUserDataBundle,2048);
}

InstrumentUserInfo::~InstrumentUserInfo()
{
	app_ins = 0;
	delete users;
}

InstrumentUserDataBundle::InstrumentUserDataBundle(User_Handler * _h)
{
	h = _h;
	// E15_QIF_RateParams rate;
	// E15_QIF_Margin     margin;
	// E15_QIF_Charge     charge;
	memset(&margin,0,sizeof(margin));
	memset(&charge,0,sizeof(charge));
	rate.margin = &margin;
	rate.charge = &charge;

	info.rate = &rate;
	trade_obj = 0;
	query_tring = 0;
}

InstrumentUserDataBundle::~InstrumentUserDataBundle()
{
	delete trade_obj;
	trade_obj = 0;
}

void InstrumentUserDataBundle::Reset()
{
	delete trade_obj;

	trade_obj = 0;

	h = 0;
	ins = 0;

}

#include "engine_mgr.h"
int do_init_ins(E15_QIF_Instrument * ins,init_ins_params * p)
{
	E15_TreeItem *  ti = p->m->instruments.GetItem(0, ins->nick_id);
	if( ti->user_obj )
		return 0;

	ti->user_obj = ins;
	if( ins->nick_id != ins->info->base->id )
	{
		ti = p->m->instruments.GetItem(0, ins->info->base->id);
		ti->user_obj = ins;
	}

	if( ins->user_obj )
		return 0;
	InstrumentUserInfo * iui = new InstrumentUserInfo;
	ins->SetData(iui, Del_InstrumentUserInfo);
	iui->engine = p->engine;
	//上报给应用层的id为本地映射处理后的id
	iui->app_ins = p->m->triger->OnInstrumentInfo(ins ,ins->depth_data);
	p->cnt++;
	return 0;
}

#include "trade_handler.h"
#include "user_helper.h"
#include "trade_mgr.h"

void ModuleShare::doFollowedOpen(E15_TradeUserHelper * u,E15_QIF_Instrument * ins,int vol ,int direct)
{
	InstrumentUserDataBundle * bundle;
	User_Handler * h = (User_Handler *)users->Head(0);
	while(h )
	{
		do
		{
			if( h->m_user == u )
				break;
			bundle = h->m_user->FindBundle(ins->nick_id);
			if( !bundle )
				break;
			h->m_trade->m_mgr.doUserOpen(bundle,0,direct,vol,2);
		}while(0);

		h = (User_Handler *)h->Next();
	}
}

void ModuleShare::doFollowedClose(E15_TradeUserHelper * u,E15_QIF_Instrument * ins,int vol ,int direct)
{
	InstrumentUserDataBundle * bundle;
	User_Handler * h = (User_Handler *)users->Head(0);
	while(h )
	{
		do
		{
			if( h->m_user == u )
				break;
			bundle = h->m_user->FindBundle(ins->nick_id);
			if( !bundle )
				break;
			h->m_trade->m_mgr.doUserClose(bundle,0,direct,vol,2);
		}while(0);

		h = (User_Handler *)h->Next();
	}
}
