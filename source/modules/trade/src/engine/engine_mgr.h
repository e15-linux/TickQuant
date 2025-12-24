#ifndef __Engine_Mgr_H
#define __Engine_Mgr_H

#include "E15_pool.h"
#include "E15_map.h"

#include "broker_engine.h"

#include "engine_item.h"
class ModuleShare;

class E15_BrokerEngineMgr : public E15_QueueItem
{
public:
	E15_BrokerEngineMgr();
	virtual ~E15_BrokerEngineMgr();

public:
	E15_BrokerEngineItem * PeekEngine(E15_Id * id);
	E15_BrokerEngineItem * PeekEngine(const char * api);
	E15_BrokerEngineItem * GetEngine(ModuleShare*m,TimeStampGroup * tg,const char * key,const char * api,const char * trade_so,const char * quote_so,const char * auth = 0);

	void each(int (*)(E15_BrokerEngineItem * engine,void *),void * );
private:
	E15_Pool * m_engines;
	E15_Strmap * m_hash;

};

struct init_ins_params
{
	ModuleShare * m;
	E15_BrokerEngineItem * engine;
	long cnt;
};


#endif
