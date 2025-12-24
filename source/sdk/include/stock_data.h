#ifndef __Stock_Data_H
#define __Stock_Data_H

#ifndef __int64
#define __int64 long long
#endif

#include "E15_object.h"

//#define Stock_ByteOrder_BigEndians
#define Stock_ByteOrder_LittleEndians  //uuid的定义需要根据字节顺序调整，否则不能直接比较大小（与期望值有差异）

#pragma pack(1)

typedef struct
{
	union
	{
		struct
		{
#ifdef Stock_ByteOrder_LittleEndians
			union
			{
				unsigned int seq;
				unsigned int time;//hhmmss
			};
			unsigned int day;
#else
			unsigned int day;
			union
			{
				unsigned int seq;
				unsigned int time;//hhmmssxxx
			};
#endif
		};
		unsigned long long uuid;
	};
} E15_StockDataUUID;

typedef struct PriceInfo
{
	__int64 	value;
	unsigned int 	volume;
}PriceInfo;

typedef struct MarketBidAsk
{
    __int64  Bid;//10档买,原始价格*10000
    __int64  Ask;//10档卖,原始价格*10000,
    unsigned int  BidVolume;
    unsigned int  AskVolume;
}MarketBidAsk;

//价格必须64bit数据才能保证x10000后不会越界450920000

#ifdef __Stock_Data_Ver1

typedef struct MarketDepthBase
{
#ifdef Stock_ByteOrder_LittleEndians
	union
	{
		struct
		{
			unsigned int nTime; //'行情时间点 时分秒毫秒 如 093001500,表示09:30:01:500
			unsigned int nActionDay; //业务日期YYYYMMDD 8位数字
		};
		unsigned long long uuid;
		E15_StockDataUUID  suid;
	};
	unsigned int nTradeDay;//交易日期,YYYYMMDD 8位数字
#else
	unsigned int nTradeDay;//交易日期,YYYYMMDD 8位数字
	union
	{
		struct
		{
			unsigned int nActionDay; //业务日期YYYYMMDD 8位数字
			unsigned int nTime; //'行情时间点 时分秒毫秒 如 093001500,表示09:30:01:500
		};
		unsigned long long uuid;
		E15_StockDataUUID  suid;
	};
#endif

	unsigned int tick_volume; //相对成交量,方便后续使用
	__int64	     nPrice;//'价格，单位1/10000',即原始价格*10000，避免后续浮点计算
	__int64	     iVolume;  //成交总量
	__int64	     iTurnover;//成交总金额，原始价格*10000，避免后续浮点计算
	MarketBidAsk bid_ask;
	__int64      AveragePrice; //平均价
	unsigned int OpenInterest;		//当前持仓量
	unsigned int price_amplification; //价格放大系数(目前默认为10000)
}MarketDepthBase;

#endif


typedef struct MarketDepthDyn
{//日内每tick不同
	__int64		AveragePrice;	//今日平均价格
	__int64		HighestPrice; 	//最高价
	__int64		LowestPrice; 	//最低价
	__int64		UpperLimitPrice;//涨停板价(对于数字货币是按节计算，日内会改变)
	__int64		LowerLimitPrice; //跌停板价(对于数字货币是按节计算，日内会改变)
}MarketDepthDyn;
//一共120个字节，对于国内期货，每分钟最高120个tick(或者易盛高速行情240个tick)，
//压缩后小于4K,
//可以每分钟存放一个压缩后的行情数据组，降低存储空间要求以及提高访问效率
typedef struct MarketDepthBase2
{
#ifdef Stock_ByteOrder_LittleEndians
	union
	{
		struct
		{
			unsigned int nTime; //'行情时间点 时分秒毫秒 如 093001500,表示09:30:01:500
			unsigned int nActionDay; //业务日期YYYYMMDD 8位数字
		};
		unsigned long long uuid;
		E15_StockDataUUID  suid;
	};
#else
	union
	{
		struct
		{
			unsigned int nActionDay; //业务日期YYYYMMDD 8位数字
			unsigned int nTime; //'行情时间点 时分秒毫秒 如 093001500,表示09:30:01:500
		};
		unsigned long long uuid;
		E15_StockDataUUID  suid;
	};
#endif
	unsigned int nTradeDay;//交易日期,YYYYMMDD 8位数字
	unsigned int tick_volume; //相对成交量,方便后续使用
	__int64	     nPrice;//'价格，单位1/10000',即原始价格*10000，避免后续浮点计算
	__int64	     iVolume;  //成交总量
	__int64	     iTurnover;//成交总金额，原始价格*10000，避免后续浮点计算
	MarketBidAsk bid_ask;
	__int64      AveragePrice; //平均价
	unsigned int OpenInterest;		//当前持仓量
	unsigned int price_amplification; //价格放大系数(目前默认为10000)
	MarketDepthDyn dyn;

}MarketDepthBase2;


