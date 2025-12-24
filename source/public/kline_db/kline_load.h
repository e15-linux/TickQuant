#ifndef __Kline_Loader_H
#define __Kline_Loader_H

#include "E15_zip.h"
#include "E15_dispatch.h"
#include "store_engine.h"
#include "stock_history.h"
#include "kline_load_req.h"

class KlineLoader : public E15_DispatchHandler
{
public:
	KlineLoader(E15_Dispatch * dispatch,fKlineLoaderReport f,void * obj,const char * db_conf);
	virtual ~KlineLoader();

	virtual long OnMessage(E15_Msg * msg) ;
	E15_DiaStore * m_store;
	
private:
	void InitDB(const char * db_conf);


	E15_StoreEngine m_engine;
	E15_Dispatch * m_dispatch;

	E15_Zip m_zip;

	struct
	{
		fKlineLoaderReport f;
		void * obj;
	}callback;
	
	
};

#endif