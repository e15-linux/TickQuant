#ifndef __Plugin_Lua_H
#define __Plugin_Lua_H

#include "E15_strategy.h"
#include "strategy_script.h"
#include "strategy_api.h"

#include "E15_script_glue.h"

typedef struct Data_Msg
{
	DiaItem * di;
	const MarketDepthFull * depth;
	const DepthMinBlockData * min_block;
	union 
	{
		/* data */
		int history_flag;
		int enable_flag;
		int flag;
		int status;
	};
}Data_Msg;


typedef struct Init_Msg
{
	DiaTypeMap * dia_driver;
	E15_StrategyTradeItem * first_pos;
	int level_cnt;
}Init_Msg;

typedef struct Trade_Msg
{
	E15_TradeUser * user;
	const TradeTaskStatus * pos;
	const TradeUUID2 * uuid;
	const E15_Id * id;
	long long price;
	int Trade_Volume;
	unsigned int tradingDay;
}Trade_Msg;

typedef struct Exchange_Msg
{
	E15_TradeUser * user;
	ExchangeTimeStamp * sync_time;
}Exchange_Msg;


typedef struct Strategy_Msg
{
	StrategyScriptApi * api;
	E15_StrategyBundle * bundle;
	union
	{
		StrategyRuntimeData * run_data;
		StrategyLevelData	 ** level;
	};
	Init_Msg     init;
	Data_Msg	 data;
	Trade_Msg    trade;
	Exchange_Msg exchange;
	const E15_String * s;
	E15_String  * stack;
}Strategy_Msg;


typedef struct strategy_thread_data
{
	E15_script_glue * glue; //每线程1个
	E15_strategy_run_data *data;
	E15_Queue * resource;
	E15_Dispatch *dp;

	Strategy_Msg msg;
	E15_script_thd_data * script_thread_data ;
	E15_String StackInfo;
}strategy_thread_data;

class E15_Strategy_API StrategyScriptPlugin : public E15_StrategyPlugin
{
public:
	StrategyScriptPlugin(E15_StrategyPluginInitInfo * info);
	virtual ~StrategyScriptPlugin();
public :
	virtual const char * Name(); //策略名
	virtual const char * Description(); //策略描述
	virtual E15_Value * LevelInfo(DiaTypeMap * dia_driver); //级别描述，n = "x分钟"

	//初始化订阅数据类型，如果使用默认配置类型，则不做任何操作，返回0即可,否则，将需要的类型添加到map中
	//该函数所有线程逐一执行
	virtual void OnInit(int thd_index,DiaTypeMap * map,const char * conf_str ,int thread_cnt);
	virtual void OnThreadInit(int thd_index, E15_Dispatch * dp);
	virtual void OnThreadStop(int thd_index);

	//传递json命令给策略
	//该函数所有线程逐一执行
	virtual int OnCmd(int thd_index,E15_String * cmd );

	//E15_QIF_Instrument * info,对应的user_obj 可以由插件来关联自己的数据
	//合约初始化()
	//返回0表示不需要该合约，返回1表示需要处理该合约
	//attach中存放用户对应的数据
	virtual int OnInit(int thd_index,E15_StrategyBundle * bundle,E15_StrategyTradeItem * first_pos,DiaTypeMap * dia_driver); //在这里加载策略持仓和行情数据
	virtual int OnReInit(int thd_index,E15_StrategyBundle * bundle,E15_StrategyTradeItem * first_pos,DiaTypeMap * dia_driver);
	virtual void DeInit(int thd_index,E15_StrategyBundle * bundle);

	//行情数据驱动
	virtual void OnDepth(int thd_index,E15_StrategyBundle * bundle,const MarketDepthFull * depth,int history_flag = 0);
	virtual void OnDepth(int thread_index,E15_StrategyBundle * bundle,const E15_DepthMinBlock * min_block,int history_flag = 0);
	virtual void OnDia(int thd_index,E15_StrategyBundle * bundle,const MarketDepthFull * depth,DiaItem * tag,int history_flag = 0);