typedef struct DepthDelta
{
	long long money;
	long long pos;	//持仓变化
	long long vol;	//成交量变化
	int bid;	//主动买量(按ask成交)
	int ask;	//主动卖量(按bid成交)
	int	turnover;	//换手
	int open_close;		//双开 or 双平 (与pos对应)
	struct
	{
		int bid;
		int ask;
	}cancel; //撤单
}DepthDelta;

typedef enum
{
	E15_InstrumentType_UnKnown = 0,
	E15_InstrumentType_Futures ,//期货
	E15_InstrumentType_Options ,//期货期权
	E15_InstrumentType_Combination ,//组合(套利)
	E15_InstrumentType_Spot ,//即期
	E15_InstrumentType_EFP ,//期转现
	E15_InstrumentType_SpotOption ,//现货期权
	E15_InstrumentType_Stock_A = 100, //A股票
	E15_InstrumentType_customizedCombination = 255,//自定义套利
	E15_InstrumentType_Max
}E15_InstrumentType;

typedef enum
{
	E15_InstrumentMasterFlag_nothing = 0,	//普通合约
	E15_InstrumentMasterFlag_master,		//主力合约
	E15_InstrumentMasterFlag_slave,			//次主力
}E15_InstrumentMasterFlag;

//交易所ID
typedef enum
{
	Exchange_UNKNOWN = -1,
	//国内期货
	FUTURE_CN_CFFEX ,	//中金
	FUTURE_CN_SHFE ,	//上期
	FUTURE_CN_DCE ,	//大连
	FUTURE_CN_CZCE ,	//郑商
	FUTURE_CN_INE ,	//能源
	FUTURE_CN_GFEX ,	//广期

	STOCK_CN_FURURE_Max = 49,
	STOCK_CN_SH = 50,	//上交所
	STOCK_CN_SZ ,	//深交所

	FUTURE_BTC_BITMEX = 100,
	FUTURE_BTC_OKEX ,

	//香港
	FUTURE_HK_	= 1000,
	FUTURE_HK_HKFE,

	//美国
	FUTURE_UN_CME = 2000,	//芝加哥
	FUTURE_UN_CBOT ,
	FUTURE_UN_CBOE ,
	FUTURE_UN_NYMEX ,
	FUTURE_UN_COMEX ,
	FUTURE_UN_ICE ,

	//欧洲
	FUTURE_EU_EUREX = 3000,
	FUTURE_EU_LME,

	FUTURE_SG_SGX = 4000,

	FUTURE_IB_GLOBEX = 5000,
	FUTURE_IB_IPE,
	FUTURE_IB_ECBOT,
	FUTURE_IB_HKFE,
	FUTURE_IB_NYBOT,
	FUTURE_IB_ICEEU,

	//存储用的合集
	Stock_CN_Future = 10000, //国内期货
	Stock_CN_Stock , //国内股票
	Stock_IB_Future, //IB的期货数据
	Stock_YS_Future, //易盛的期货数据


}E15_ExchangeId;

struct E15_QIF_Charge
{
	unsigned int	day; //手续费查询日期(交易日)
	long long fix;			//固定手续费
	long long dyn;			//动态手续费(按比例)
	long long open_dyn;		//开仓手续费
	long long open_fix;		//开仓手续费(固定)
	long long close_dyn;    //平仓手续费(万分比的10000倍)，避免浮点运算
	long long close_fix;    //平仓固定手续费,金额的10000倍，避免浮点运算
	long long close_today_dyn;    //平今手续费(万分比的10000倍)，避免浮点运算
	long long close_today_fix;    //平今固定手续费,金额的10000倍，避免浮点运算
};

typedef struct E15_QIF_Margin
{
	unsigned int	day; //手续费查询日期(交易日)
	long long	LongMarginRatio;	//保证金率
	long long	ShortMarginRatio;
}E15_QIF_Margin;

typedef struct E15_QIF_RateParams
{
	E15_QIF_Margin * margin;
	E15_QIF_Charge * charge;
}E15_QIF_RateParams;

