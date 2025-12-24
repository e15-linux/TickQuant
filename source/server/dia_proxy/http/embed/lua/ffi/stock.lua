if E15_stock_ffi_defined  then
	return
end

E15_stock_ffi_defined = true;

ffi = require "ffi"

ffi.cdef [[

#pragma pack(1)
typedef struct
{
	union
	{
		struct
		{
			union
			{
				unsigned int seq;
				unsigned int time;//hhmmss
			};
			unsigned int day;
		};
		unsigned long long uuid;
	};
} E15_StockDataUUID;

typedef struct DiaDataBase
{
	union
	{
		struct
		{
			unsigned int  _seq; //序列号,以交易日分割，每日清0
			unsigned int  _date; //日期 YYYYMMDD,action day日期,实际交易发生日期
		};
		unsigned long long uuid;
		E15_StockDataUUID  suid;
	};

	int           	_state; //0初始，1，修改中，2：完整，不再更改,-1,废弃
	int	      	_type;		//tag的类型
	__int64       _value;	//默认情况都有这几个数据
	__int64       _pv_total;
	__int64	      _volume_total;
	__int64       _pv_tick;
	unsigned int  _volume_tick;
	unsigned int  OpenInterest;//持仓量
	unsigned int  _trade_date;//交易日期
	unsigned int	_time; //对应数据最新的行情时间（相对于交易发生日期的时间）
}DiaDataBase;

typedef struct DiaTagBase
{
	//两个ID，一个关联位置，一个唯一标识，做到只更改，不用删除,避免数据存储等问题
	union
	{
		struct
		{
			unsigned int  _seq; //序列号,以交易日分割，每日清0
			unsigned int  _date; //日期 YYYYMMDD,action day日期,实际交易发生日期
		};
		unsigned long long uuid;
		E15_StockDataUUID  suid;
	};
	short	     _state;	//状态，用来控制是否最终状态，0为正式状态，>0为中间状态，-1,废弃
	short	     _type;		//tag的类型<0,=0,>0
	int	     	_param;	//其他参数，暂时未用，保留,0
	union
	{
			__int64      _value;
			__int64      _value_arr[10];	
	};
	int			_value_cnt; //默认只有1个值，最多可有10个值，用来绘制区间的图
}DiaTagBase;

typedef struct DiaMarkInfo
{
	int mode;//0 删除，1:添加，2,修改
	unsigned int dia_type; //主图类型
	E15_StockDataUUID mark_uuid; //标记的唯一id
	E15_StockDataUUID dia_seq; //对应主图元素
}DiaMarkInfo;

typedef struct DiaKline
{
	struct
	{
		__int64 price;
		union
		{
			struct
			{
				unsigned int  date; //日期 YYYYMMDD,action day日期,实际交易发生日期
				unsigned int  time; //序列号,以交易日分割，每日清0
			};
			unsigned long long uuid;
			E15_StockDataUUID  suid;
		};
		unsigned int seq; //对应的tick数据seq
	}open_item,close_item,max_item,min_item;
/*	//缠论的K线合并
	struct
	{
		__int64 price_max;
		__int64 price_min;
	}twist;*/

	__int64 diff;
	__int64 dea;
	__int64 bar;
	__int64 ema12;
	__int64 ema26;

	union
	{
		__int64 kinetic;	//动能
		double money_flow;
	};
	union
	{
		unsigned int time; //持续得时间
		unsigned int tick; //tick发生次数
	};
	long long	ATR;
	unsigned int av_tick;//平均每tick的交易量
}DiaKline;

typedef struct DiaAvgTriangle
{
	struct
	{
		struct
		{
			union
			{
				struct
				{
					unsigned int  seq; //序列号,以交易日分割，每日清0
					unsigned int  date; //日期 YYYYMMDD,action day日期,实际交易发生日期
				};
				long long uuid;
			};
		};
		__int64 price_max;
		__int64 price_min;
		__int64 avg; //对应均线的值
		__int64 dea; //对应macd
	}left,middle,right;

	long long middle_left;	//left 距离middle的距离
	long long middle_right; //right 距离middle的距离
	long long height;
	long long top;
	long long bottom;
	long long height_left;
	long long height_right;

	long long kline_max;	//最大振幅
	long long kline_avg;//平均振幅
}DiaAvgTriangle;

typedef struct E15_Kline
{
    DiaDataBase base;
    DiaKline kline;
}E15_Kline;

typedef struct E15_KavgTri
{
    DiaTagBase tag;
    DiaAvgTriangle tri;
}E15_KavgTri;

#pragma pack()

]]
