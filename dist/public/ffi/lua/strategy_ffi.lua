
if E15_strategy_ffi_defined  then
	return
end

E15_strategy_ffi_defined = true;

ffi = require "ffi"
ffi.cdef[[

#pragma pack(1)

typedef struct PriceInfo
{
	long long 	value;
	unsigned int 	volume;
}PriceInfo;

typedef struct MarketBidAsk
{
    long long  Bid;//10档买,原始价格*10000
    long long  Ask;//10档卖,原始价格*10000,
    unsigned int  BidVolume;
    unsigned int  AskVolume;
}MarketBidAsk;

typedef struct MarketDepthDyn
{//日内每tick不同
	long long		AveragePrice;	//今日平均价格
	long long		HighestPrice; 	//最高价
	long long		LowestPrice; 	//最低价
	long long		UpperLimitPrice;//涨停板价(对于数字货币是按节计算，日内会改变)
	long long		LowerLimitPrice; //跌停板价(对于数字货币是按节计算，日内会改变)
}MarketDepthDyn;
//一共120个字节，对于国内期货，每分钟最高120个tick(或者易盛高速行情240个tick)，
//压缩后小于4K,
//可以每分钟存放一个压缩后的行情数据组，降低存储空间要求以及提高访问效率
typedef struct MarketDepthBase2
{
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
	unsigned int tick_volume; //相对成交量,方便后续使用
	long long	     nPrice;//'价格，单位1/10000',即原始价格*10000，避免后续浮点计算
	long long	     iVolume;  //成交总量
	long long	     iTurnover;//成交总金额，原始价格*10000，避免后续浮点计算
	MarketBidAsk bid_ask;
	long long      AveragePrice; //平均价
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

typedef struct MarketDepthFix
{//日内始终不变
	long long		PreClose; //昨收盘价格
	long long		OpenPrice; //今开盘价
	long long  	PreOpenInterest; //昨持仓量
	long long		PreSettlementPrice;	//昨结算价
	long long		SettlementPrice;	//今天结算价
}MarketDepthFix;

typedef struct MarketDepthData2
{
	MarketDepthBase2 	base;
	MarketDepthFix 		fix;
	//MarketBidAsk		bid_ask[]; //一共n档买卖，第一档买卖放在base中了
}MarketDepthData2;

typedef struct MarketDepthFull
{
	MarketDepthBase2 *base;
	MarketDepthFix	 *fix;
	long long 		  bid_ask_cnt;//后边多档买卖
	MarketBidAsk	 *bid_ask; //一共n档买卖，第一档买卖放在base中了
}MarketDepthFull;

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
					unsigned int		src; //请求者身份id
					unsigned int 		strategy; //策略编号
				};
				long long strategy_user;
			};

			union
			{
				struct
				{
					unsigned int 		time;	//hhmissmss
					unsigned int 		date;	//yyyymmdd
				};
				long long day_time;
				E15_StockDataUUID  suid;
			};
			union
			{
				struct
				{
					unsigned int  		seq;		//开仓流水号
					union
					{
						struct
						{
							unsigned char		overweight; //加仓标志，//0为底仓，非0加仓的编号
							char		 		Direct; 	//开仓方向
							unsigned char 		level;		//开仓级别
							unsigned char		subpolicy;	//子策略
						};
						unsigned int type;
					};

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
			unsigned int day;	//请求对应的行情时间点(交易日)
			unsigned int time;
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

typedef enum
{
	E15_InstrumentType_UnKnown = 0,
	E15_InstrumentType_Futures ,//期货
	E15_InstrumentType_Options ,//期货期权
	E15_InstrumentType_Combination ,//组合(套利)
	E15_InstrumentType_Spot ,//即期
	E15_InstrumentType_EFP ,//期转现
	E15_InstrumentType_SpotOption ,//现货期权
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

typedef struct E15_QIF_Charge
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
}E15_QIF_Charge;

typedef struct RateParams
{
	long long	LongMarginRatio;	//保证金率
	long long	ShortMarginRatio;
	E15_QIF_Charge charge;		//手续费
}RateParams;

typedef struct InstrumentBaseInfo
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

	RateParams * rate; //保证金、手续费率	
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
	const char * UnderlyingInstrID;
}InstrumentBaseInfo;

typedef struct ExchangeBaseInfo
{
	const char * exchange;
	long long sdk_exchange_id;		//特定的交易所编码
	const char * sdk_exchange_info;	//特定的交易所编码
	const char * nick_exchange;			//内部转换后的交易所名称
}ExchangeBaseInfo;

typedef struct ProductBaseInfo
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
}ProductBaseInfo;


typedef struct E15_ContractInfo
{
	const InstrumentBaseInfo *base;
	const ProductBaseInfo * product;
	unsigned int open_time;		//开盘时间,暂时未用
	unsigned int close_time;	//收盘时间

	union
	{
		unsigned long hash; //hash值
		char reserver[256];//其他保留数据
	};
}E15_ContractInfo;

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
	long long       _value;	//默认情况都有这几个数据
	long long       _pv_total;
	long long	_volume_total;
	long long       _pv_tick;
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
			long long      _value;
			long long      _value_arr[10];	
	};
	int			_value_cnt; //默认只有1个值，最多可有10个值，用来绘制区间的图
}DiaTagBase;

