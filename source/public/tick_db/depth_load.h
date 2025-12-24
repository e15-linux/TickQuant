#ifndef __Depth_Loader_H
#define __Depth_Loader_H

#include "E15_zip.h"
#include "E15_dispatch.h"
#include "store_engine.h"
#include "stock_history.h"
#include "depth_load_req.h"

class DepthLoader : public E15_DispatchHandler
{
public:
	DepthLoader(E15_Dispatch * dispatch,fDepthLoaderReport f,void * obj);
	virtual ~DepthLoader();

	virtual long OnMessage(E15_Msg * msg) ;
	E15_DepthStore * m_store;
	E15_StoreEngine m_engine;

public:
	int InitDB(const char * db_conf,int unzip_flag = 0);
private:
	E15_Dispatch * m_dispatch;
	E15_Zip * m_zip;
	E15_String db_conf;
	struct
	{
		fDepthLoaderReport f;
		void * obj;
	}callback;	
};

#endif