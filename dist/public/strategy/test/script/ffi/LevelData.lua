ffi = require "ffi"
trade_max_cnt = 2

ffi.cdef [[

typedef struct PBX_Data
{
	long long pbx4;
	long long pbx6;
	long long pbx24;
	long long grey_up;
	long long grey_down;
	int direct;
}PBX_Data;

typedef struct StrategyRefKline
{
	E15_StockDataUUID id;
	long long top;
	long long bottom;
	PBX_Data pbx;
	unsigned long long offset;
}StrategyRefKline;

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

typedef struct StrategyKlineRange
{
	int cnt;
	int dir;
	long long top;
	long long bottom;
	long long height;

	E15_Queue * list;//在参考范围内波动的k线
	E15_QueueItem * head;
	E15_QueueItem * tail;
	long long deep;
}StrategyKlineRange;

typedef struct StrategyLevelData
{
	int index;				//数据级别
	unsigned int seq;		//
	DiaType * dia_type;		//数据类型，用于开仓图形标记
	union
	{
		E15_StockDataUUID k_id;
		long long dia_uuid;		//当前K线的id
	};
	
	struct
	{
		E15_strategy_trade * data;
		StrategyPosition   **buy;	 //多仓，多空不干扰,数组代表可以开多份仓StrategyPosition   *[trade_max_cnt]
		StrategyPosition   **sell;    //空仓，多空不干扰	StrategyPosition   *[trade_max_cnt]
		int dir;				//当前仓位方向
	}trade;
	
	long long k_ATR;
	unsigned long long k_cnt_total;

	StrategyKlineRange * ref1;
	StrategyKlineRange * ref2;

	struct
	{
		//当前方向的高点
		long long top;
		long long bottom;
		PBX_Data pbx;
	}top_kline,current_k;

	struct
	{
		//阶段高/低点
		long long top;
		long long bottom;
		short status; //0:未出现，1：已出现，但不能作为参考，2：可作为参考
	}top_step;

	//方便在K线上作标记
	struct
	{
		int change ;
		DiaMarkInfo info;
		E15_Value * data;
		struct
		{
			E15_Value * hide;
			E15_Value * msg_v;
			E15_String * msg_s;
			E15_Value * color;
			E15_Value * x;
			E15_Value * y;
		}p1,p2,p3;
	}mark;
}StrategyLevelData;

]]

t_StrategyPosition_size = ffi.sizeof("StrategyPosition")
t_StrategyPosition_ptr = ffi.typeof("StrategyPosition*")

t_KlineItem_size = ffi.sizeof("StrategyRefKline")

t_KRange_size = ffi.sizeof("StrategyKlineRange")
t_KRange_ptr =  ffi.typeof("StrategyKlineRange*")

k_range_size = 5