//某些套利期权的合约ID比较长
#define InstrumentID_MaxLength  64

typedef struct
{
	unsigned int open_time;		//开盘时间,暂时未用
	unsigned int close_time;	//收盘时间
	unsigned int moning_open;
	unsigned int night_close;
}TradeTimeInfo;

typedef struct DayRange
{
	unsigned int day_max;
	unsigned int day_min;
}DayRange;

typedef struct ExchangeBaseInfo
{
	const char * exchange;
	long long sdk_exchange_id;		//特定的交易所编码
	const char * sdk_exchange_info;	//特定的交易所编码
	const char * nick_exchange;			//内部转换后的交易所名称
}ExchangeBaseInfo;

struct ProductBaseInfo
{
	const char * id;
	union
	{
		struct
		{
			const char * exchange;
			long long sdk_exchange_id;		//特定的交易所编码
			const char * sdk_exchange_info;	//特定的交易所编码
			const char * nick_exchange;			//内部转换后的交易所名称
		};
		ExchangeBaseInfo exchange_info;
	};
	const char * name;

	long long 	price_tick;
	long long 	Multiple;
	long long 	magnification;//价格放大系数
	int 	  	rounded; //小数点位数
	
	union
	{
		int type;
		E15_InstrumentType	type_e;//
	};
	char status;	//交易状态
	union
	{
		E15_ExchangeId 	exchange_id;	//交易所ID
		E15_ExchangeId 	market;			//同名，兼容旧代码
		E15_ExchangeId 	exchange_type;	//同名，兼容旧代码
	};

	char close_today_flag;//是否需要对平仓进行今昨处理
	char is_trading;///
	TradeTimeInfo trade_time;
	DayRange  day_range;
	unsigned int ** minutes_map;
};

struct InstrumentBaseInfo
{
	const char * id;
	const char * name;			//合约名称，
	unsigned int OpenDate;		//合约开启日期
	unsigned int ExpireDate;	//合约过期日
	unsigned int StartDelivDate;// 交割日期
	union
	{
		unsigned int day_min;		//行情数据的最小日期
		unsigned int begin;
	};
	union
	{
		unsigned int day_max;		//行情数据的最大日期
		unsigned int end;
	};

	union
	{
		unsigned int order_limit;
		unsigned int MaxLimitOrderVolume;
	};

	E15_QIF_RateParams * rate;
	//其他附加数据
	union
	{
		struct
		{
			union
			{
				char master_flag_e; //0 非主力，1：主力，2：次主力
				char master_flag;
			};
			union
			{
				unsigned char is_virtual;	//虚拟的主力连续
				unsigned char mc;			//主力连续标志
			};

		};
		int flags;
	};
	const char * nick_id;
	const char * UnderlyingInstrID;//标的物
};

struct E15_ContractInfo
{
	const InstrumentBaseInfo *base;
	const ProductBaseInfo * product;
	union
	{
		unsigned long hash; //hash值
		char reserver[256];//其他保留数据
	};

};

#ifdef __Stock_Data_Ver1
typedef struct MarketDepthExt //每天的数据中只需要存一份即可
{
	__int64		PreClose; //昨收盘价格
	__int64		OpenPrice; //今开盘价
	__int64		HighestPrice; //最高价
	__int64		LowestPrice; //最低价
	__int64		UpperLimitPrice;	//涨停板价
	__int64		LowerLimitPrice; //跌停板价
	__int64  	PreOpenInterest; //昨持仓量
	__int64		PreSettlementPrice;	//昨结算价
	__int64		SettlementPrice;	//今天结算价
	__int64		AveragePrice;		//今日平均价格
//	__int64		PreVolume;			//昨成交量
}MarketDepthExt;
#endif

typedef struct MarketDepthExt2 //每天的数据中只需要存一份即可
{
	struct
	{//日内每tick不同
		__int64		AveragePrice;		//今日平均价格
		__int64		HighestPrice; //最高价
		__int64		LowestPrice; //最低价
		__int64		UpperLimitPrice;	//涨停板价(对于数字货币是按节计算，日内会改变)
		__int64		LowerLimitPrice; //跌停板价(对于数字货币是按节计算，日内会改变)
	}dyn;
	struct
	{//日内始终不变
		__int64		PreClose; //昨收盘价格
		__int64		OpenPrice; //今开盘价
		__int64  	PreOpenInterest; //昨持仓量
		__int64		PreSettlementPrice;	//昨结算价
		__int64		SettlementPrice;	//今天结算价
	}fix;
}MarketDepthExt2;

