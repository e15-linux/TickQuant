#from ffi_helper import ffi
from ffi_e15_cxx import ffi

ffi.cdef("""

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

//笔的扩展数据,形成笔的3根K线(合并后 ) 的价格数据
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
        long long price_max;
        long long price_min;        short red_blue;//-1阴线;1阳线,0十字星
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
    int trend;    //趋势,上升或者下降的序号
    int accelerate;    //加速度
    int gradient; //斜率
    long long top_value;//极值（对于有0轴的数据）
    long long area; //面积
}  DiaTrend;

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
        long long price;
        int distance;//距离第一个点的k线数量
    }point[5]; //5个参考点

    struct
    {
        long long price;
        int distance;//距离第一个点的k线数量
    }end[2];

    long long top;
    long long bottom;

} DiaTriangle;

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
        long long price_max;
        long long price_min;
        long long avg; //对应均线的值
        long long dea; //对应macd
    }left,middle,right;

    long long middle_left;    //left 距离middle的距离
    long long middle_right; //right 距离middle的距离
    long long height;
    long long top;
    long long bottom;
    long long height_left;
    long long height_right;

    long long kline_max;    //最大振幅
    long long kline_avg;//平均振幅
}  DiaAvgTriangle;

typedef struct PriceInfo
{
    long long     value;
    unsigned int     volume;
}  PriceInfo;

typedef struct MarketBidAsk
{
    long long  Bid;//10档买,原始价格*10000
    long long  Ask;//10档卖,原始价格*10000,
    unsigned int  BidVolume;
    unsigned int  AskVolume;
} MarketBidAsk;

typedef struct MarketDepthDyn
{//日内每tick不同
    long long        AveragePrice;    //今日平均价格
    long long        HighestPrice;     //最高价
    long long        LowestPrice;     //最低价
    long long        UpperLimitPrice;//涨停板价(对于数字货币是按节计算，日内会改变)
    long long        LowerLimitPrice; //跌停板价(对于数字货币是按节计算，日内会改变)
}  MarketDepthDyn;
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
    long long         nPrice;//'价格，单位1/10000',即原始价格*10000，避免后续浮点计算
    long long         iVolume;  //成交总量
    long long         iTurnover;//成交总金额，原始价格*10000，避免后续浮点计算
    MarketBidAsk bid_ask;
    long long      AveragePrice; //平均价
    unsigned int OpenInterest;        //当前持仓量
    unsigned int price_amplification; //价格放大系数(目前默认为10000)

    MarketDepthDyn dyn;
}  MarketDepthBase2;

typedef struct DepthDelta
{
    long long money;
    long long pos;    //持仓变化
    long long vol;    //成交量变化
    int bid;    //主动买量(按ask成交)
    int ask;    //主动卖量(按bid成交)
    int    turnover;    //换手
    int open_close;        //双开 or 双平 (与pos对应)
    struct
    {
        int bid;
        int ask;
    }cancel; //撤单
}  DepthDelta;

typedef struct MarketDepthFix
{//日内始终不变
    long long        PreClose; //昨收盘价格
    long long        OpenPrice; //今开盘价
    long long      PreOpenInterest; //昨持仓量
    long long        PreSettlementPrice;    //昨结算价
    long long        SettlementPrice;    //今天结算价
} MarketDepthFix;

typedef struct MarketDepthData2
{
    MarketDepthBase2     base;
    MarketDepthFix         fix;
    //MarketBidAsk        bid_ask[]; //一共n档买卖，第一档买卖放在base中了
} MarketDepthData2;

typedef struct MarketDepthFull
{
    MarketDepthBase2 *base;
    MarketDepthFix     *fix;
    long long           bid_ask_cnt;//后边多档买卖
    MarketBidAsk     *bid_ask; //一共n档买卖，第一档买卖放在base中了
}  MarketDepthFull;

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
                    unsigned int        src; //请求者身份id
                    unsigned int         strategy; //策略编号
                };
                long long strategy_user;
            };

            union
            {
                struct
                {
                    unsigned int         time;    //hhmissmss
                    unsigned int         date;    //yyyymmdd
                };
                long long day_time;
                E15_StockDataUUID  suid;
            };
            union
            {
                struct
                {
                    unsigned int          seq;        //开仓流水号
                    union
                    {
                        struct
                        {
                            unsigned char        overweight; //加仓标志，//0为底仓，非0加仓的编号
                            char                 Direct;     //开仓方向
                            unsigned char        level;        //开仓级别
                            unsigned char        subpolicy;    //子策略
                        };
                        unsigned int type;
                    };

                };
                long long trade;
            };
        };

        long long id_arr[3]; //方便map操作
    };
} TradeUUID2;

typedef struct TradeTaskRequest2
{
    int            version;        //接口版本号
    TradeUUID2    uuid;        //任务请求ID
    long long     order_price;        //下单价格
    long long   strategy_price; //策略理论无滑点时的成交价格
    long long     stop_price;//止损价格 价格 *10000，当该值<=0时, 不处理,当策略服务器异常时，由交易系统强制止损的触发价格
    union
    {
        struct
        {
            unsigned int day;    //请求对应的行情时间点(交易日)
            unsigned int time;
        };
        E15_StockDataUUID tick_seq;
    };
    E15_StockDataUUID dia_seq;

    //以下参数在平仓时不需要（不支持分段平仓,避免头寸匹配问题）
    unsigned int magnification;  //价格放大倍数 (默认*10000 )，某些合约可能乘1000000,避免出现浮点运算以及价格偏差
    unsigned int volume;    //数量,该值为0时，由交易系统决定交易数量
    unsigned short multi;    //交易头寸倍率 0为底仓，其他则按(multi+1)* 底仓量下单
    char        trade_mode;    //交易模式：0：不成即撤，1：挂单，2：立即对价成交
    char        Direct;     //开仓方向 < 0 空单 > 0 多单，开仓不能为0
    int            reason;        //开平仓触发原因代码
    unsigned int close_index; //平仓序号（1个任务可以多次平仓，如果需要挂撤单，则用该index区分）
    //char  description[] //开仓描述信息（用来记录某些信息）

    struct
    {    //方便某些不存合约信息的程序计算盈亏
        long long price_tick;
        long long Multiple;
    };
    E15_Id req_task_id; //请求者对任务的编号
    E15_Id userid; //多用户系统下，交易服务器对用户的编号，h=-1,l=0，表示广播给所有用户
//    char username[]; //用户名称，
}  TradeTaskRequest2;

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
    E15_InstrumentMasterFlag_nothing = 0,    //普通合约
    E15_InstrumentMasterFlag_master,        //主力合约
    E15_InstrumentMasterFlag_slave,            //次主力
}E15_InstrumentMasterFlag;

//交易所ID
typedef enum
{
    Exchange_UNKNOWN = -1,
    //国内期货
    FUTURE_CN_CFFEX ,    //中金
    FUTURE_CN_SHFE ,    //上期
    FUTURE_CN_DCE ,    //大连
    FUTURE_CN_CZCE ,    //郑商
    FUTURE_CN_INE ,    //能源
    FUTURE_CN_GFEX ,    //广期

    STOCK_CN_SH = 50,    //上交所
    STOCK_CN_SZ ,    //深交所

    FUTURE_BTC_BITMEX = 100,
    FUTURE_BTC_OKEX ,

    //香港
    FUTURE_HK_    = 1000,
    FUTURE_HK_HKFE,

    //美国
    FUTURE_UN_CME = 2000,    //芝加哥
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

typedef struct InstrumentBaseInfo
{
    const char * id;
    const char * name;            //合约名称，
    unsigned int OpenDate;        //合约开启日期
    unsigned int ExpireDate;    //合约过期日
    unsigned int StartDelivDate;// 交割日期
    union
    {
        unsigned int day_min;        //行情数据的最小日期
        unsigned int begin;
    };
    union
    {
        unsigned int day_max;        //行情数据的最大日期
        unsigned int end;
    };

    union
    {
        unsigned int order_limit;
        unsigned int MaxLimitOrderVolume;
    };

    long    LongMarginRatio;    //保证金
    long    ShortMarginRatio;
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
                unsigned char is_virtual;    //虚拟的主力连续
                unsigned char mc;            //主力连续标志
            };

        };
        int flags;
    };
    const char * nick_id;
    const char * UnderlyingInstrID;
} InstrumentBaseInfo;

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
    long long     price_tick;
    long long     Multiple;
    long long     magnification;//价格放大系数
    int           rounded; //小数点位数
    union
    {
        int type;
        E15_InstrumentType    type_e;//
    };
    char status;    //交易状态
    union
    {
        E15_ExchangeId     exchange_id;    //交易所ID
        E15_ExchangeId     market;            //同名，兼容旧代码
        E15_ExchangeId     exchange_type;    //同名，兼容旧代码
    };

    char close_today_flag;//是否需要对平仓进行今昨处理
    char is_trading;///
}  ProductBaseInfo;

typedef struct E15_QIF_Charge
{
    unsigned int    day; //手续费查询日期(交易日)
    long long fix;            //固定手续费
    long long dyn;            //动态手续费(按比例)
    long long open_dyn;        //开仓手续费
    long long open_fix;        //开仓手续费(固定)
    long long close_dyn;    //平仓手续费(万分比的10000倍)，避免浮点运算
    long long close_fix;    //平仓固定手续费,金额的10000倍，避免浮点运算
    long long close_today_dyn;    //平今手续费(万分比的10000倍)，避免浮点运算
    long long close_today_fix;    //平今固定手续费,金额的10000倍，避免浮点运算
} E15_QIF_Charge;

typedef struct E15_ContractInfo
{
    const InstrumentBaseInfo *base;
    const ProductBaseInfo * product;
    unsigned int open_time;        //开盘时间,暂时未用
    unsigned int close_time;    //收盘时间

    E15_QIF_Charge charge;        //手续费
    union
    {
        unsigned long hash; //hash值
        char reserver[256];//其他保留数据
    };
} E15_ContractInfo;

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

    int               _state; //0初始，1，修改中，2：完整，不再更改,-1,废弃
    int              _type;        //tag的类型
    long long       _value;    //默认情况都有这几个数据
    long long       _pv_total;
    long long          _volume_total;
    long long       _pv_tick;
    unsigned int  _volume_tick;
    unsigned int  OpenInterest;//持仓量
    unsigned int  _trade_date;//交易日期
    unsigned int    _time; //对应数据最新的行情时间（相对于交易发生日期的时间）
} DiaDataBase;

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
    short         _state;    //状态，用来控制是否最终状态，0为正式状态，>0为中间状态，-1,废弃
    short         _type;        //tag的类型<0,=0,>0
    int             _param;    //其他参数，暂时未用，保留,0
    union
    {
            long long      _value;
            long long      _value_arr[10];    
    };
    int            _value_cnt; //默认只有1个值，最多可有10个值，用来绘制区间的图
}  DiaTagBase;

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
/*    //缠论的K线合并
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
        long long kinetic;    //动能
        double money_flow;
    };
    union
    {
        unsigned int time; //持续的时间
        unsigned int tick; //tick发生次数
    };
    long long    ATR;
    unsigned int av_tick;//平均每tick的交易量

} DiaKline;

""",packed=True)

