#include "kline_load_req.h"

KlineLoaderCache::KlineLoaderCache()
{
	data = new E15_Queue(0,0);
	ret = 0;
}

KlineLoaderCache::~KlineLoaderCache()
{
	delete data;
	ret = 0;
}

KlineLoaderParam::KlineLoaderParam()
{
	owner = 0;
	ins = 0;
	uuid.uuid = 0;
	day_finish = 0;
	cache_ok = new E15_Queue(0,0);
	cache_free = new E15_Queue(0,0);
	min_cache = 0;

	//加入2个缓冲
	current = new KlineLoaderCache;
	cache_free->PutTail(current);
	current = new KlineLoaderCache;
	cache_free->PutTail(current);
	current = 0;
	is_loading = 0;
}

KlineLoaderParam::~KlineLoaderParam()
{
	delete min_cache;
	delete cache_free;
	delete cache_ok;
}

