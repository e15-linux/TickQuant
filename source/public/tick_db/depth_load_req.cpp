#include "depth_load_req.h"
#include "zip_store_api.h"

DepthLoaderCache::DepthLoaderCache()
{
	data = new E15_Queue(0,0);
	ret = 0;
}

DepthLoaderCache::~DepthLoaderCache()
{
	delete data;
	ret = 0;
}

DepthLoaderParam::DepthLoaderParam()
{
	owner = 0;
	ins = 0;
	uuid.uuid = 0;
	day_finish = 0;
	cache_ok = new E15_Queue(0,0);
	cache_free = new E15_Queue(0,0);

	//加入2个缓冲
	current = new DepthLoaderCache;
	cache_free->PutTail(current);
	current = new DepthLoaderCache;
	cache_free->PutTail(current);
	current = 0;
	is_loading = 0;
	tradingDay = 0;
	iVolume = 0;
}

DepthLoaderParam::~DepthLoaderParam()
{
	delete cache_free;
	delete cache_ok;
}

