
if E15_dia_ffi_defined  then
	return
end

E15_dia_ffi_defined = true;

ffi = require "ffi"
ffi.cdef[[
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

typedef struct DiaMarkInfo
{
	int mode;
	unsigned int dia_type; //主图类型
	E15_StockDataUUID mark_uuid; //标记的唯一id
	E15_StockDataUUID dia_seq; //对应主图元素
}DiaMarkInfo;

//笔的扩展数据，形成笔的3根K线(合并后 ) 的价格数据
typedef struct DiaBi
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
				unsigned long long uuid;
				E15_StockDataUUID  suid;
			};
		};
		__int64 price_max;
		__int64 price_min;		short red_blue;//-1阴线;1阳线,0十字星
	}left,middle,right;

}DiaBi;

//中枢的扩展数据
typedef struct DiaDpo
{

	union
	{
		struct
		{
			unsigned int  seq; //序列号,以交易日分割，每日清0
			unsigned int  date; //日期 YYYYMMDD,action day日期,实际交易发生日期
		};
		unsigned long long uuid;
		E15_StockDataUUID  suid;
	};

	long long    price;
}DiaDpo;//指标数据的趋势和强弱参数
typedef struct DiaTrend
{
	int trend;	//趋势,上升或者下降的序号
	int accelerate;	//加速度
	int gradient; //斜率
	long long top_value;//极值（对于有0轴的数据）
	long long area; //面积
}DiaTrend;

typedef struct DiaTriangle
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
				unsigned long long uuid;
				E15_StockDataUUID  suid;
			};
		};
		int type;//点的特征（-1低点，1高点）
		__int64 price;
		int distance;//距离第一个点的k线数量
	}point[5]; //5个参考点

	struct
	{
		long long price;
		int distance;//距离第一个点的k线数量
	}end[2];

	long long top;
	long long bottom;

}DiaTriangle;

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

]]
