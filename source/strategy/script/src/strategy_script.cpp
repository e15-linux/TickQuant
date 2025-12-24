#include <stdlib.h>
#include <string.h>

#include "strategy_script.h"
#include "strategy_api.h"

extern E15_TradeUserApi g_user_trade_api;

E15_strategy_run_data * Create_E15_strategy_run_data()
{
    E15_strategy_run_data * ret = new E15_strategy_run_data;

    ret->api.db = 0;
    ret->api.strategy = &g_Strategy_Api_obj;
    ret->api.user = &g_user_trade_api;
    
    ret->cache = new E15_strategy_cache;
    ret->cache->s1 = new E15_String;
    ret->cache->s2 = new E15_String;

    ret->cache->v1 = new E15_Value;
    ret->cache->v2 = new E15_Value;

    ret->cache->sa1 = new E15_StringArray;
    ret->cache->sa2 = new E15_StringArray;

    ret->resource = new E15_Queue(0,0);
    ret->is_exit = 0;
    ret->log = 0;
    return ret;
}

void Delete_E15_strategy_run_data(E15_strategy_run_data * api )
{
    delete api->cache->s1;
    delete api->cache->s2;
    delete api->cache->sa1;
    delete api->cache->sa2;
    delete api->cache->v1;
    delete api->cache->v2;
    delete api->cache;
    delete api->resource;

    delete api;
}

void Reset_E15_strategy_run_data(E15_strategy_run_data * api )
{
    api->cache->s1->Reset();
    api->cache->s2->Reset();
    api->cache->sa1->Reset();
    api->cache->sa2->Reset();
    api->cache->v1->Reset();
    api->cache->v2->Reset();
    api->resource->Reset();

}