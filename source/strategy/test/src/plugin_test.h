#ifndef __Plugin_Test_H
#define __Plugin_Test_H

#include "E15_strategy.h"

class TestInsItem;

class E15_Strategy_API StrategyTestPlugin : public E15_StrategyPlugin
{
public:
	StrategyTestPlugin();
	virtual ~StrategyTestPlugin();
public :
	virtual const char * Name(); //策略名
	virtual const char * Description(); //策略描述
	virtual E15_Value * LevelInfo(DiaTypeMap * dia_driver); //级别描述，n = "x分钟"

	//初始化订阅数据类型，如果使用默认配置类型，则不做任何操作，返回0即可,否则，将需要的类型添加到map中
	virtual void OnInit(int thd_index ,DiaTypeMap * map,const char * conf_str,int thread_cnt );
	//传递json命令给策略
	virtual int OnCmd(int thd_index ,E15_String * cmd );

	//E15_QIF_Instrument * info,对应的user_obj 可以由插件来关联自己的数据
	//合约初始化()
	//返回0表示不需要该合约，返回1表示需要处理该合约
	//attach中存放用户对应的数据
	virtual int OnInit(int thread_index,E15_StrategyBundle * bundle,E15_StrategyTradeItem * first_pos,DiaTypeMap * dia_driver); //在这里加载策略持仓和行情数据
	virtual int OnReInit(int thread_index,E15_StrategyBundle * bundle,E15_StrategyTradeItem * first_pos,DiaTypeMap * dia_driver); //在这里加载策略持仓和行情数据

	virtual void DeInit(int thread_index,E15_StrategyBundle * bundle);

	//行情数据驱动
	virtual void OnDepth(int thread_index,E15_StrategyBundle * bundle,const MarketDepthFull * depth,int history_flag = 0);
	virtual void OnDia(int thread_index,E15_StrategyBundle * bundle,const MarketDepthFull * depth,DiaItem * tag,int history_flag = 0);

	virtual void OnLoginOk(E15_TradeUser * user,unsigned int trading_day);
	virtual void OnOpenFailed(int thread_index,E15_TradeUser * user,E15_StrategyBundle * bundle,const TradeUUID2 * uuid,const E15_Id * id);
	//由交易系统回调(成交回报)
	virtual void OnOpenTrade(int thread_index,E15_TradeUser * user,E15_StrategyBundle * bundle,long long price,int Trade_Volume,const TradeTaskStatus * position,const TradeUUID2 * uuid,const E15_Id * id);
	//当开平仓结束后，系统自动释放任务
	virtual void OnCloseTrade(int thread_index,E15_TradeUser * user,E15_StrategyBundle * bundle,long long price,int Trade_Volume,const TradeTaskStatus * position,const TradeUUID2 * uuid,const E15_Id * id);

	virtual void OnOpenFinish(int thread_index,E15_TradeUser * user,E15_StrategyBundle * bundle,const TradeTaskStatus * position,const TradeUUID2 * uuid,const E15_Id * id);
	//当开平仓结束后，系统自动释放任务
	virtual void OnTaskFinish(int thread_index,E15_TradeUser * user,E15_StrategyBundle * bundle,const TradeTaskStatus * position,const TradeUUID2 * uuid,const E15_Id * id);

	virtual void OnInsRemove(int thread_index,E15_StrategyBundle * bundle);
	virtual int OnDominantChange(int thread_index,E15_StrategyBundle * bundle);
	virtual int Enable(int thread_index,E15_StrategyBundle * bundle,int flag);

private:
	E15_Value * levels;
	unsigned int day;
	unsigned int TradingDay;

	E15_Id req_id[2];
	TradeUUID2 uuid[2];
	E15_StrategySignal trade_sig[2];
	int last_open[2];
	unsigned long long kindex[2];

};

#endif
