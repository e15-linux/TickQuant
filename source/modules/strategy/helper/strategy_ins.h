#ifndef __Strategy_Ins_H
#define __Strategy_Ins_H

#include "E15_value.h"
#include "instrument_mgr.h"

#include "E15_strategy.h"

class E15_StrategyCallback
{
public:
	E15_StrategyCallback(){si = 0;};
	~E15_StrategyCallback(){};

public:
	InstrumentStrategyInfo * si;
};

class InstrumentStrategyInfo //每个合约的信息
{
public:
	InstrumentStrategyInfo(E15_QIF_Instrument * ins);
	virtual ~InstrumentStrategyInfo();

	E15_StrategyCallback scb;
	E15_StrategyBundle * bundle;
	E15_StrategyBundle * app_bundle; //上层应用的bundle;

	short init_ok;	//初始化完成标记

	E15_Queue * pos_list; //本合约的所有持仓信息
	int is_need;

	unsigned int check_day;
	int is_disable;

	E15_QIF_Instrument * depth_ins;//存储行情专用
	long long total_profit;
};


#endif
