#from ffi_helper import ffi
from ffi_dia import ffi
import ffi_db

ffi.cdef("""

typedef struct ExchangeTimeStamp
{
    const char * exchange;        //交易所
    union
    {
        struct
        {
            unsigned int timeStamp;     //hhmiss
            unsigned int TradingDay;    //交易日
        };
        long long day_time;
        E15_StockDataUUID  suid;
    };
    long                     diff;              //本地时间与服务器时间差值ms
}ExchangeTimeStamp;

typedef struct
{
    struct
    {
        unsigned int buy;    //多仓成交
        unsigned int sell;    //空仓成交
    }total; //总成交
    struct
    {
        int buy;    //多仓成交
        int sell;    //空仓成交
    }plugin;        //插件成交

    struct
    {
        long long buy;        //多仓平盈
        long long sell;        //空仓平盈
        long long charge;    //当日手续费
    }profit;
}TradeStatistic;

typedef struct HistoryPositionInfo
{
    long long         buy_price;//多仓平均价
    int              volume_buy;//多仓总量

    long long         sell_price;//空仓平均价
    int              volume_sell;//空仓总量
}HistoryPositionInfo;

typedef struct
{
    //持仓
    struct
    {
        int buy;        //多仓头寸
        int sell;       //空仓头寸
    }volume; //当前持仓数量
    HistoryPositionInfo pre;    //昨仓
    HistoryPositionInfo today;    //今仓
    //已平仓
    struct
    {
        int buy;        //多仓头寸
        int sell;       //空仓头寸
    }close_total; //当日平仓数量
    //盈利
    struct
    {
        long long buy;        //多头平盈
        long long sell;        //空头平盈
        long long charge;    //手续费
    }profit;
    void * callback;
}TradePosition;

typedef struct
{//用户在该合约上的特殊参数
    int cancel_index;         //撤单次数
    const TradePosition * pos;    //持仓信息
    long long    LongMarginRatio;    //保证金率
    long long    ShortMarginRatio;
    const E15_QIF_Charge *charge;        //手续费
}InstrumentTradeInfoByUser;

typedef enum 
{
    TradeTimeType_Invalid = -1,//不在指定的时间范围，不能开仓，已有仓位可以按照自己的需求进行平仓
    TradeTimeType_NoOpen = 0,
    TradeTimeType_Open,    //可以开平仓
}TradeTimeType;

typedef struct TradeTimeRange
{
    unsigned int begin;    //开始交易时间
    unsigned int end;    //结束开仓时间
    unsigned int close;    //强制平仓时间
}TradeTimeRange;

typedef struct StrategyTradeTimeInfo
{
    TradeTimeType current_state;
    const TradeTimeRange * current;    //该合约当前的时间价状态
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
        short sell;    //合约级别限制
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
        StrategyTradeDisableOpen     * user;
    }disable;
}StrategyTradeLimit;

typedef struct E15_StrategySignal
{
    E15_Id        signal_id;    //信号源的编号，当开仓处理完成后，回调时回传给策略
    long long     order_price;    //下单价格,0表示由交易系统根据对手价下单(可能加跳)
    long long       strategy_price; //策略理论无滑点时的成交价格
    long long     stop_price;    //止损价格 价格 *10000，当该值<=0时, 不处理,当策略服务器异常时，由交易系统强制止损的触发价格
    unsigned int    volume;        //数量,该值为0时，由交易系统根据用户配置决定交易数量
    unsigned short  multi;        //交易头寸倍率 ，当volume为0时才有效，最小为1，其他则按(multi)* 底仓量下单
    char        trade_mode;    //交易模式：0：不成即撤，1：挂单，2：
    char        Direct;     //开仓方向
    int        reason;        //开平仓触发原因代码
    //当需要在图上显示买卖点时，下面数据必须给出对应的值
    E15_StockDataUUID tick_seq;    //信号对应的行情时点（可以用来核对行情以及在看盘软件上显示买卖点）
    E15_StockDataUUID dia_seq;    //信号对应的图表元素，用来在看盘软件上显示买卖信号。
}E15_StrategySignal;

typedef struct strategy_cache
{
    E15_Value  * v1; //常用的变量，方便脚本调用
    E15_Value  * v2; //常用的变量，方便脚本调用
    E15_String * s1; //常用的变量，方便脚本调用 
    E15_String * s2; //常用的变量，方便脚本调用
    E15_StringArray * sa1;
    E15_StringArray * sa2;
}strategy_cache;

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
    E15_StrategyBundle * dominant;     //当前主力合约,该值可能为空
    E15_StrategyBundle * minor;     //当前次主力合约,该值可能为空
}ProductBundleMember;

typedef struct E15_Strategy_ProductGroupInfo
{
    const char * name;
    unsigned long hash;
    unsigned int vol;    //头寸配置，保证交易的均衡
    struct
    {
        int group;    //组内限制
        int ins;    //单合约限制
    }trade_limit;//裸头寸限制
    //组内的合约信息
    ProductBundleMember **products;
    int product_cnt;

    int bundle_pos;
}E15_Strategy_ProductGroupInfo;

typedef struct E15_StrategyPuginGroupInfo
{
    unsigned long buy;        //多单份额
    unsigned long sell;    //空单份额
}E15_StrategyPuginGroupInfo;

typedef struct E15_StrategyProductVolume
{
    unsigned long buy;        //多单份额
    unsigned long sell;    //空单份额
}E15_StrategyProductVolume;

typedef struct E15_StrategyProductGroup //策略的产品组，
{
    const E15_Strategy_ProductGroupInfo * info;
    E15_StrategyPuginGroupInfo * plugin_data;    //组内的多空份额,用于做头寸管理
    const E15_StrategyProductVolume * total;  //全部品种的多空份额
    const ProductBundleMember *  product_bundle;
}E15_StrategyProductGroup;

typedef struct E15_StrategyBundle
{
    void * vtable;
    E15_QIF_Instrument * ins;
    const InstrumentTradeInfoByUser    * trade;//用户交易相关信息
    const StrategyTradeLimit *trade_limit;
    E15_StrategyProductGroup * group;     //对应的产品组
    int group_index;                    //组内编号
	struct
	{
		E15_Value * product;
		E15_Value * ins;
	}params;
}E15_StrategyBundle;

typedef struct E15_StrategyTradeItem 
{
    E15_Object qi;
    E15_Id          id;
    const char * ins_id;
    TradeTaskRequest2 * req2;

    E15_String msg; //打印输出信息,减少格式化操作消耗
    E15_String uuid_fmt; //打印输出信息,减少格式化操作消耗

    E15_String * req_str;
    E15_QIF_Instrument *ins;
    E15_Id        signal_id;
    TradeUUID2  raw_uuid;
    long hash;
}E15_StrategyTradeItem;

typedef struct StrategyLevelData  StrategyLevelData;
typedef struct StrategyRuntimeData StrategyRuntimeData;

typedef struct E15_strategy_trade_item
{
    E15_Id                  *id;
    TradeUUID2      *uuid; //
    E15_StrategySignal      *sig;
}E15_strategy_trade_item;

typedef struct E15_strategy_trade
{
    E15_strategy_trade_item **buy;
    E15_strategy_trade_item **sell;
    const int cnt;
}E15_strategy_trade;
         
typedef struct DiaKlinePriceItem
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

		long long nVolume;		//总成交量
		long long nTurnover;		//总成交额
		long long OpenInterest;	//持仓量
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
    void  (*CancelOpen)(E15_StrategyBundle * bundle,E15_Id * open_id,const TradeUUID2 *uuid,E15_StrategyTradeItem * pos );
    void (*CancelClose)(E15_StrategyBundle * bundle,E15_Id * open_id,const TradeUUID2 *uuid,E15_StrategyTradeItem * pos ) ;
    void (*ChangeOpenPrice)(E15_StrategyBundle * bundle,E15_Id * open_id,const TradeUUID2 * uuid,long long order_price,E15_StrategyTradeItem * pos ) ;
    void (*ChangeClosePrice)(E15_StrategyBundle * bundle,E15_Id * open_id,const TradeUUID2 * uuid,long long order_price,E15_StrategyTradeItem * pos) ;
    int (*IsDisableOpen)(E15_StrategyBundle * bundle,int Direct, int level,unsigned int overweight);
    const char * (*GetIdentify)(E15_StrategyBundle * bundle);
    void (*Open2)(E15_StrategyBundle * bundle,long long order_price,int direct,int volume);     //对价开仓，不关心任务，无关联平仓，
    void (*Close2)(E15_StrategyBundle * bundle,long long order_price,int direct,int volume);    //对价平仓，不关心任务
    void (*Notify)(E15_StrategyBundle * bundle,const char  * json,long json_len);     //插件向admin发送一些配置信息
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
    TradeTimeType (*CheckTimeStatus)(E15_StrategyBundle * bundle,const MarketDepthBase2 *base);
    
    MarketDepthFull * (*CacheDepth)(E15_StrategyBundle * bundle,MarketDepthFull * depth ,int max_cache);
    MarketDepthFull * (*DepthCacheAt)(E15_StrategyBundle * bundle,int index);
}Strategy_Api;

typedef struct E15_StrategyInitInfo
{
    E15_StrategyBundle * bundle;
    E15_StrategyTradeItem * first_pos;
    DiaTypeMap * dia_driver;
    strategy_cache *cache;
    int             level_cnt;
	union
	{
		StrategyRuntimeData * run_data;
		StrategyLevelData	 ** level;
	};
}E15_StrategyInitInfo;

typedef struct E15_StrategyDominant
{
    E15_StrategyBundle * bundle;
    int flag;
}E15_StrategyDominant;
         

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
    const DepthMinBlockData *min_block;
    union 
    {
        /* data */
        int history_flag;
        int enable_flag;
        int flag;
        int status;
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

typedef struct StrategyRuntimeData  StrategyRuntimeData;
         
typedef struct StrategyScriptApi
{
    unsigned long strategy_id;
    Strategy_Api * strategy;
    E15_TradeUserApi * user;
    E15_db_data * db;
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
    Data_Msg     data;
    Trade_Msg    trade;
    Exchange_Msg exchange;
    E15_String  * s;
    
}Strategy_Msg;

typedef Strategy_Msg app_msg_data;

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

""")

