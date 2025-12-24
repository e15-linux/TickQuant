#ifndef __Strategy_Api_H
#define __Strategy_Api_H

#include "E15_strategy.h"

typedef struct E15_strategy_trade_item
{
    E15_Id		  *id;
	TradeUUID2	  *uuid; //
	E15_StrategySignal	  *sig;

}E15_strategy_trade_item;

typedef struct E15_strategy_trade_buffer
{
    E15_Id		  id;
    TradeUUID2	  uuid; //
    E15_StrategySignal	  sig;
}E15_strategy_trade_buffer;

typedef struct E15_strategy_trade
{
	E15_strategy_trade_item **buy;
	E15_strategy_trade_item **sell;
    int cnt;
    struct
    {
        E15_strategy_trade_buffer *buy;
        E15_strategy_trade_buffer *sell;
    }buffer;
}E15_strategy_trade;

typedef struct DepthMinBlockData
{
	DepthMinBlockInfo *info;
	const DepthMinBlockItems * items;
    MarketDepthFull  depth;
}DepthMinBlockData;

typedef struct Strategy_Api
{
    void (*OpenTask)(E15_StrategyBundle * bundle,E15_strategy_trade_item * trade,DiaType * dt ,E15_StrategyTradeItem * pos );
    int  (*CloseTask)(E15_StrategyBundle * bundle,E15_strategy_trade_item * trade,DiaType * dt ,E15_StrategyTradeItem * pos ); //返回1，立即清理pos,返回0，继续保留，等待后续的任务结束信号
    unsigned int (*Close)(E15_StrategyBundle * bundle,E15_Id * open_id,const TradeUUID2 * uuid,long long order_price,int volume,int mode,E15_StrategyTradeItem * pos );
    void  (*CancelOpen)(E15_StrategyBundle * bundle,E15_Id * open_id,const TradeUUID2*uuid,E15_StrategyTradeItem * pos );
    void (*CancelClose)(E15_StrategyBundle * bundle,E15_Id * open_id,const TradeUUID2 * uuid,E15_StrategyTradeItem * pos ) ;
    void (*ChangeOpenPrice)(E15_StrategyBundle * bundle,E15_Id * open_id,const TradeUUID2 * uuid,long long order_price,E15_StrategyTradeItem * pos ) ;
    void (*ChangeClosePrice)(E15_StrategyBundle * bundle,E15_Id * open_id,const TradeUUID2 * uuid,long long order_price,E15_StrategyTradeItem * pos) ;
    int (*IsDisableOpen)(E15_StrategyBundle * bundle,int Direct, int level,unsigned int overweight);
    const char * (*GetIdentify)(E15_StrategyBundle * bundle);
    void (*Open2)(E15_StrategyBundle * bundle,long long order_price,int direct,int volume); 	//对价开仓，不关心任务，无关联平仓，
    void (*Close2)(E15_StrategyBundle * bundle,long long order_price,int direct,int volume);	//对价平仓，不关心任务
    void (*Notify)(E15_StrategyBundle * bundle,const char  * json,long json_len); 	//插件向admin发送一些配置信息
	void (*MarkInfo)(E15_StrategyBundle * bundle,DiaMarkInfo * info,const char  * json,long json_len);	//显示标记，可以是文字或者线、园、组合图形等
	void (*MarkInfoS)(E15_StrategyBundle * bundle,DiaMarkInfo * info,E15_String * json);
	void (*MarkInfoV)(E15_StrategyBundle * bundle,DiaMarkInfo * info,E15_Value * json); //mode:0删除，1新增，2：修改,record，是否需要记录

    TradeUUID2  * (*AllocTradeUUID2)();
    void (*FreeTradeUUID2)(TradeUUID2  * uuid);

    E15_StrategySignal * (*AllocStrategySignal)();
    void (*FreeStrategySignal)(E15_StrategySignal  * sig);

    DiaItem * (*Dup_Dia)(DiaItem * src);
    void (*Free_Dia)(DiaItem * di);
    E15_strategy_trade * (*AllocTradeApiData)(int trade_cnt);
    void (*FreeTradeApiData)(E15_strategy_trade * data);
    int (*TypeCount)(DiaTypeMap * map,unsigned int parent);
    DiaType * (*PeekType)(DiaTypeMap * map,unsigned int index,unsigned parent);

    MarketDepthFull * (*DepthAt)(DepthMinBlockData *min_block,int offset);

    TradeTimeType (*CheckTimeStatus)(E15_StrategyBundle * bundle,const MarketDepthBase2 *base);

    MarketDepthFull * (*CacheDepth)(E15_StrategyBundle * bundle,MarketDepthFull * depth ,int max_cache);
    MarketDepthFull * (*DepthCacheAt)(E15_StrategyBundle * bundle,int index);

}Strategy_Api;