#ifdef __Stock_Data_Ver1
typedef struct MarketDepthData
{
	MarketDepthBase 	base;
	MarketDepthExt	 	ext; //这个如果文件存放，每天只存一次，在 n*base的后面存放即可
	MarketBidAsk		bid_ask[9]; //一共10档买卖，第一档买卖放在base中了
}MarketDepthData;
#endif

typedef struct MarketDepthFix
{//日内始终不变
	__int64		PreClose; //昨收盘价格
	__int64		OpenPrice; //今开盘价
	__int64  	PreOpenInterest; //昨持仓量
	__int64		PreSettlementPrice;	//昨结算价
	__int64		SettlementPrice;	//今天结算价
}MarketDepthFix;

typedef struct MarketDepthMinuteInfo
{
	unsigned int		minute; //行情归属的分钟(方便处理K线和存储)
	unsigned int		reserve;
}MarketDepthMinuteInfo;

typedef struct MarketDepthData2
{
	MarketDepthBase2 	base;
	MarketDepthFix 		fix;
	MarketDepthMinuteInfo minute;
	//MarketBidAsk		bid_ask[]; //一共n档买卖，第一档买卖放在base中了
}MarketDepthData2;

//包含了多档买卖的完整行情
typedef struct MarketDepthFull
{
	MarketDepthBase2 *base;
	MarketDepthFix	 *fix;
	long long 		  bid_ask_cnt;//后边多档买卖
	MarketBidAsk	 *bid_ask; //一共n档买卖，第一档买卖放在base中了
	MarketDepthMinuteInfo * minute;
}MarketDepthFull;

typedef struct MarketOrderInfo
{
	__int64 nPrice;//'价格，单位1/10000元',
	unsigned int nTime; //'行情时间点 时分秒毫秒 如 093001500,表示09:30:01:500

	unsigned short nOrders;//'订单总数量',可能大于50，但后面最多记录50条
	unsigned char nSide; //'买卖方向(B:Bid A:Ask)',
	unsigned char nItems;//明细数量
	unsigned int nVolumes[50]; //订单明细
}MarketOrderInfo;

typedef struct MarketTransInfo
{
	__int64 	nPrice;//'价格，单位1/10000元',
	unsigned int 	nTime;   //'行情时间点 时分秒毫秒 如 093001500,表示09:30:01:500
	unsigned int 	nVolume; //'成交数量'
	char            chBS;    //买卖方向(买：B, 卖：A, 不明：)
}MarketTransInfo;

typedef struct DiaKlinePriceItem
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
}DiaKlinePriceItem;

typedef struct DiaKlineInfo
{
	E15_StockDataUUID  uuid;	//周期的标记对于分钟，则是(自然日:分钟)
	E15_StockDataUUID  day_time;//交易日期/时间(开盘)
	struct
	{
		DiaKlinePriceItem open_item;
		DiaKlinePriceItem close_item;
		DiaKlinePriceItem max_item;
		DiaKlinePriceItem min_item;

		__int64 nVolume;		//总成交量
		__int64 nTurnover;		//总成交额
		__int64 OpenInterest;	//持仓量
	}data;
}DiaKlineInfo;

