ffi.cdef [[

typedef struct LuaKline
{
	long long top;			//最高价
	long long bottom;		//最低价
	long long body_top;
	long long body_bottom;
	long long body_height;
	long long ref_price;
	int red_green; // > 0 read,==0 white, <0 green
}LuaKline;

typedef struct StrategyRefKline
{
	DiaKline kline;
	long long pbx4;
	long long pbx6;

	long long pbx_46_max;
	long long pbx_46_min;

	long long pbx24;
	long long pbx_diff;
	long long body_top;
	long long body_bottom;
	long long body_height;
	int red_green; // > 0 read,==0 white, <0 green
	unsigned int day;
	unsigned int seq;
	long long height;
}StrategyRefKline;

typedef struct BearC
{
	int type;
	int ref_enable;
	long long ref_price;

	E15_QueueItem * left;
	E15_QueueItem * middle;
	E15_QueueItem * right;
	int index;
	long long force_stop;
	int k_dir;
}BearC;

typedef struct StrategyPosition
{
	int dir;

	strategy_trade_api_data *trade; //交易 api data

	long long raw_price; 	//最原始的开仓价格
	long long stop_price;	//动态止损/止盈价
	long long open_price;	//实际开仓价

	long long top_profit;	//最高盈利
	long long profit;		//当前盈利

	long long profit_back;	//利润回撤
	long long profit_back_max;	//利润回撤
	long long top_value;	//策略最高点价位

	long long top_k_value;

	long long raw_stop;			//原始止损
	int top_right;				//高点后第K线数量
	int total_index; 			//开仓后经过的K线数量

	long long pbx46_top;
	long long pbx46_max_open;

	int pbx64_break_index;
	
}StrategyPosition;

typedef struct StrategyLevelData
{
	int index;				//数据级别
	unsigned int seq;		//
	DiaType * dia_type;		//数据类型，用于开仓图形标记
	long long dia_uuid;		//当前K线的id

	StrategyPosition *trade_buy;	 //多仓，多空不干扰
	StrategyPosition *trade_sell;    //空仓，多空不干扰

	int pbx_red_index;   	//k_up_avg_index;		//pbx 多头形态持续时间
	int pbx_green_index ;	//k_down_avg_index;	//pbx 空头形态持续时间

	int pbx_red_lost;
	int pbx_green_lost;

	int pbx_red_disable;
	int pbx_green_disable;

	E15_Queue * latest_k_24;//最新的24根K线

	long long k_ATR;	// ATR
	long long k_close_pre;

	//参考点
	BearC    up_c;
	BearC    down_c;
	E15_QueueItem * current_k;
	E15_QueueItem * pre_k;
	E15_QueueItem * pre_k2;

	long long ll_temp;
	long long bi_up;
	long long bi_down;

	int k_dir;
}StrategyLevelData;

]]

t_IC_KlineItem_size = ffi.sizeof("StrategyRefKline")

t_StrategyPosition_ptr = ffi.typeof("StrategyPosition*")