typedef struct DiaKline
{
	struct
	{
		long long price;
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
		long long price_max;
		long long price_min;
	}twist;*/

	long long diff;
	long long dea;
	long long bar;
	long long ema12;
	long long ema26;

	union
	{
		long long kinetic;	//动能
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

#pragma pack();

typedef struct E15_QIF_Instrument E15_QIF_Instrument;

typedef struct E15_ProductDominant
{
	E15_StockDataUUID day_time; //更新时间

	union
	{
		struct
		{
			E15_QIF_Instrument * dominant; //当前主力合约
			E15_QIF_Instrument * minor; //当前次主力合约
		};
		E15_QIF_Instrument * ins[2];
	};
}E15_ProductDominant;

typedef struct InstrumentUserInfo InstrumentUserInfo;
typedef struct InstrumentTradeInfo InstrumentTradeInfo;
typedef struct InstrumentQuoteInfo InstrumentQuoteInfo;
typedef struct InstrumentStrategyInfo InstrumentStrategyInfo;
typedef struct InstrumentAdminInfo InstrumentAdminInfo;

typedef struct E15_QIF_DepthData
{
	E15_Object qi;
	const char * id;
	MarketDepthData2 * depth;
	MarketDepthFull  * info;
}E15_QIF_DepthData;

typedef struct E15_QIF_Arbitrage
{
	E15_Object qi;
	E15_QIF_Instrument * ins;	//虚拟出来的套利合约 price = ins_a - ins_b;
	E15_QIF_Instrument * a;		//主合约
	E15_QIF_Instrument * b;		//套利合约的其中次合约

	int vol_a;	//合约的配比
	int vol_b;  //合约的配比
}E15_QIF_Arbitrage;

typedef struct ExchangeTimeStamp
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

typedef struct HistoryPositionInfo
{
	long long 		buy_price;//多仓平均价
	int  			volume_buy;//多仓总量

	long long 		sell_price;//空仓平均价
	int  			volume_sell;//空仓总量
}HistoryPositionInfo;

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
	const RateParams * rate; //手续费率+保证金率
}InstrumentTradeInfoByUser;

typedef enum TradeTimeType
{
	TradeTimeType_Invalid = -1,//不在指定的时间范围，不能开仓，已有仓位可以按照自己的需求进行平仓
	TradeTimeType_NoOpen = 0,
	TradeTimeType_Open,	//可以开平仓
}TradeTimeType;

typedef struct TradeTimeRange
{
	unsigned int begin;	//开始交易时间
	unsigned int end;	//结束开仓时间
	unsigned int close;	//强制平仓时间
}TradeTimeRange;

typedef struct DiaTypeMap DiaTypeMap;
typedef void * E15_Value;
typedef void * E15_Log;
typedef void * E15_StringArray;
typedef void * E15_String;

typedef struct StrategyTradeTimeInfo
{
	TradeTimeType current_state;
	const TradeTimeRange * current;	//该合约当前的时间价状态
}StrategyTradeTimeInfo;

typedef struct StrategyCancelLimit //撤单限制
{
	unsigned int open_limit ;
	unsigned int force_close ; //超过限制平仓
}StrategyCancelLimit;

typedef union StrategyTradeDisableOpen
{
	struct
	{
		short buy;
		short sell;	//合约级别限制
	};
	int open;
}StrategyTradeDisableOpen;

typedef struct StrategyTradeLimit
{
	TradeTimeType pre_state;
	const StrategyTradeTimeInfo * time_info;
	const StrategyCancelLimit   * cancel;
	struct
	{
		StrategyTradeDisableOpen     * ins;
		StrategyTradeDisableOpen	 * user;
	}disable;
}StrategyTradeLimit;

typedef struct E15_QIF_Product
{
	E15_Object qi;
	E15_Id uuid;
	const char * id;
	ProductBaseInfo base;

	E15_Queue * 		instruments;
	E15_QIF_Instrument  * master;//主连
	RateParams 	*	rate;	//品种级别的费率、保证金率

}E15_QIF_Product;

typedef struct E15_QIF_Instrument 
{
	E15_Object qi;
	E15_Id uuid;
	//方便访问
	const char * id;		//原始合约id
	const char * nick_id;	//对外的ID,外盘id相互映射
	const char * pid;		//product id;

	E15_ContractInfo *info;
	E15_QIF_Product * product; 	//对应的产品信息

	E15_QIF_DepthData *      depth_data;
	const MarketDepthData2 * depth; 	//最新合约价格信息
	const MarketDepthData2 * pre_tick;  //前一个tick的价格信息
	const DepthDelta 	  * delta;
	E15_Id user_id;
	union
	{
		void * data;
		InstrumentUserInfo * user_obj;
		InstrumentTradeInfo * trade_obj;
		InstrumentQuoteInfo * quote_obj;
		InstrumentStrategyInfo * strategy_obj;
		InstrumentAdminInfo * admin_obj;
	};
	union
	{
		struct
		{
			char update_flag;
			char subscribed; //是否已经订阅
			char first_create;
			char print_flag;	//是否显示价格
		};
		int flags;
	};
	unsigned int index_in_prodoct; //产品内排序
	int cancel_index; 	//撤单次数
	int disable_open;	//禁止开仓

	E15_StockDataUUID time_status_id ;
	E15_QIF_Arbitrage * ar_info;//套利合约，对应的套利合约信息
	E15_Queue * ar_ref;			//普通合约，归属于哪些套利合约(E15_QIF_ArbitrageRef)
	long long price_ar;			//套利参考价格（）
	unsigned int hash;
}E15_QIF_Instrument;

typedef struct E15_StrategySignal
{
	E15_Id		signal_id;	//信号源的编号，当开仓处理完成后，回调时回传给策略
	long long 	order_price;	//下单价格,0表示由交易系统根据对手价下单(可能加跳)
	long long       strategy_price; //策略理论无滑点时的成交价格
	long long 	stop_price;	//止损价格 价格 *10000，当该值<=0时, 不处理,当策略服务器异常时，由交易系统强制止损的触发价格
	unsigned int    volume;		//数量,该值为0时，由交易系统根据用户配置决定交易数量
	unsigned short  multi;		//交易头寸倍率 ，当volume为0时才有效，最小为1，其他则按(multi)* 底仓量下单
	char		trade_mode;	//交易模式：0：不成即撤，1：挂单，2：
	char		Direct; 	//开仓方向
	int		reason;		//开平仓触发原因代码
	//当需要在图上显示买卖点时，下面数据必须给出对应的值
	E15_StockDataUUID tick_seq;	//信号对应的行情时点（可以用来核对行情以及在看盘软件上显示买卖点）
	E15_StockDataUUID dia_seq;	//信号对应的图表元素，用来在看盘软件上显示买卖信号。
}E15_StrategySignal;

typedef struct strategy_trade_api_data
{
	E15_Id				  *id;
	TradeUUID2			  *uuid; //
	E15_StrategySignal	  *sig;
}strategy_trade_api_data;

typedef struct strategy_lua_cache
{
    E15_Value  * v1; //常用的变量，方便脚本调用
    E15_Value  * v2; //常用的变量，方便脚本调用
    E15_String * s1; //常用的变量，方便脚本调用 
    E15_String * s2; //常用的变量，方便脚本调用
    E15_StringArray * sa1;
    E15_StringArray * sa2;
}strategy_lua_cache;

typedef struct DiaType
{
	unsigned int parent_index; //主数据的顺序,从1开始，如果为0，则自己为主数据，否则为tag
	unsigned int type_index; //该数据的顺序，在类型下从1开始，

	long  	      param;		//数据级别,如5,10,30,60等
	const char *  name;		//数据名称,如秒，小时，分钟，天
	const char *  class_name;	//处理器,如k线
	short		parent_relation; //标签与主数据的关系（0：混合（绘制时在同一个图上）1：附加：时序相同，位置独立）
}DiaType;

typedef struct BuildLevelCallback
{
	DiaType * dt;
	E15_Value * level;
	int level_cnt;
}BuildLevelCallback;

typedef struct E15_StrategyBundle E15_StrategyBundle;

typedef struct ProductBundleMember
{
	int bundle_cnt;//该产品下的所有合约数量
	E15_StrategyBundle **bundles;//该产品下所有合约的信息
	E15_StrategyBundle * dominant; 	//当前主力合约,该值可能为空
	E15_StrategyBundle * minor; 	//当前次主力合约,该值可能为空
}ProductBundleMember;

typedef struct E15_Strategy_ProductGroupInfo
{
	const char * name;
	unsigned long hash;
	unsigned int vol;	//头寸配置，保证交易的均衡
	struct
	{
		int group;	//组内限制
		int ins;	//单合约限制
	}trade_limit;//裸头寸限制
	//组内的合约信息
	ProductBundleMember **products;
	int product_cnt;

	int bundle_pos;
}E15_Strategy_ProductGroupInfo;

typedef struct E15_StrategyPuginGroupInfo
{
	unsigned long buy;		//多单份额
	unsigned long sell;	//空单份额
}E15_StrategyPuginGroupInfo;

typedef struct E15_StrategyProductVolume
{
	unsigned long buy;		//多单份额
	unsigned long sell;	//空单份额
}E15_StrategyProductVolume;

typedef struct E15_StrategyProductGroup //策略的产品组，
{
	const E15_Strategy_ProductGroupInfo * info;
	E15_StrategyPuginGroupInfo * plugin_data;	//组内的多空份额,用于做头寸管理
	const E15_StrategyProductVolume * total;  //全部品种的多空份额
	const ProductBundleMember *  product_bundle;
}E15_StrategyProductGroup;

typedef struct E15_StrategyBundle
{
	void * vtable;
	E15_QIF_Instrument * ins;
	const InstrumentTradeInfoByUser	* trade;//用户交易相关信息
	const StrategyTradeLimit *trade_limit;
	E15_StrategyProductGroup * group; 	//对应的产品组
	int group_index;					//组内编号
	struct
	{
		E15_Value * product;
		E15_Value * ins;
	}params;
}E15_StrategyBundle;

typedef struct E15_StrategyTradeItem 
{
	E15_Object qi;
	E15_Id 		 id;
	const char * ins_id;
	TradeTaskRequest2 * req2;

	E15_String msg; //打印输出信息,减少格式化操作消耗
	E15_String uuid_fmt; //打印输出信息,减少格式化操作消耗

	E15_String * req_str;
	E15_QIF_Instrument *ins;
	E15_Id		signal_id;
	TradeUUID2  raw_uuid;
	long hash;
}E15_StrategyTradeItem;

typedef struct StrategyLevelData  StrategyLevelData;
typedef struct StrategyRuntimeData StrategyRuntimeData;

typedef struct E15_strategy_trade_item
{
    E15_Id				  *id;
	struct TradeUUID2	  *uuid; //
	E15_StrategySignal	  *sig;
}E15_strategy_trade_item;

typedef struct E15_strategy_trade
{
	E15_strategy_trade_item **buy;
	E15_strategy_trade_item **sell;
	const int cnt;
}E15_strategy_trade;

typedef struct DiaItem
{
	E15_Object qi;
	DiaType * type;
	int mode;

	E15_StockDataUUID id;
	//对于删除操作，不关心具体内容，只需要id即可
	E15_String  * content;
	union
	{
		DiaDataBase * data;
		DiaTagBase 	* tag;
	};

    union
    {
         const char * ext;
         DiaKline* kdata;
    };
	long ext_len;

	E15_Queue * attach_tags;
	E15_Queue * trade; //交易信息列表，DiaTradeItem
}DiaItem;

	//MarkInfo的json格式：
	/*
	[
		{
			color:rgb,
			hide:0,是否显示
			//data可以是数组，也可以是单个元素
			data:
			{
				msg:str,
				hide:true?false,
				x:offset,
				y:value
				r:半径，当该值存在且大于0，则绘制一个圆
			},
			data: //多个点连线组成的图像,当type == path时,
			[
				{
					msg:str,
					hide:true?false,
					x:offset,
					y:value
					r:半径，当该值存在且大于0，则绘制一个圆
				}，
				//元素之间连线
				。。。。。。
				{
					msg:str,
					hide:true?false,
					x:offset,
					y:value,
					r:半径，当该值存在且大于0，则绘制一个圆
					color:rgb,
					dash:是否虚线
				}
			]
		}，
		{
			//每个元素都是独立，无绘图上的关联
		}
	]
	*/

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

typedef struct DepthMinBlockInfo
{
	union 
	{
		E15_StockDataUUID uid;	//对应的时间/序号
		E15_StockDataUUID minute;	//对应的时间/序号
	};
	DiaKlineInfo 	kinfo;
	MarketDepthFix	fix;
}DepthMinBlockInfo;

typedef struct DepthMinBlockItems
{
	int item_cnt; //包含的基本元素个数（n tick/ n kline）
	MarketDepthBase2 * depth;
}DepthMinBlockItems;

typedef struct DepthMinBlockData
{
	DepthMinBlockInfo *info;
	DepthMinBlockItems * items;
}DepthMinBlockData;

typedef struct Strategy_Api
{
    void (*OpenTask)(E15_StrategyBundle * bundle,E15_strategy_trade_item * trade,DiaType * dt ,E15_StrategyTradeItem * pos );
    int  (*CloseTask)(E15_StrategyBundle * bundle,E15_strategy_trade_item * trade,DiaType * dt ,E15_StrategyTradeItem * pos ); //返回1，立即清理pos,返回0，继续保留，等待后续的任务结束信号
    unsigned int (*Close)(E15_StrategyBundle * bundle,E15_Id * open_id,const TradeUUID2 * uuid,long long order_price,int volume,int mode,E15_StrategyTradeItem * pos );
    void  (*CancelOpen)(E15_StrategyBundle * bundle,E15_Id * open_id,const TradeUUID2 * uuid,E15_StrategyTradeItem * pos );
    void (*CancelClose)(E15_StrategyBundle * bundle,E15_Id * open_id,const TradeUUID2 * uuid,E15_StrategyTradeItem * pos ) ;
    void (*ChangeOpenPrice)(E15_StrategyBundle * bundle,E15_Id * open_id,const TradeUUID2 * uuid,long long order_price,E15_StrategyTradeItem * pos ) ;
    void (*ChangeClosePrice)(E15_StrategyBundle * bundle,E15_Id * open_id,const TradeUUID2 * uuid,long long order_price,E15_StrategyTradeItem * pos) ;
    int (*IsDisableOpen)(E15_StrategyBundle * bundle,int Direct, int level,unsigned int overweight);
    const char * (*GetIdentify)(E15_StrategyBundle * bundle);
    void (*Open2)(E15_StrategyBundle * bundle,long long order_price,int direct,int volume); 	//对价开仓，不关心任务，无关联平仓，
    void (*Close2)(E15_StrategyBundle * bundle,long long order_price,int direct,int volume);	//对价平仓，不关心任务
    void (*Notify)(E15_StrategyBundle * bundle,const char  * json,long json_len); 	//插件向admin发送一些配置信息
	void (*MarkInfo)(E15_StrategyBundle * bundle,DiaMarkInfo * info,const char  * json,long json_len);	//显示标记，可以是文字或者线、园、组合图形等
	void (*MarkInfoS)(E15_StrategyBundle * bundle,DiaMarkInfo * info,E15_String * json);
	void (*MarkInfoV)(E15_StrategyBundle * bundle,DiaMarkInfo * info,E15_Value * json); //mode:0删除，1新增，2：修改,record，是否需要记录

    TradeUUID2  * (*AllocTradeUUID2)();
    void (*FreeTradeUUID2)(TradeUUID2  * uuid);

    E15_StrategySignal * (*AllocStrategySignal)();
    void (*FreeStrategySignal)(E15_StrategySignal  * sig);

    DiaItem * (*Dup_Dia)(DiaItem * src);
    void (*Free_Dia)(DiaItem * di);
    E15_strategy_trade * (*AllocTradeApiData)(int trade_cnt);
    void (*FreeTradeApiData)(E15_strategy_trade * data);
    int (*TypeCount)(DiaTypeMap * map,unsigned int parent);
    DiaType * (*PeekType)(DiaTypeMap * map,unsigned int index,unsigned parent);
	MarketDepthFull * (*DepthAt)(const DepthMinBlockData *min_block,int offset);
	TradeTimeType (*CheckTimeStatus)(E15_StrategyBundle * bundle,const MarketDepthBase2 *base); //

    MarketDepthFull * (*CacheDepth)(E15_StrategyBundle * bundle,MarketDepthFull * depth ,int max_cache);
    MarketDepthFull * (*DepthCacheAt)(E15_StrategyBundle * bundle,int index);
	
}Strategy_Api;

typedef struct E15_StrategyInitInfo
{
	E15_StrategyBundle * bundle;
	E15_StrategyTradeItem * first_pos;
	DiaTypeMap * dia_driver;
	strategy_lua_cache *cache;
	int 			level_cnt;
	union
	{
		StrategyRuntimeData * run_data;
		StrategyLevelData	 ** level;
	};
}E15_StrategyInitInfo;

typedef struct E15_TradeUserBaseInfo
{
	int index; //多用户情况下，该用户的序号
	const E15_Id * uuid;
	const char * broker_id;
	const char * username;
	const char * account;
	const char * broker_name;

	const char * apiname; //ctp/simnow/rhzg/ESS/ ...
	long long    capital; //初始资金

	double		 Equity;	//当前权益
	double		 Margin;	//保证金占用
	double	 	 profit;	//当日平盈
	double	     charge;	//当日手续费

	double		 PositionProfit; //持仓盈亏
	double 		money;			//动态权益
	double 		FrozenMoney;	//冻结资金
	struct{
		double   total;			//逐笔盈利
		double   settlement;		//逐日
	}PosProfit;//持仓盈亏
	union
	{
		int		status; //在线，离线
		int 	login_ok;
	};
	long 	magnification;
	const char * trade_addr;
	const char * quote_addr;
	unsigned long tradingDay;
}E15_TradeUserBaseInfo;
         
typedef struct E15_TradeRecord E15_TradeRecord;
typedef struct E15_TradeLimit E15_TradeLimit;
         
typedef struct E15_TradeUserData
{
	const E15_TradeUserBaseInfo * info;
	E15_Log * log;
	E15_TradeRecord  			* history; // 交易记录
	E15_TradeLimit 				* limit;	//开仓限制信息
}E15_TradeUserData;

typedef struct E15_TradeUser
{
    void * vtable;
    E15_TradeUserData * data;
}E15_TradeUser;

typedef struct E15_TradeUserApi 
{
	//对于套利，单独给个标志
	void (*OpenTask)(E15_TradeUser* user,E15_QIF_Instrument * ins,const TradeUUID2 * uuid,long long order_price,int direct,int volume,int mode) ;
	void (*CloseTask)(E15_TradeUser* user,E15_QIF_Instrument * ins,const TradeUUID2 * uuid,long long order_price ,int vol ,int trade_mode ) ; //整个任务平仓
	void (*RemoveTask)(E15_TradeUser* user,E15_QIF_Instrument * ins,const TradeUUID2 * uuid); //强制移除已经无效的任务(被第三方平仓后仓位不存在等情况)

	//更改挂单价格(撤单，重挂)
	void (*ChangeOpenPrice)(E15_TradeUser* user,E15_QIF_Instrument * ins,const TradeUUID2 * uuid,long long order_price) ;
	//所有未平仓的部分都需要重新挂单(先撤，再挂)
	void (*ChangeClosePrice)(E15_TradeUser* user,E15_QIF_Instrument * ins,const TradeUUID2 * uuid,long long order_price) ;

	//撤销开仓单
	void (*CancelOpen)(E15_TradeUser* user,E15_QIF_Instrument * ins,const TradeUUID2 * uuid) ;
	//撤销所有平仓挂单
	void (*CancelClose)(E15_TradeUser* user,E15_QIF_Instrument * ins,const TradeUUID2 * uuid);

	void (*ClearTask)(E15_TradeUser* user) ; //所有任务
	void (*ClearPos)(E15_TradeUser* user);	//所有持仓

	void (*ReqSyncTimer)(E15_TradeUser* user,int ExchangeId,long ms );
	void (*ReqHighSpeedDriver)(E15_TradeUser* user,int ExchangeId,int working );

	//与策略无关，纯粹的账户开平仓
	void (*Open)(E15_TradeUser* user, const char * ins,long long order_price,int direct,int volume,int mode);
	void (*Close)(E15_TradeUser* user,const char * ins,long long order_price,int direct,int volume,int mode);
         
	//查询显示类API接口
	void (*PrintRate)(E15_TradeUser* user,const char * id );
	void (*SetInitMoney)(E15_TradeUser* user,double m);
	void (*CancelOrder)(E15_TradeUser* user,const char * ins,E15_String * sys_order_id); //撤单
	const InstrumentTradeInfoByUser * (*GetInstrumentInfo)(E15_TradeUser* user,const char * ins);
	//银期转帐
	void (*Bank2Future)(E15_TradeUser* user,long money);
	void (*Future2Bank)(E15_TradeUser* user,long money) ;
}E15_TradeUserApi;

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

typedef struct Data_Msg
{
	DiaItem * di;
	const MarketDepthFull * depth;
	const DepthMinBlockData * min_block;
	union 
	{
		/* data */
		int history_flag;
		int enable_flag;
		int flag;
	};
}Data_Msg;

typedef struct Init_Msg
{
	DiaTypeMap * dia_driver;
	E15_StrategyTradeItem * first_pos;
	int level_cnt;
}Init_Msg;

typedef struct Trade_Msg
{
	E15_TradeUser * user;
	const TradeTaskStatus * pos;
	const TradeUUID2 * uuid;
	const E15_Id * id;
	long long price;
	int Trade_Volume;
	unsigned int tradingDay;
}Trade_Msg;

typedef struct Exchange_Msg
{
	E15_TradeUser * user;
	ExchangeTimeStamp * sync_time;
}Exchange_Msg;

typedef struct StrategyScriptApi
{
	unsigned long strategy_id;
    Strategy_Api * strategy;
    E15_TradeUserApi * user;
    struct E15_db_data * db;
}StrategyScriptApi;

typedef struct Strategy_Msg
{
	StrategyScriptApi * api;
	E15_StrategyBundle * bundle;
	union
	{
		StrategyRuntimeData * run_data;
		StrategyLevelData	 ** level;
	};
	Init_Msg     init;
	Data_Msg	 data;
	Trade_Msg    trade;
	Exchange_Msg exchange;
	E15_String  * s;
	E15_String  * stack;
}Strategy_Msg;

typedef struct E15_strategy_info
{
	StrategyScriptApi * api;
    DiaTypeMap * dia_map;
    E15_String * name;
    E15_String * desc;
    E15_Value * levels;//级别
    int         level_cnt; //
    long        trade_obj_cnt;
}E15_strategy_info;

]]
