#ifndef __Data_Store_H
#define __Data_Store_H

#include "E15_dispatch.h"
#include "E15_thread.h"
#include "E15_tree.h"
#include "E15_queue.h"

#include "store_engine.h"


class Data_StoreParams : public E15_QueueItem
{
public:
	E15_QIF_Instrument * ins;
	E15_String * buffer;
	DiaType * data;
	int mode;
	int flag ; //是否已经写过的标志
public:
	Data_StoreParams();
	virtual ~Data_StoreParams();
};

class Data_StoreCache;

class Data_StoreHandler : public E15_DispatchHandler
{
public:
	Data_StoreHandler();
	virtual ~Data_StoreHandler();

	virtual long OnMessage(E15_Msg * msg) ;

	E15_DepthStore 	** m_depth; //加载历史数据用
	E15_DiaStore 	** m_dia; //加载历史数据用

	void InitStore( const char * ini_file,int save_dia,int thread_cnt = 1);
	void doFlush();
private:

	int m_dia_cnt ;
	E15_StoreEngine m_engine;
	E15_DiaStore * m_store; //用于存储dia
};

#endif
