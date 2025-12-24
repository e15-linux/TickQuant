#include "strategy_api.h"

void strategy_api_OpenTask(E15_StrategyBundle * bundle,E15_strategy_trade_item * trade,DiaType * dt ,E15_StrategyTradeItem * pos )
{
    *trade->id = bundle->triger->OpenTask(bundle,trade->uuid,trade->sig,dt,pos);
}

int  strategy_api_CloseTask(E15_StrategyBundle * bundle,E15_strategy_trade_item * trade,DiaType * dt ,E15_StrategyTradeItem * pos ) //返回1，立即清理pos,返回0，继续保留，等待后续的任务结束信号
{
    return bundle->triger->CloseTask(bundle,trade->id,trade->uuid,trade->sig,dt,pos);
}

unsigned int strategy_api_Close(E15_StrategyBundle * bundle,E15_Id * open_id,const TradeUUID2 * uuid,long long order_price,int volume,int mode,E15_StrategyTradeItem * pos ) 
{
    return bundle->triger->Close(bundle,open_id,uuid,order_price,volume,mode,pos);
}

void  strategy_api_CancelOpen(E15_StrategyBundle * bundle,E15_Id * open_id,const TradeUUID2*uuid,E15_StrategyTradeItem * pos ) 
{
    bundle->triger->CancelOpen(bundle,open_id,uuid,pos);
}

void strategy_api_CancelClose(E15_StrategyBundle * bundle,E15_Id * open_id,const TradeUUID2 * uuid,E15_StrategyTradeItem * pos ) 
{
    bundle->triger->CancelClose(bundle,open_id,uuid,pos);
}

void strategy_api_ChangeOpenPrice(E15_StrategyBundle * bundle,E15_Id * open_id,const TradeUUID2 * uuid,long long order_price,E15_StrategyTradeItem * pos ) 
{
    bundle->triger->ChangeOpenPrice(bundle,open_id,uuid,order_price,pos);
}

void strategy_api_ChangeClosePrice(E15_StrategyBundle * bundle,E15_Id * open_id,const TradeUUID2 * uuid,long long order_price,E15_StrategyTradeItem * pos) 
{
    bundle->triger->ChangeClosePrice(bundle,open_id,uuid,order_price,pos);
}

int strategy_api_IsDisableOpen(E15_StrategyBundle * bundle,int Direct, int level,unsigned int overweight)
{
    return bundle->triger->IsDisableOpen(bundle,Direct,overweight);
}

const char * strategy_api_GetIdentify(E15_StrategyBundle * bundle)
{
    return bundle->triger->GetIdentify();
}

void strategy_api_Open2(E15_StrategyBundle * bundle,long long order_price,int direct,int volume) 	//对价开仓，不关心任务，无关联平仓，
{
    bundle->triger->Open(bundle,order_price,direct,volume);
}

void strategy_api_Close2(E15_StrategyBundle * bundle,long long order_price,int direct,int volume)	//对价平仓，不关心任务
{
    bundle->triger->Close(bundle,order_price,direct,volume);
}

void strategy_api_Notify(E15_StrategyBundle * bundle,const char  * json,long json_len) 	//插件向admin发送一些配置信息
{
    bundle->triger->Notify(bundle,json,json_len);
}

void strategy_api_MarkInfo(E15_StrategyBundle * bundle,DiaMarkInfo * info,const char  * json,long json_len)	//显示标记，可以是文字或者线、园、组合图形等
{
    bundle->triger->MarkInfo(bundle,info,json,json_len);
}

void strategy_api_MarkInfoS(E15_StrategyBundle * bundle,DiaMarkInfo * info,E15_String * json)
{
    bundle->triger->MarkInfo(bundle,info,json);
}

void strategy_api_MarkInfoV(E15_StrategyBundle * bundle,DiaMarkInfo * info,E15_Value * json) //mode:0删除，1新增，2：修改,record，是否需要记录
{
    bundle->triger->MarkInfo(bundle,info,json);
}

TradeUUID2  * strategy_api_AllocTradeUUID2()
{
    TradeUUID2 * ret = new TradeUUID2;
    memset(ret,0,sizeof(TradeUUID2));
    return ret;
}

E15_StrategySignal * strategy_api_AllocStrategySignal()
{
    return new E15_StrategySignal;
}

void strategy_api_FreeTradeUUID2(TradeUUID2  * uuid)
{
    delete uuid;
}

void strategy_api_FreeStrategySignal(E15_StrategySignal  * sig)
{
    delete sig;
}

DiaItem * strategy_api_Dup_Dia(DiaItem * src)
{
    return src->Dup();
}

