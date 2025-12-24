ffi = require "ffi"
require "strategy_ffi"
trade_max_cnt = 2

ffi.cdef [[
typedef struct PositionInfo
{
	int dir;
	long long open_price;	//实际开仓价
	long long stop_price;	//动态止损/止盈价

	long long profit;		//当前盈利
	long long top_profit;	//最高盈利
	
	long long profit_back;	//利润回撤
	long long profit_back_max;	//利润回撤
	long long top_value;	//策略最高点价位

	long long raw_stop;			//原始止损
	long long stop_profit;		//止损价值(用作盈亏比参考)
}PositionInfo;

typedef struct StrategyPosition
{
	E15_strategy_trade_item *trade; //交易 api data
	PositionInfo info; //支持2份仓位
}StrategyPosition;

typedef struct StrategyRuntimeData
{
	struct
	{
		E15_strategy_trade * data;
		StrategyPosition   **buy;	 //多仓，多空不干扰,数组代表可以开多份仓StrategyPosition   *[trade_max_cnt]
		StrategyPosition   **sell;    //空仓，多空不干扰	StrategyPosition   *[trade_max_cnt]
		int dir;				//当前仓位方向
		int trade_vol;
	}trade;

    struct
	{
		unsigned int pre_day;
		unsigned int current_day;
		
		long long iVolume;
		long long nPrice;
		int data_index;
		long long **data; //通过缓存提高效率
		long long amplitude[5]; //5,10,15,30,60 秒的波动幅度
		long long amp_dir[5]; //5,10,15,30,60 秒的波动幅度方向
		long long ma[5]; //动态均值

    }strategy_cache;
}StrategyRuntimeData;

]]

t_StrategyPosition_size = ffi.sizeof("StrategyPosition")
t_StrategyPosition_ptr = ffi.typeof("StrategyPosition*")