class E15_StrategyPlugin:
    def __init__(self,name):
        self.name = name
    
    def OnDepth(self,data): # data 是一个Strategy_Msg对象
        pass
    def OnDia(self,data): # data 是一个Strategy_Msg对象
        pass
    def OnInsRemove(self,data): # data 是一个 E15_StrategyBundle 对象
        pass
    def Enable(self,data): # data 是一个 E15_StrategyDominant 对象
        pass
    def OnInit(self,data): # data 是一个 E15_StrategyInitInfo 对象
        pass
    def OnReInit(self,data): # data 是一个 E15_StrategyInitInfo 对象
        pass

    def DeInit(self,data): # data 是一个 E15_StrategyInitInfo 对象
        pass
    def OnCmd(self,data): # data 是一个 E15_String 对象
        pass

    def SetThread(self,data): # data 是一个 E15_StrategyBundle 对象
        pass

    def OnLoginOk(self):
        pass
    #撤单
    def OnCancel():
        pass

    #持仓信息变更
    def OnPositionChange():
        return 0

    #开仓失败
    def OnOpenFailed():
        return 1

    #开仓成交
    def OnOpenTrade(self,helper):
        return 1

    #平仓成交
    def OnCloseFailed():
        return 1
    #开仓完成
    def OnOpenFinish():
        return 1
    #任务完成
    def OnTaskFinish(self,helper):
        return 1

    #开盘
    def OnOpenQuotation():
        return 1

    #收盘
    def OnCloseQuotation():
        return 1

    #交易所时间
    def OnExchangerTime():
        return 1

    #交易所时间同步定时器
    def OnSyncTimer():
        return 1

    #高速定时器驱动
    def OnHighSpeedDriver():
        pass