typedef struct DiaDataBase
{
	union
	{
		struct
		{
#ifdef Stock_ByteOrder_LittleEndians
			unsigned int  _seq; //序列号,以交易日分割，每日清0
			unsigned int  _date; //日期 YYYYMMDD,action day日期,实际交易发生日期
#else
			unsigned int  _date; //日期 YYYYMMDD,action day日期,实际交易发生日期
			unsigned int  _seq; //序列号,以交易日分割，每日清0
#endif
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

#define DiaTagBase_ValueMax 10

typedef struct DiaMarkInfo
{
	int mode;
	unsigned int dia_type; //主图类型
	E15_StockDataUUID mark_uuid; //标记的唯一id
	E15_StockDataUUID dia_seq; //对应主图元素
}DiaMarkInfo;

typedef struct DiaTagBase
{
	//两个ID，一个关联位置，一个唯一标识，做到只更改，不用删除,避免数据存储等问题
	union
	{
		struct
		{
#ifdef Stock_ByteOrder_LittleEndians
			unsigned int  _seq; //序列号,以交易日分割，每日清0
			unsigned int  _date; //日期 YYYYMMDD,action day日期,实际交易发生日期
#else
			unsigned int  _date; //日期 YYYYMMDD,action day日期,实际交易发生日期
			unsigned int  _seq; //序列号,以交易日分割，每日清0
#endif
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
			__int64      _value_arr[DiaTagBase_ValueMax];	
	};
	int			_value_cnt; //默认只有1个值，最多可有10个值，用来绘制区间的图
}DiaTagBase;


typedef struct DiaTick
{
	MarketDepthData2 depth;
	long long ask_bid_cnt;
	MarketBidAsk     ask_bid[10];
}DiaTick;

typedef struct DiaKline
{
	DiaKlinePriceItem open_item;
	DiaKlinePriceItem close_item;
	DiaKlinePriceItem max_item;
	DiaKlinePriceItem min_item;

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
		unsigned int time; //持续的时间
		unsigned int tick; //tick发生次数
	};
	long long	ATR;
	unsigned int av_tick;//平均每tick的交易量
}DiaKline;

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
		#ifdef Stock_ByteOrder_LittleEndians
					unsigned int  seq; //序列号,以交易日分割，每日清0
					unsigned int  date; //日期 YYYYMMDD,action day日期,实际交易发生日期
		#else
					unsigned int  date; //日期 YYYYMMDD,action day日期,实际交易发生日期
					unsigned int  seq; //序列号,以交易日分割，每日清0
		#endif
				};
				unsigned long long uuid;
				E15_StockDataUUID  suid;
			};
		};
		__int64 price_max;
		__int64 price_min;


		short red_blue;//-1阴线;1阳线,0十字星
	}left,middle,right;

}DiaBi;

//中枢的扩展数据
typedef struct DiaDpo
{

	union
	{
		struct
		{
#ifdef Stock_ByteOrder_LittleEndians
			unsigned int  seq; //序列号,以交易日分割，每日清0
			unsigned int  date; //日期 YYYYMMDD,action day日期,实际交易发生日期
#else
			unsigned int  date; //日期 YYYYMMDD,action day日期,实际交易发生日期
			unsigned int  seq; //序列号,以交易日分割，每日清0
#endif
		};
		unsigned long long uuid;
		E15_StockDataUUID  suid;
	};

	long long    price;
}DiaDpo;


//指标数据的趋势和强弱参数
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
		#ifdef Stock_ByteOrder_LittleEndians
					unsigned int  seq; //序列号,以交易日分割，每日清0
					unsigned int  date; //日期 YYYYMMDD,action day日期,实际交易发生日期
		#else
					unsigned int  date; //日期 YYYYMMDD,action day日期,实际交易发生日期
					unsigned int  seq; //序列号,以交易日分割，每日清0
		#endif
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
		#ifdef Stock_ByteOrder_LittleEndians
					unsigned int  seq; //序列号,以交易日分割，每日清0
					unsigned int  date; //日期 YYYYMMDD,action day日期,实际交易发生日期
		#else
					unsigned int  date; //日期 YYYYMMDD,action day日期,实际交易发生日期
					unsigned int  seq; //序列号,以交易日分割，每日清0
		#endif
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


typedef struct HistoryRequest
{
	union
	{
		struct
		{
#ifdef Stock_ByteOrder_LittleEndians
			unsigned int  seq; //序列号,以交易日分割，每日清0
			unsigned int  date; //日期 YYYYMMDD,action day日期,实际交易发生日期
#else
			unsigned int  date; //日期 YYYYMMDD,action day日期,实际交易发生日期
			unsigned int  seq; //序列号,以交易日分割，每日清0
#endif
		};
		unsigned long long uuid;
		E15_StockDataUUID  suid;
	};

	int					 direct;
	unsigned int cnt;
	unsigned int block_size;
}HistoryRequest;

typedef struct TradeUUID
{
	union
	{
		struct
		{
#ifdef Stock_ByteOrder_LittleEndians
			unsigned int 		time;	//hhmissmss
			unsigned int 		date;	//yyyymmdd
#else
			unsigned int 		date;	//yyyymmdd
			unsigned int 		time;	//hhmissmss
#endif
		};
		long long day_time;
		E15_StockDataUUID  suid;
	};
	union
	{
		struct
		{

			union
			{
				struct
				{
#ifdef Stock_ByteOrder_LittleEndians
					unsigned short 	seq;	//流水号，同1毫秒内的交易区分
					unsigned short 	src;	//下单源的编号,下单源65536个，目前足够
#else
					unsigned short 	src;	//下单源的编号,下单源65536个，目前足够
					unsigned short 	seq;	//流水号，同1毫秒内的交易区分
#endif
				};
				unsigned int src_seq;

			};
			unsigned int 		strategy_id;
		};
		long long strategy;
	};
}TradeUUID;

