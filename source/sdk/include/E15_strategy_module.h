#ifndef __E15_Strategy_Module_H
#define __E15_Strategy_Module_H

#include "E15_queue.h"
#include "E15_strategy.h"
#include "dia_base.h"

class E15_Strategy_API E15_StrategyPluginObj : public E15_QueueItem
{
public:
	virtual long long ListPos( int (*OnPos)(E15_StrategyTradeItem * pos,void * cbdata),void * cbdata, const char * id_filter = 0) = 0;

	virtual void ClosePos(const char * id_filter) = 0;
	virtual void ClosePos(E15_StrategyBundle * bundle,E15_Id * rid,TradeUUID2 *uuid) = 0;

	virtual void ReOrder(E15_StrategyBundle * bundle,E15_Id * rid,TradeUUID2 *uuid) = 0;

	virtual void ReOrderByType(int type ,const char * filter) = 0;

	E15_StrategyPlugin * plugin;

	//交易回调(通过这里操作，避免)
	virtual void OnLoginOk(E15_TradeUser * user,unsigned int trading_day) = 0;
	virtual void OnUserReady(E15_TradeUser * user,unsigned int trading_day) = 0; //查询完成，可以交易了
	virtual void OnOpenQuotation(E15_TradeUser * user,ExchangeTimeStamp * sync_time) = 0;
	//收盘信号
	virtual void OnCloseQuotation(E15_TradeUser * user,ExchangeTimeStamp * sync_time) = 0;
	//交易所时间信息
	virtual void OnExchangeTime(E15_TradeUser * user,ExchangeTimeStamp * sync_time ) = 0;//交易所时间同步,diff是本地时间与交易所时间差,ms
	//同步定时器
	virtual void OnSyncTimer(E15_TradeUser * user,ExchangeTimeStamp * sync_time) = 0;
	//高速交易驱动
	virtual void OnHighSpeedDriver(E15_TradeUser * user,ExchangeTimeStamp * sync_time) = 0;

	virtual void OnOpenFailed(E15_TradeUser * user,E15_StrategyBundle * ins,TradeTaskCallback *cb) = 0;
	//由交易系统回调(成交回报)
	virtual void OnOpenTrade(E15_TradeUser * user,E15_StrategyBundle * ins,TradePosition * position,long long price,int Trade_Volume,TradeTaskCallback *cb) = 0;
	//当开平仓结束后，系统自动释放任务
	virtual void OnCloseTrade(E15_TradeUser * user,E15_StrategyBundle * ins,TradePosition * position,long long price,int Trade_Volume,TradeTaskCallback *cb) = 0;

	virtual void OnOpenFinish(E15_TradeUser * user,E15_StrategyBundle * ins,TradeTaskCallback *cb) = 0;
	//当开平仓结束后，系统自动释放任务
	virtual void OnTaskFinish(E15_TradeUser * user,E15_StrategyBundle * ins,TradeTaskCallback *cb) = 0;

	virtual void OnCancel(E15_TradeUser * user,E15_StrategyBundle * ins,TradeTaskCallback *cb) = 0;

	virtual void OnProductStatus(ProductBaseInfo * info,int status,unsigned int day,unsigned int hhmiss ) = 0;
	virtual void OnInstrumentStatus(E15_StrategyBundle * ins,int status,unsigned int day,unsigned int ms ) = 0;

	virtual void DisableOpen(int disable = 1) = 0;
	virtual long long ResetPos( const char * id_filter = 0) = 0;

	virtual int CtrlStrategy(E15_Value * v) = 0; //策略级别控制
	virtual int CtrlProductIns(E15_Value * v) = 0;  //合约/品种级别控制
	virtual void GetCtrlInfo(E15_Value * s) = 0;
	virtual void ClearOldData() = 0;
};

typedef struct StrategyPluginCreateInfo
{
	void (*NotifyJson)(const char * json,int len);
	struct E15_script_glue_api * (*script_glue_by_suffix)(const char * suffix);
	void * (*CreateDB)(const void * app_data,int thd_index);
	void (*ReleaseDB)(void * db_data,const void * app_data,int thd_index);

	E15_StrategyTriger * triger;
	E15_Value *strategy_info;

}StrategyPluginCreateInfo;

class E15_Strategy_API E15_StrategyModule
{
public:
	E15_StrategyModule(){};
	virtual ~E15_StrategyModule(){};

	virtual void Init(int thread_cnt,unsigned int strategy_id, const char * plugin_path) = 0;
	virtual DiaTypeMap * TypeInfo() = 0;
	virtual void MapDia(DiaTypeMap * map) = 0;
	virtual void InitInstrument(E15_StrategyBundle * bundle ) = 0; //返回值来确定是否需要该合约

	virtual void Start(int BacktestMode = 0) = 0;
	virtual void Stop(E15_StrategyPluginObj * plugin = 0) = 0;

	virtual void doCmd(E15_String * cmd) = 0;

	virtual void doTradingDayChange(unsigned int trading_day) = 0;

	virtual void doTick(E15_StrategyBundle ** bundle,int bundle_cnt,const E15_QIF_DepthData * tick) = 0;
	virtual void doTick(E15_StrategyBundle ** bundle,int bundle_cnt,const MarketDepthFull * tick,int history_flag = 0) = 0;
	virtual void doTick(E15_StrategyBundle ** bundle,int bundle_cnt,const DiaDataTrigerDepthInfo * tick,int history_flag = 0) = 0;
	virtual void doTick(E15_StrategyBundle ** bundle,int bundle_cnt,E15_String *& depth,int history_flag) = 0; //depth内容为标准的传输tick格式(Id[32Byte]+ MarketDepthData)
	virtual void doZipTick(E15_StrategyBundle ** bundle,int bundle_cnt,E15_String *& depth,int history_flag = 1) = 0;
	
	virtual void doDiaGroup(E15_StrategyBundle ** bundle,int bundle_cnt,DiaTypeMap * src_type,E15_String *& dia,int history_flag) = 0;
	virtual void doDia(E15_StrategyBundle ** bundle,int bundle_cnt,const E15_QIF_DepthData * tick,DiaItem *& dia,int history_flag) = 0;
	virtual void doDia(E15_StrategyBundle ** bundle,int bundle_cnt,const MarketDepthFull * tick,DiaItem *& dia,int history_flag) = 0;

	virtual void doObjDelete(void * obj, void (*del_func)(void *)) = 0; //上层应用的数据，为了安全，交给Module来删除，避免多线程问题

	virtual E15_StrategyPluginObj * CreatePlugin(StrategyPluginCreateInfo * info) = 0;

	virtual void OnInsRemove(E15_StrategyBundle * bundle) = 0;	//合约过期
	virtual void OnDominantChange(E15_StrategyBundle * bundle) = 0;

	virtual int IsNeed(E15_StrategyBundle ** bundle,int bundle_cnt) = 0;

	virtual void Enable(E15_StrategyBundle ** bundle,int bundle_cnt,int flag) = 0;
};

extern "C"
{
	E15_Strategy_API E15_StrategyBundle * Create_E15_StrategyBundle(E15_StrategyPluginObj * obj,E15_QIF_Instrument * ins);
	E15_Strategy_API E15_StrategyModule * Create_E15_StrategyModule();
};

#endif
