from ffi_helper import ffi

trade_max_cnt = 3

ffi.cdef("""
       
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

typedef struct StrategyLevelData
{
	int index;				//数据级别
	unsigned int seq;		//
	DiaType * dia_type;		//数据类型，用于开仓图形标记
	long long dia_uuid;		//当前K线的id

	struct
	{
		E15_strategy_trade * data;
		StrategyPosition   **buy;	 //多仓，多空不干扰,数组代表可以开多份仓 StrategyPosition   *[trade_max_cnt]
		StrategyPosition   **sell;    //空仓，多空不干扰	StrategyPosition   *[trade_max_cnt]
		int dir;				//当前仓位方向
	}trade;

    long long k_cnt; //为了保证60均线有效，需要保证收到的k线超过
    long long k_avg60;
	unsigned int tradingDay;
	int k_avg_ok;
    int dir; //趋势方向

    //买卖深度
	int buy_cnt;
    int sell_cnt;
    
    int step; //0：未开始,1,达到初始位置条件，2、靠近60均线，3、触碰均线，4、回到2的位置。-1、位置2仓位止损 ,-2、位置3仓位止损
}StrategyLevelData;
""")

t_StrategyPosition_size = ffi.sizeof("StrategyPosition")
t_StrategyPosition_ptr = ffi.typeof("StrategyPosition*")