void strategy_api_Free_Dia(DiaItem * di)
{
    delete di;
}

E15_strategy_trade * strategy_api_AllocTradeApiData(int trade_cnt)
{
    if( trade_cnt < 1 )
        trade_cnt = 1;
    E15_strategy_trade * data = new E15_strategy_trade;
    data->buy = new E15_strategy_trade_item*[trade_cnt];
    data->sell = new E15_strategy_trade_item*[trade_cnt];

    data->cnt = trade_cnt;
    data->buffer.buy = new E15_strategy_trade_buffer[trade_cnt];
    data->buffer.sell = new E15_strategy_trade_buffer[trade_cnt];
    

    int i = 0;
    for(i=0;i < trade_cnt; i++ )
    {
        data->buy[i] = new E15_strategy_trade_item;

        data->buy[i]->id = &data->buffer.buy[i].id;
        data->buy[i]->uuid = &data->buffer.buy[i].uuid;
        data->buy[i]->sig = &data->buffer.buy[i].sig;
        memset(data->buy[i]->uuid,0,sizeof(TradeUUID2));

        data->sell[i] = new E15_strategy_trade_item;
        data->sell[i]->id = &data->buffer.sell[i].id;
        data->sell[i]->uuid = &data->buffer.sell[i].uuid;
        data->sell[i]->sig = &data->buffer.sell[i].sig;
        memset(data->sell[i]->uuid,0,sizeof(TradeUUID2));
    }
    return data;
}

void strategy_api_FreeTradeApiData(E15_strategy_trade * data )
{
    int i = 0;
    for( i=0; i< data->cnt; i++ )
    {
        delete data->buy[i];
        delete data->sell[i];
    }
    delete [] data->buy;
    delete [] data->sell;
    delete [] data->buffer.buy;
    delete [] data->buffer.sell;
    delete data;
}

int strategy_api_TypeCount(DiaTypeMap * map,unsigned int parent)
{
    return map->Count(parent);
}

DiaType * strategy_api_PeekType(DiaTypeMap * map,unsigned int index,unsigned parent)
{
    return map->Peek(index,parent);
}

MarketDepthFull * strategy_api_DepthAt(DepthMinBlockData *block,int offset)
{
    if( !block )
        return 0;
    if( !block->info )
        return 0;
    if( offset < 0 )
        return 0;
    if( offset >= block->items->item_cnt )
        return 0;

    block->depth.base = block->items->depth + offset;
    block->depth.bid_ask = 0;
    block->depth.bid_ask_cnt = 0;
    block->depth.fix = &block->info->fix;
    return &block->depth;
}

TradeTimeType strategy_api_CheckTimeStatus(E15_StrategyBundle * bundle,const MarketDepthBase2 *base)
{
    return bundle->CheckTimeStatus(base);
}

MarketDepthFull * strategy_api_CacheDepth(E15_StrategyBundle * bundle,MarketDepthFull * depth ,int max_cache)
{
    StrategyInsCacheData * cache = (StrategyInsCacheData	 *)bundle->data;
    return cache->CacheDepth(depth,max_cache);
}

MarketDepthFull * strategy_api_DepthCacheAt(E15_StrategyBundle * bundle,int index)
{
    StrategyInsCacheData * cache = (StrategyInsCacheData	 *)bundle->data;

    return cache->CacheAt(index);
}

Strategy_Api g_Strategy_Api_obj = 
{
    strategy_api_OpenTask,
    strategy_api_CloseTask,
    strategy_api_Close,
    strategy_api_CancelOpen,
    strategy_api_CancelClose,
    strategy_api_ChangeOpenPrice,
    strategy_api_ChangeClosePrice,
    strategy_api_IsDisableOpen,
    strategy_api_GetIdentify,
    strategy_api_Open2,
    strategy_api_Close2,
    strategy_api_Notify,
    strategy_api_MarkInfo,
    strategy_api_MarkInfoS,
    strategy_api_MarkInfoV,
    strategy_api_AllocTradeUUID2,
    strategy_api_FreeTradeUUID2,
    strategy_api_AllocStrategySignal,
    strategy_api_FreeStrategySignal,
    strategy_api_Dup_Dia,
    strategy_api_Free_Dia,
    strategy_api_AllocTradeApiData,
    strategy_api_FreeTradeApiData,
    strategy_api_TypeCount,
    strategy_api_PeekType,
    strategy_api_DepthAt,
    strategy_api_CheckTimeStatus,
    strategy_api_CacheDepth,
    strategy_api_DepthCacheAt
};


StrategyScriptApi g_StrategyScriptApi = 
{
    0,
    &g_Strategy_Api_obj,
    &g_user_trade_api,
    0
};