#ifndef __Tick_Store_H
#define __Tick_Store_H

#include "E15_dispatch.h"
#include "E15_server.h"

#include "E15_zip.h"
#include "E15_value.h"

#include "dia_base.h"

#include "instrument_mgr.h"
#include "task.h"
#include "zip_store_api.h"

#include "store_engine.h"

class DepthLoader;

extern int Max_Load_Threads ;
extern int Load_Threads_Mask ;
class E15_BrokerCtrl;

class TickStore
{
public:
	TickStore(E15_Dispatch * handler);
	virtual ~TickStore();

    int ReloadDB(const char * db_path);
    int LoadDepth(InstrumentTask *task);
    int QueryDominant(DominantQueryParams * params);
public:
    E15_InstrumentCache * m_cache;
private:

	E15_Dispatch 	** m_dispatch;
	DepthLoader ** 	m_loader; //行情数据加载处理器	//4线程同时加载
    E15_Queue * 	m_task;

    int zip_method;
    E15_Zip 			m_zip;

    E15_Dispatch * depth_handler;

    E15_BrokerCtrl * time_ctrl;
};

#endif
