#include "engine_mgr.h"
#include "user_data.h"
#include "E15_trade.h"

struct BrokerEngineItemCreateP
{
	TimeStampGroup * tg;
	const char * api;
	const char * trade_so;
	const char * quote_so;
	const char * version;
};

E15_BrokerEngineItem * Create_E15_BrokerEngineItem(BrokerEngineItemCreateP * p );

E15_BrokerEngineMgr::E15_BrokerEngineMgr()
{
	m_hash = new E15_Strmap;
	m_engines = new E15_Pool( (E15_Object * (*)(void * ))Create_E15_BrokerEngineItem,1024);
}

E15_BrokerEngineMgr::~E15_BrokerEngineMgr()
{
	delete m_engines;
	delete m_hash;
}

E15_BrokerEngineItem * E15_BrokerEngineMgr::PeekEngine(E15_Id * id)
{
	E15_BrokerEngineItem * ret = (E15_BrokerEngineItem *) m_engines->Peek(id);
	return ret;
}

E15_BrokerEngineItem * E15_BrokerEngineMgr::PeekEngine(const char * api)
{
	E15_BrokerEngineItem * ret = (E15_BrokerEngineItem *)m_hash->LookupS(api);
	return ret;
}

int do_init_ins(E15_QIF_Instrument * ins,init_ins_params * obj);

E15_BrokerEngineItem * E15_BrokerEngineMgr::GetEngine(ModuleShare * m,TimeStampGroup * tg,const char * key,const char * api,const char * trade_so,const char * quote_so,const char * version)
{
	E15_BrokerEngineItem * ret = (E15_BrokerEngineItem *)m_hash->LookupS(key);
	if( ret )
		return ret;

	E15_Id rid;
	BrokerEngineItemCreateP p;
	p.tg = tg;
	p.api = api;
	p.trade_so = trade_so;
	p.quote_so = quote_so;
	p.version = version;

	ret = (E15_BrokerEngineItem *) m_engines->Alloc( &p, &rid);
	if( !ret )
		return 0;

	ret->id.id = rid.id;


	init_ins_params init_p;
	init_p.m = m;
	init_p.engine = ret;
	init_p.cnt = 0;
	ret->m_cache->Each((int (*)(E15_QIF_Instrument *,void *))do_init_ins,&init_p);
	if( init_p.cnt  > 0 )
		m->triger->OnInstrumentFinish();
	m_hash->SetAtS(ret,key);
	return ret;
}

void E15_BrokerEngineMgr::each(int (*func)(E15_BrokerEngineItem * ,void *),void * p)
{
	m_engines->each( (int (*)(E15_Object * obj,void * param))func, p);
}


E15_BrokerEngineItem * Create_E15_BrokerEngineItem(BrokerEngineItemCreateP * p)
{
	E15_BrokerEngineItem * ret = new E15_BrokerEngineItem(p->tg,p->api,p->trade_so,p->quote_so,p->version);
	return ret;
}