typedef struct TradeUUID2
{
	union
	{
		struct
		{
			union
			{
				struct
				{
		#ifdef Stock_ByteOrder_LittleEndians
					unsigned int		src; //请求者身份id
					unsigned int 		strategy; //策略编号
		#else
					unsigned int 		strategy; //策略编号
					unsigned int		src; //请求者身份id
		#endif
				};
				long long strategy_user;
			};

			union
			{
				struct
				{
		#ifdef Stock_ByteOrder_LittleEndians
					unsigned int 		time;	//hhmissmss
					unsigned int 		date;	//yyyymmdd
		#else
					unsigned int 		date;	//yyyymmdd
					unsigned int 		time;	//hhmissmss
		#endif
				};
				long long day_time;
				E15_StockDataUUID  suid;
			};
			union
			{
				struct
				{
		#ifdef Stock_ByteOrder_LittleEndians
					unsigned int  		seq;		//开仓流水号
					union
					{
						struct
						{
							unsigned char		overweight;	//加仓标志，//0为底仓，非0加仓的编号
							char		 		Direct; 	//开仓方向
							unsigned char 		level;		//开仓级别
							unsigned char		subpolicy; //子策略编号（）
						};
						unsigned int type;
					};
		#else
					union
					{
						struct
						{
							unsigned char		subpolicy; //子策略编号（）
							unsigned char 		level;		//开仓级别
							char		 		Direct; 	//开仓方向
							unsigned char		overweight; //加仓标志，//0为底仓，非0加仓的编号
						};
						unsigned int type;
					};

					unsigned int  		seq;		//开仓流水号
		#endif
				};
				long long trade;
			};
		};

		long long id_arr[3]; //方便map操作
	};

}TradeUUID2;

typedef struct TradeTaskRequest2
{
	int			version;		//接口版本号
	TradeUUID2	uuid;		//任务请求ID
	long long 	order_price;		//下单价格
	long long   strategy_price; //策略理论无滑点时的成交价格
	long long 	stop_price;//止损价格 价格 *10000，当该值<=0时, 不处理,当策略服务器异常时，由交易系统强制止损的触发价格
	union
	{
		struct
		{
#ifdef Stock_ByteOrder_LittleEndians
			union
			{
				unsigned int seq;
				unsigned int time;//hhmmss
			};
			unsigned int day;
#else
			unsigned int day;
			union
			{
				unsigned int seq;
				unsigned int time;//hhmmssxxx
			};
#endif
		};
		E15_StockDataUUID tick_seq;
	};
	E15_StockDataUUID dia_seq;

	//以下参数在平仓时不需要（不支持分段平仓,避免头寸匹配问题）
	unsigned int magnification;  //价格放大倍数 (默认*10000 )，某些合约可能乘1000000,避免出现浮点运算以及价格偏差
	unsigned int volume;	//数量,该值为0时，由交易系统决定交易数量
	unsigned short multi;	//交易头寸倍率 0为底仓，其他则按(multi+1)* 底仓量下单
	char		trade_mode;	//交易模式：0：不成即撤，1：挂单，2：立即对价成交
	char		Direct; 	//开仓方向 < 0 空单 > 0 多单，开仓不能为0
	int			reason;		//开平仓触发原因代码
	unsigned int close_index; //平仓序号（1个任务可以多次平仓，如果需要挂撤单，则用该index区分）
	//char  description[] //开仓描述信息（用来记录某些信息）

	struct
	{	//方便某些不存合约信息的程序计算盈亏
		long long price_tick;
		long long Multiple;
	};
	E15_Id req_task_id; //请求者对任务的编号
	E15_Id userid; //多用户系统下，交易服务器对用户的编号，h=-1,l=0，表示广播给所有用户
//	char username[]; //用户名称，
}TradeTaskRequest2;

#define Reset_TradeTaskRequest2(pReq) \
do \
{\
	if( !pReq)\
		break;\
	memset((void *)(pReq),0, (const char * )&(pReq)->req_task_id - (const char *)(pReq));\
	(pReq)->req_task_id.Reset();\
	(pReq)->userid.Reset();\
} while (0);