typedef struct E15_TradeUserApi 
{
	//对于套利，单独给个标志
	void (*OpenTask)(E15_TradeUser* user,E15_QIF_Instrument * ins,const TradeUUID2 * uuid,long long order_price,int direct,int volume,int mode) ;
	void (*CloseTask)(E15_TradeUser* user,E15_QIF_Instrument * ins,const TradeUUID2 * uuid,long long order_price ,int vol ,int trade_mode ) ; //整个任务平仓
	void (*RemoveTask)(E15_TradeUser* user,E15_QIF_Instrument * ins,const TradeUUID2 * uuid); //强制移除已经无效的任务(被第三方平仓后仓位不存在等情况)

	//更改挂单价格(撤单，重挂)
	void (*ChangeOpenPrice)(E15_TradeUser* user,E15_QIF_Instrument * ins,const TradeUUID2 * uuid,long long order_price) ;
	//所有未平仓的部分都需要重新挂单(先撤，再挂)
	void (*ChangeClosePrice)(E15_TradeUser* user,E15_QIF_Instrument * ins,const TradeUUID2 * uuid,long long order_price) ;

	//撤销开仓单
	void (*CancelOpen)(E15_TradeUser* user,E15_QIF_Instrument * ins,const TradeUUID2 * uuid) ;
	//撤销所有平仓挂单
	void (*CancelClose)(E15_TradeUser* user,E15_QIF_Instrument * ins,const TradeUUID2 * uuid);

	void (*ClearTask)(E15_TradeUser* user) ; //所有任务
	void (*ClearPos)(E15_TradeUser* user);	//所有持仓

	void (*ReqSyncTimer)(E15_TradeUser* user,int ExchangeId,long ms );
	void (*ReqHighSpeedDriver)(E15_TradeUser* user,int ExchangeId,int working );

	//与策略无关，纯粹的账户开平仓
	void (*Open)(E15_TradeUser* user, const char * ins,long long order_price,int direct,int volume,int mode);
	void (*Close)(E15_TradeUser* user,const char * ins,long long order_price,int direct,int volume,int mode);
         
	//查询显示类API接口
	void (*PrintRate)(E15_TradeUser* user,const char * id );
	void (*SetInitMoney)(E15_TradeUser* user,double m);
	void (*CancelOrder)(E15_TradeUser* user,const char * ins,E15_String * sys_order_id); //撤单
	const InstrumentTradeInfoByUser * (*GetInstrumentInfo)(E15_TradeUser* user,const char * ins);
	//银期转帐
	void (*Bank2Future)(E15_TradeUser* user,long money);
	void (*Future2Bank)(E15_TradeUser* user,long money) ;
}E15_TradeUserApi;

class StrategyCacheDepth : public E15_QueueItem
{
public:
	MarketDepthFull depth;
	MarketDepthBase2 base;
	MarketDepthFix	 fix;
public:
	StrategyCacheDepth()
	{
		depth.base = &base;
		depth.fix = &fix;
		depth.bid_ask_cnt = 0;
		depth.bid_ask = 0;
	}
	~StrategyCacheDepth()
	{
		delete[] depth.bid_ask;
	}
};

typedef struct StrategyLevelData StrategyLevelData;
typedef struct StrategyRuntimeData  StrategyRuntimeData;

class StrategyInsCacheData : public E15_Object
{
public:
	union
	{
		StrategyRuntimeData * run_data;
		StrategyLevelData	 ** level;
	};
	E15_Queue * depth_cache;
	StrategyCacheDepth * depth_ret;
public:
	MarketDepthFull * CacheDepth(const MarketDepthFull * depth,int max_cache)
	{
		if( !depth_cache )
			depth_cache = new E15_Queue(0,0);

		StrategyCacheDepth * dc = new StrategyCacheDepth;
		dc->base = *depth->base;
		dc->fix = *depth->fix;
		if( depth->bid_ask_cnt > 0 )
		{
			dc->depth.bid_ask_cnt = depth->bid_ask_cnt;
			dc->depth.bid_ask = new MarketBidAsk[depth->bid_ask_cnt];

			memcpy(dc->depth.bid_ask,depth->bid_ask,sizeof(MarketBidAsk) *depth->bid_ask_cnt );
		}
		depth_cache->PutTail(dc);
		if( depth_cache->Count() <= max_cache )
			return 0;
		delete depth_ret;
		depth_ret = (StrategyCacheDepth *)depth_cache->RemoveHead(0);
		return &depth_ret->depth;
	}
	MarketDepthFull * CacheAt(int index)
	{
		if( depth_cache->Count() < (index + 1) )
			return 0;

		StrategyCacheDepth * dc = (StrategyCacheDepth *)depth_cache->At(index,0);
		if( !dc )
			return 0;
		return &dc->depth;
	}
public:
	StrategyInsCacheData()
	{
		level = 0;
		depth_cache = 0;
		depth_ret = 0;
	}
	~StrategyInsCacheData()
	{
		delete depth_ret;
		delete depth_cache;
		level = 0;
	}
};

typedef struct StrategyScriptApi
{
	unsigned long strategy_id;
    Strategy_Api * strategy;
    E15_TradeUserApi * user;
    void * db;

}StrategyScriptApi;

extern Strategy_Api g_Strategy_Api_obj;
extern E15_TradeUserApi g_user_trade_api;
extern StrategyScriptApi g_StrategyScriptApi;
#endif