#include "E15_server.h"
#include "quote_server_data.h"

QuoteSubscriberUser::QuoteSubscriberUser()
{
	all_flag = 0;
	map = new E15_Strmap;
}

QuoteSubscriberUser::~QuoteSubscriberUser()
{
	delete map;
}


E15_Strmap * map;	//订阅者网络id 的 Hash表;
//其他数据也在这里存储
InstrumentQuoteInfo::InstrumentQuoteInfo()
{
	map = new E15_Intmap;
	m_speed_cache = new E15_Queue(0,0);
	a = 0;
	b = 0;
	diff = 0;
	speed = 0;
	store_obj = 0;
	store_obj_bak = 0;
}

InstrumentQuoteInfo::~InstrumentQuoteInfo()
{
	delete map;
	delete m_speed_cache;
}

void Del_InstrumentQuoteInfo(void *obj)
{
	delete (InstrumentQuoteInfo*)obj;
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
	depth = new E15_String ;
}

DepthEvt::~DepthEvt()
{
	delete depth;
}

int onclose_each_subscribe(const char * ins_id, unsigned long ukey,void * info,E15_InstrumentCache * cache)
{
	E15_QIF_Instrument * ins = cache->PeekInstrument(ins_id);
	if( !ins )
		return 0;
	if( !ins->quote_obj )
		return 0;

	ins->quote_obj->map->Remove2( ((E15_ServerInfo *)info)->id.h,((E15_ServerInfo *)info)->id.l);
	return 0;
}