typedef struct TradeTaskStatus
{
	int open_complete;
	int close_complete;

	int Direct;			//1:多仓，-1:空仓
	int Task_Volume;	//下单总量
	long long order_price;	//下单价格
	
	int Volume_Opened;	//已开仓总量
	int Volume_Closed;	//已经平仓
	int Volume_Closing; //平仓中(挂单)

	long long task_open_price;
	long long task_close_price;
} TradeTaskStatus;

typedef struct TradeTaskCallback
{
	E15_Id id;
	const TradeUUID2 * uuid;
	const char * uuid_fmt;
	void * obj; //方便快速关联
	const TradeTaskStatus * pos;

	int direct;//任务的方向，> 0 买多， < 0 卖空
	long long open_price;	//任务的开仓价格
}TradeTaskCallback;

typedef struct DiaBrick
{
	struct
	{
		__int64 price;
		unsigned int date;
		unsigned int time;
		unsigned int seq; //对应的tick数据seq
	}max_item,min_item,currunt_item;
	__int64 diff;
	__int64 dea;
	__int64 bar;
	__int64 ema12;
	__int64 ema26;
	__int64 cci;
	__int64 cci_average;
}DiaBrick;

typedef struct DiaTower
{
	struct
	{
		__int64 price;
		unsigned int date;
		unsigned int time;
		unsigned int seq; //对应的tick数据seq
	}max_item,min_item,divide_item,cur_item;
	__int64 diff;
	__int64 dea;
	__int64 bar;
	__int64 ema12;
	__int64 ema26;
}DiaTower;

typedef struct DiaTLB
{
	struct
	{
		union
		{
			struct
			{
	#ifdef Stock_ByteOrder_LittleEndians
				unsigned int  seq; //序列号,以交易日分割，每日清0
				unsigned int  date; //日期 YYYYMMDD,action day日期,实际交易发生日期
	#else
				unsigned int  date; //日期 YYYYMMDD,action day日期,实际交易发生日期
				unsigned int  seq; //序列号,以交易日分割，每日清0
	#endif
			};
			unsigned long long uuid;
			E15_StockDataUUID  suid;
		};
		__int64 price;
		unsigned int time;
	}max_item,min_item,cur_item;
	int dir;
    __int64 kavg;
    __int64 kavg2;

}DiaTLB;

typedef struct DiaPrice3
{
        struct
        {
                __int64 price;
                unsigned int date;
                unsigned int time;
                unsigned int seq; //对应的tick数据seq
        }ask_item,bid_item,currunt_item;
}DiaPrice3;

#pragma pack()

typedef struct DiaType DiaType;

#define DiaType_Invalid 0
class E15_Queue;

enum BarTypeIndex
{
	BarType_UnDeterminate = -1,//
	BarType_Unknown,
	BarType_Tick,	//tick切片
	BarType_BrickP,	//百分比砖
	BarType_BrickT,	//Tick值砖
	BarType_MinK,	//分钟k线
	BarType_HourK,	//小时K线
	BarType_DayK,	//日K线
	BarType_WeekK,	//周K线
	BarType_MonthK,	//月K线
	BarType_YearK,	//年K线
};

enum DiaDrawType
{
	DiaDrawType_UnKnown = 0,
	DiaDrawType_Data,	//主数据（主图）
	DiaDrawType_Tag,	//与主数据在一起的标记（主图）
	DiaDrawType_Signal,	//买卖点信号
	DiaDrawType_Attach1,	//与主数据并列的附加数据（副图）
	DiaDrawType_Attach2,	//与主数据并列的附加数据（副图）,固定的值范围(wr,rsi等）
};

struct  DiaType
{
	unsigned int parent_index; //主数据的顺序,从1开始，如果为0，则自己为主数据，否则为tag
	unsigned int type_index; //该数据的顺序，在类型下从1开始，

	long  	      param;		//数据级别,如5,10,30,60等
	const char *  name;		//数据名称,如秒，小时，分钟，天
	const char *  class_name;	//处理器,如k线
	short		parent_relation; //标签与主数据的关系（0：混合（绘制时在同一个图上）1：附加：时序相同，位置独立）

	DiaType * alias;
	unsigned int localIndex; 	//在一个DiaMap中的索引编号，便于关联数据的快速查找
	unsigned int tag_cnt;		//子数据的数量
	E15_Queue 	* children;
	E15_Queue 	* drivers;
	union
	{
		void * user_obj;
	};