ffi.cdef("""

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
    E15_QIF_Instrument * ins;    //虚拟出来的套利合约 price = ins_a - ins_b;
    E15_QIF_Instrument * a;        //主合约
    E15_QIF_Instrument * b;        //套利合约的其中次合约

    int vol_a;    //合约的配比
    int vol_b;  //合约的配比
}E15_QIF_Arbitrage;

typedef struct DiaTypeMap DiaTypeMap;

typedef struct E15_QIF_Product
{
    E15_Object qi;
    E15_Id uuid;
    const char * id;
    ProductBaseInfo base;

    E15_Queue *         instruments;
    E15_QIF_Instrument  * master;//主连

    E15_QIF_Charge     *    charge;
}E15_QIF_Product;

typedef struct E15_QIF_Instrument 
{
    E15_Object qi;
    E15_Id uuid;
    //方便访问
    const char * id;        //原始合约id
    const char * nick_id;    //对外的ID,外盘id相互映射
    const char * pid;        //product id;

    E15_ContractInfo *info;
    E15_QIF_Charge  * charge;
    E15_QIF_Product * product;     //对应的产品信息

    E15_QIF_DepthData *      depth_data;
    const MarketDepthData2 * depth;     //最新合约价格信息
    const MarketDepthData2 * pre_tick;  //前一个tick的价格信息
    const DepthDelta       * delta;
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
            char print_flag;    //是否显示价格
        };
        int flags;
    };
    unsigned int index_in_prodoct; //产品内排序
    int cancel_index;     //撤单次数
    int disable_open;    //禁止开仓

    E15_StockDataUUID time_status_id ;
    E15_QIF_Arbitrage * ar_info;//套利合约，对应的套利合约信息
    E15_Queue * ar_ref;            //普通合约，归属于哪些套利合约(E15_QIF_ArbitrageRef)
    long long price_ar;            //套利参考价格（）
    unsigned int hash;
}E15_QIF_Instrument;

typedef struct DiaType
{
    unsigned int parent_index; //主数据的顺序,从1开始，如果为0，则自己为主数据，否则为tag
    unsigned int type_index; //该数据的顺序，在类型下从1开始，

    long            param;        //数据级别,如5,10,30,60等
    const char *  name;        //数据名称,如秒，小时，分钟，天
    const char *  class_name;    //处理器,如k线
    short        parent_relation; //标签与主数据的关系（0：混合（绘制时在同一个图上）1：附加：时序相同，位置独立）
}DiaType;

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
        DiaTagBase     * tag;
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

""")
