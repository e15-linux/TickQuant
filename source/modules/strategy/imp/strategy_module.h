#ifndef __Strategy_Module_H
#define __Strategy_Module_H

#include "E15_strategy_module.h"

class StrategyHandler;
class E15_StrategyPythonSupport;

class E15_StrategyEngine;
class E15_Dispatch;
class E15_Value ;

class E15_TradeLimit;
class StrategyDB_Info;

class E15_StrategyModuleHelper : public E15_StrategyModule
{
public:
	E15_StrategyModuleHelper();
	virtual ~E15_StrategyModuleHelper();

	virtual void Init(int thread_cnt,unsigned int strategy_id , const char * plugin_path );

	virtual DiaTypeMap * TypeInfo();
	virtual void MapDia(DiaTypeMap * json);
	virtual void InitInstrument(E15_StrategyBundle * bundle);

	virtual void Start(int BacktestMode = 0);
	virtual void Stop(E15_StrategyPluginObj *);

	virtual E15_StrategyPluginObj * CreatePlugin(StrategyPluginCreateInfo * create_info);

	virtual void doCmd( E15_String * cmd) ;

	virtual void doTick(E15_StrategyBundle ** bundle,int bundle_cnt,const E15_QIF_DepthData * tick); //最新实时行情，方便本地接柜台用
	virtual void doTick(E15_StrategyBundle ** bundle,int bundle_cnt,const MarketDepthFull * tick,int history_flag = 0) ;
	virtual void doTick(E15_StrategyBundle ** bundle,int bundle_cnt,const DiaDataTrigerDepthInfo * tick,int history_flag = 0) ;
	virtual void doTick(E15_StrategyBundle ** bundle,int bundle_cnt,E15_String *& depth,int history_flag) ; //depth内容为标准的传输tick格式(Id[32Byte]+ MarketDepthData2)
	virtual void doZipTick(E15_StrategyBundle ** bundle,int bundle_cnt,E15_String *& depth,int history_flag = 1) ;

	virtual void doDiaGroup(E15_StrategyBundle ** bundle,int bundle_cnt,DiaTypeMap * src_type,E15_String *& dia,int history_flag);
	virtual void doDia(E15_StrategyBundle ** bundle,int bundle_cnt,const E15_QIF_DepthData * tick,DiaItem *& dia,int history_flag);
	virtual void doDia(E15_StrategyBundle ** bundle,int bundle_cnt,const MarketDepthFull * tick,DiaItem *& dia,int history_flag);
	
	virtual void doObjDelete(void * obj, void (*del_func)(void *));

	virtual void doTradingDayChange(unsigned int trading_day);

	virtual void OnInsRemove(E15_StrategyBundle * bundle);
	virtual void OnDominantChange(E15_StrategyBundle * bundle);
	virtual int IsNeed(E15_StrategyBundle ** bundle,int bundle_cnt);
	virtual void Enable(E15_StrategyBundle ** bundle,int bundle_cnt,int flag);
	
public:
	int m_handler_cnt;
	E15_Dispatch   		**m_dispatch;
	StrategyHandler 	**m_handler;

private:

	unsigned long 	strategy_id ;
	E15_StrategyEngine * m_engine;
	unsigned int m_trade_date;
	int running;

	InstrumentTradeInfoByUser user_empty;
	
	E15_QIF_RateParams rate;
	E15_QIF_Margin     margin;
	E15_QIF_Charge     charge;
	// memset(&margin,0,sizeof(margin));
	// memset(&charge,0,sizeof(charge));
	// rate.margin = &margin;
	// rate.charge = &charge;	

};

#endif
