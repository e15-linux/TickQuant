from ffi_helper import ffi

ffi.cdef("""
         
typedef struct StrategyPosition
{
	int dir;

	E15_strategy_trade_item *trade; //交易 api data

	long long raw_price; 	//最原始的开仓价格
	long long stop_price;	//动态止损/止盈价
	long long open_price;	//实际开仓价

	long long top_profit;	//最高盈利
	long long profit;		//当前盈利
	long long stop_profit;	//动态止损/止盈价

	long long profit_back;	//利润回撤
	long long profit_back_max;	//利润回撤
	long long top_value;	//策略最高点价位

	long long raw_stop;			//原始止损	
}StrategyPosition;

typedef struct StrategyRuntimeData
{
	unsigned int seq;		//
	DiaType * dia_type;		//数据类型，用于开仓图形标记
	long long dia_uuid;		//当前K线的id

	struct
	{
		E15_strategy_trade * data;
		StrategyPosition   **buy;	 //多仓，多空不干扰,数组代表可以开多份仓StrategyPosition   *[trade_max_cnt]
		StrategyPosition   **sell;    //空仓，多空不干扰	StrategyPosition   *[trade_max_cnt]
		int dir;				//当前仓位方向
		int closing_wait;
		int closing_wait2;
		int closing_force;
		int trade_vol;
		int close_tick;
        int can_trade;
	}trade;

    struct
	{
		unsigned int pre_day;
		unsigned int current_day;
			
		int data_index;
		double **data;
		double percentiles_dict[4];// percentile_90,percentile_80,percentile_20,10
		double percentiles_dict1[4];// percentile_90,percentile_80,percentile_20,10
		int percentiles_dict_ok;
		int check_close_index;
		long long top_value; //开仓信号发生后，没有成交，反向价格极值
    }strategy_cache;
    
	struct
	{
		// 因子源数据
		unsigned int pre_day;
		unsigned int current_day;
		double **data;
		int data_index;
        long long pre_price;
        long long pre_iTurnover;
	}factor_cache;

	int can_trade;
}StrategyRuntimeData;
""")

t_StrategyPosition_size = ffi.sizeof("StrategyPosition")
t_StrategyPosition_ptr = ffi.typeof("StrategyPosition*")