	union
	{
		struct
		{
			char driver_init;
			char disable;
			char history_init;
			char nothing;
		};
		int flags;
	};
	long history_need;
	BarTypeIndex bar_type;
	struct
	{
		DiaDrawType  draw_type;
		long long 	 draw_max;//固定的最大值
		long long 	 draw_min;
		int rounded;				//小数点保留位数,-1，与价格相同,>= 0 ，指定位数
	};
	int 		value_cnt;		//有多少个value	
	DiaType()
	{
		drivers = 0;
		alias = 0;
		param = 0;
		class_name = "";
		name = "";
		parent_relation = 0;
		parent_index = 0;
		type_index = 0;
		user_obj = 0;
		localIndex = 0;
		tag_cnt = 0;
		flags = 0;
		disable = 0;
		history_need = 0;
		bar_type = BarType_UnDeterminate;
		rounded = -1;
		children = 0;
		value_cnt = 1;
		draw_type = DiaDrawType_UnKnown;
		draw_max = 0;
		draw_min = 0;
	}
};


typedef struct
{
	const char * exchange;		//交易所
	union
	{
		struct
		{
			unsigned int timeStamp; 	//hhmiss
			unsigned int TradingDay;	//交易日
		};
		long long day_time;
		E15_StockDataUUID  suid;
	};
	long					 diff;  			//本地时间与服务器时间差值ms
}ExchangeTimeStamp;

typedef struct
{
	struct
	{
		unsigned int buy;	//多仓成交
		unsigned int sell;	//空仓成交
	}total; //总成交
	struct
	{
		int buy;	//多仓成交
		int sell;	//空仓成交
	}plugin;		//插件成交

	struct
	{
		long long buy;		//多仓平盈
		long long sell;		//空仓平盈
		long long charge;	//当日手续费
	}profit;
}TradeStatistic;

struct HistoryPositionInfo
{
	long long 		buy_price;//多仓平均价
	int  			volume_buy;//多仓总量

	long long 		sell_price;//空仓平均价
	int  			volume_sell;//空仓总量
};

typedef struct
{
	//持仓
	struct
	{
		int buy;        //多仓头寸
		int sell;       //空仓头寸
	}volume; //当前持仓数量
	HistoryPositionInfo pre;	//昨仓
	HistoryPositionInfo today;	//今仓
	//已平仓
	struct
	{
		int buy;        //多仓头寸
		int sell;       //空仓头寸
	}close_total; //当日平仓数量
	//盈利
	struct
	{
		long long buy;		//多头平盈
		long long sell;		//空头平盈
		long long charge;	//手续费
	}profit;
	void * callback;
}TradePosition;

typedef struct
{//用户在该合约上的特殊参数
	int cancel_index; 		//撤单次数
	const TradePosition * pos;	//持仓信息
	E15_QIF_RateParams * rate; //手续费率+保证金率
}InstrumentTradeInfoByUser;

typedef struct
{
	long long capital; 	//初始资金,x100
	long long Equity;	//静态权益 x100,
	long long profit;	//当日平盈
	long long charge;	//当日手续费
}TraderMoney; //账户资金信息

// enum TradingTime_Status
// {
// 	TradingTime_Disable = 0,	//非交易时间
// 	TradingTime_BeforeTrading = '0', //盘前
// 	TradingTime_NoTrading = '1',//非交易
// 	TradingTime_Continous = '2',//连续交易
// 	TradingTime_AuctionOrdering ='3',//集合竞价报单
// 	TradingTime_AuctionBalance = '4',//集合竞价价格平衡
// 	TradingTime_AuctionMatch = '5' , //集合竞价撮合
// 	TradingTime_Closed = '6' //收盘
// };	//当前时间的交易状态

typedef struct TradeStatus
{
	unsigned int day;
	unsigned int time; //hhmiss
	unsigned int ms; //预留毫秒精度
	int state; //对于图表，主要关心TradingTime_NoTrading 和  TradingTime_Closed，15分钟以下的级别，均需要把k线置为完成状态，对于小时线，目前只需要处理 TradingTime_Closed
}TradeStatus;

//用于计算K线周期的数据信息
typedef struct KlineCalcParams
{
	unsigned long time_stamp;
	unsigned long m_multi;
	unsigned int m_date;
	unsigned int m_week;//每周最后一天
	unsigned int dia_seq;
	
	int time_stamp_type;
	long time_stamp_param;
	
}KlineCalcParams;

#endif