	virtual void OnLoginOk(int thd_index,E15_TradeUser * user,unsigned int trading_day);
	virtual void OnUserReady(int thd_index,E15_TradeUser * user,unsigned int trading_day);
	
	virtual void OnOpenQuotation(int thd_index ,E15_TradeUser * user,ExchangeTimeStamp * sync_time);
	//收盘信号
	//该函数所有线程逐一执行
	virtual void OnCloseQuotation(int thd_index ,E15_TradeUser * user,ExchangeTimeStamp * sync_time);
	//交易所时间信息
	//该函数所有线程逐一执行
	virtual void OnExchangeTime(int thd_index ,E15_TradeUser * user,ExchangeTimeStamp * sync_time );//交易所时间同步,diff是本地时间与交易所时间差,ms
	//同步定时器
	//该函数所有线程逐一执行
	virtual void OnSyncTimer(int thd_index ,E15_TradeUser * user,ExchangeTimeStamp * sync_time);
	//高速交易驱动
	//该函数所有线程逐一执行
	virtual void OnHighSpeedDriver(int thd_index ,E15_TradeUser * user,ExchangeTimeStamp * sync_time);

	virtual void OnOpenFailed(int thd_index,E15_TradeUser * user,E15_StrategyBundle * bundle,const TradeUUID2 * uuid,const E15_Id * id);
	//由交易系统回调(成交回报)
	virtual void OnOpenTrade(int thd_index,E15_TradeUser * user,E15_StrategyBundle * bundle,long long price,int Trade_Volume,const TradeTaskStatus * position,const TradeUUID2 * uuid,const E15_Id * id);
	//当开平仓结束后，系统自动释放任务
	virtual void OnCloseTrade(int thd_index,E15_TradeUser * user,E15_StrategyBundle * bundle,long long price,int Trade_Volume,const TradeTaskStatus * position,const TradeUUID2 * uuid,const E15_Id * id);

	virtual void OnOpenFinish(int thd_index,E15_TradeUser * user,E15_StrategyBundle * bundle,const TradeTaskStatus * position,const TradeUUID2 * uuid,const E15_Id * id);
	//当开平仓结束后，系统自动释放任务
	virtual void OnTaskFinish(int thd_index,E15_TradeUser * user,E15_StrategyBundle * bundle,const TradeTaskStatus * position,const TradeUUID2 * uuid,const E15_Id * id);

	virtual void OnCancel(int thread_index,E15_TradeUser * user,E15_StrategyBundle * bundle,const TradeUUID2 * uuid,const E15_Id * id);

	virtual int OnPositionChange(int thread_index,E15_TradeUser * user,E15_StrategyBundle * bundle);

	virtual void SetThread(int thd_index,E15_StrategyBundle * bundle);
	virtual void OnInsRemove(int thd_index,E15_StrategyBundle * bundle);
	virtual int OnDominantChange(int thd_index,E15_StrategyBundle * bundle);
	virtual int Enable(int thd_index,E15_StrategyBundle * bundle,int flag);

	virtual void OnInstrumentStatus(int thread_index,E15_StrategyBundle * bundle,int status);

private:
	void doLevelInfo(int thd_id,DiaTypeMap * dia_driver,E15_Value * v); //级别描述，n = "x分钟"
	E15_String temp_str;

	E15_String main_dir;
	E15_script_glue_api * glue_api;

	struct
	{
		E15_stratgy_info init;
		E15_String fn_main_s;
		E15_String fn_info_s;

		strategy_thread_data * thd_data;
		const char * fn_main;
		const char * fn_info;		
	}script;

	struct
	{
		int thread_cnt;
		unsigned int TradingDay;
		E15_String name;
		E15_String desc;
		E15_Value levels;//级别	
	}strategy;

	long long call_strategy(int thd_index,int msg_index,int msg_ext,void * ptr,long long ret_def = 0);

	int depth_block_first;
	StrategyScriptApi api;
};

#endif
