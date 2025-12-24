#ifndef __E15_Strategy_H
#define __E15_Strategy_H

#ifdef E15_Strategy_export
        #ifndef E15_Strategy_API
                #ifdef WIN32
                        #define E15_Strategy_API __declspec(dllexport)
                #else
                        #define E15_Strategy_API __attribute__((visibility("default")))
                #endif
        #endif
#else
        #ifndef E15_Strategy_API
                #ifdef WIN32
                        #define E15_Strategy_API __declspec(dllimport)
                #else
                        #define E15_Strategy_API
                #endif
        #endif
#endif


#include "instrument_mgr.h"
#include "stock_data.h"
#include "DiaTypeMap.h"

class E15_Dispatch;

class E15_StrategySignal
{
public:
	E15_Id		signal_id;		//信号源的编号，当开仓处理完成后，回调时回传给策略
	long long 	order_price;	//下单价格,0表示由交易系统根据对手价下单(可能加跳)
	long long   strategy_price; //策略理论无滑点时的成交价格
	long long 	stop_price;		//止损价格 价格 *10000，当该值<=0时, 不处理,当策略服务器异常时，由交易系统强制止损的触发价格
	unsigned int volume;		//数量,该值为0时，由交易系统根据用户配置决定交易数量
	unsigned short multi;		//交易头寸倍率 ，当volume为0时才有效，最小为1，其他则按(multi)* 底仓量下单
	char		trade_mode;		//交易模式：0：不成即撤，1：挂单，2：
	char		Direct; 		//开仓方向
	int			reason;			//开平仓触发原因代码
	//当需要在图上显示买卖点时，下面数据必须给出对应的值
	E15_StockDataUUID tick_seq;	//信号对应的行情时点（可以用来核对行情以及在看盘软件上显示买卖点）
	E15_StockDataUUID dia_seq;	//信号对应的图表元素，用来在看盘软件上显示买卖信号。
public:
	E15_StrategySignal()
	{
		Reset();
	}
	void Reset()
	{
		order_price = 0;
		strategy_price = 0;
		stop_price = 0;
		volume = 0;
		multi = 0;
		trade_mode = 0;
		Direct = 0;
		reason = 0;
		tick_seq.uuid = 0;
		dia_seq.uuid = 0;
	}
};

class E15_Strategy_API E15_StrategyTradeItem : public E15_QueueItem
{
public:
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
protected:
	E15_StrategyTradeItem()
	{
	}
	virtual ~E15_StrategyTradeItem(){}

};

class E15_StrategyBundle;
class E15_StrategyPlugin;
class E15_StrategyModule;

//策略
class E15_Strategy_API E15_StrategyTriger
{
public:
	//signal_id为信号源对该信号的内部编号,返回值非0表示成功，0失败,dt为开仓对应的数据类型，用于绘制
	virtual E15_Id OpenTask(E15_StrategyBundle * bundle,const TradeUUID2	*uuid,const E15_StrategySignal * info,DiaType * dt = 0,E15_StrategyTradeItem * pos = 0) = 0;
	virtual int  CloseTask(E15_StrategyBundle * bundle,E15_Id * open_id,const TradeUUID2	*uuid,const E15_StrategySignal * info,DiaType * dt = 0,E15_StrategyTradeItem * pos = 0) = 0; //返回1，立即清理pos,返回0，继续保留，等待后续的任务结束信号

	virtual unsigned int Close(E15_StrategyBundle * bundle,E15_Id * open_id,const TradeUUID2 * uuid,long long order_price,int volume,int mode,E15_StrategyTradeItem * pos = 0) = 0;
	//撤销开仓单
	virtual void  CancelOpen(E15_StrategyBundle * bundle,E15_Id * open_id,const TradeUUID2*uuid,E15_StrategyTradeItem * pos = 0) = 0;
	//撤销所有平仓挂单
	virtual void CancelClose(E15_StrategyBundle * ins,E15_Id * open_id,const TradeUUID2 * uuid,E15_StrategyTradeItem * pos = 0) = 0;

	//更改挂单价格(撤单，重挂)
	virtual void ChangeOpenPrice(E15_StrategyBundle * ins,E15_Id * open_id,const TradeUUID2 * uuid,long long order_price,E15_StrategyTradeItem * pos = 0) = 0;
	//所有未平仓的部分都需要重新挂单(先撤，再挂)
	virtual void ChangeClosePrice(E15_StrategyBundle * ins,E15_Id * open_id,const TradeUUID2 * uuid,long long order_price,E15_StrategyTradeItem * pos = 0) = 0;

	virtual int IsDisableOpen(E15_StrategyBundle * bundle,int Direct, unsigned int overweight){return 0;}//需要提前判断时
	virtual int IsDisableOpen(E15_StrategyBundle * bundle,const TradeUUID2 * uuid){return 0;};//开仓时判断

	virtual const char * GetIdentify() = 0;
	virtual void Printf(int level,const char * fmt,...){};

	virtual void NeedChange(E15_StrategyModule * m,E15_StrategyBundle * bundle,int flag ){};

	virtual void Open(E15_StrategyBundle * bundle,long long order_price,int direct,int volume) = 0;	//对价开仓，不关心任务，无关联平仓，
	virtual void Close(E15_StrategyBundle * bundle,long long order_price,int direct,int volume) = 0;	//对价平仓，不关心任务
	virtual void Notify(E15_StrategyBundle * bundle,const char  * json,long json_len) = 0;	//插件向admin发送一些配置信息
	
	virtual int IsBackTest(){return 0;}
	//E15_Id * mark_uuid ,h = dia_type,l :seq 
	virtual void MarkInfo(E15_StrategyBundle * bundle,DiaMarkInfo * info,const char  * json,long json_len){};	//显示标记，可以是文字或者线、园、组合图形等
	virtual void MarkInfo(E15_StrategyBundle * bundle,DiaMarkInfo * info,E15_String * json){};
	virtual void MarkInfo(E15_StrategyBundle * bundle,DiaMarkInfo * info,E15_Value * json){}; //mode:0删除，1新增，2：修改,record，是否需要记录
	virtual void OnTestFinish(E15_StrategyBundle * bundle){};
	virtual void OnBusyStatus(E15_StrategyBundle * bundle,unsigned long qc){};//> 4000，调用或者小于1000调用一次，用来控制速度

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

	E15_StrategyPlugin * plugin;
public:
	E15_StrategyTriger() {};
	virtual ~E15_StrategyTriger(){};
};

class E15_TradeUser;
class E15_StrategyCallback;
class InstrumentStrategyInfo;
class StrategyImplement;
class E15_StrategyPluginObj;
class E15_Log;

typedef enum TradeTimeType
{
	TradeTimeType_Invalid = -1,//不在指定的时间范围，不能开仓，已有仓位可以按照自己的需求进行平仓
	TradeTimeType_NoOpen = 0,
	TradeTimeType_Open,	//可以开平仓
}TradeTimeType;

struct TradeTimeRange
{
	unsigned int begin;	//开始交易时间
	unsigned int end;	//结束开仓时间
	unsigned int close;	//强制平仓时间
};

struct StrategyTradeTimeInfo
{
	TradeTimeType current_state;
	const TradeTimeRange * current;	//该合约当前的时间价状态
};

struct StrategyCancelLimit //撤单限制
{
	unsigned int open_limit ;
	unsigned int force_close ; //超过限制平仓
};

union StrategyTradeDisableOpen
{
	struct
	{
		short buy;
		short sell;	//合约级别限制
	};
	int open;
};


struct StrategyTradeLimit
{
	TradeTimeType pre_state;
	const StrategyTradeTimeInfo * time_info;
	const StrategyCancelLimit   * cancel;
	struct
	{
		StrategyTradeDisableOpen     * ins;
		StrategyTradeDisableOpen	 * user;
	}disable;
	class TradeTimeRangeGroup * tg;
};


class E15_Strategy_API ProductBundleMember
{
public:
	int bundle_cnt;//该产品下的所有合约数量
	E15_StrategyBundle **bundles;//该产品下所有合约的信息

	E15_StrategyBundle * dominant; 	//当前主力合约,该值可能为空
	E15_StrategyBundle * minor; 	//当前次主力合约,该值可能为空
public:
	ProductBundleMember();
	virtual ~ProductBundleMember();

};

class E15_StrategyBundle;
struct E15_Strategy_ProductGroupInfo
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
};

struct E15_StrategyProductVolume
{
	unsigned long buy;		//多单份额
	unsigned long sell;	//空单份额
};

class E15_StrategyGroupInfo;

struct E15_StrategyPuginGroupInfo
{
	unsigned long buy;		//多单份额
	unsigned long sell;	//空单份额
	E15_StrategyGroupInfo * data;//自定义
};

struct E15_StrategyProductGroup //策略的产品组，
{
	const E15_Strategy_ProductGroupInfo * info;
	E15_StrategyPuginGroupInfo * plugin_data;	//组内的多空份额,用于做头寸管理
	const E15_StrategyProductVolume * total;  //全部品种的多空份额
	const ProductBundleMember *  product_bundle;
	void * callback;		//策略内部的关联数据
};

class E15_Strategy_API E15_StrategyBundle //策略运行时，信号触发，合约与策略对象的关联
{
public:
	E15_QIF_Instrument * ins;
	const InstrumentTradeInfoByUser	* trade;//用户交易相关信息
	const StrategyTradeLimit *trade_limit;
	E15_StrategyProductGroup * group; 	//对应的产品组
	int group_index;			//组内编号
	struct
	{
		E15_Value * product;
		E15_Value * ins;
	}params;

	int thread_index; //线程编号
	E15_StrategyTriger * triger;
	
	E15_Log * log;//日志输出，保证不同策略输出到不同文件，避免混淆

public:
	virtual void SetData( void * data,void (*del_func)(void *)) = 0;
	virtual void SetThreadHash(long hash) = 0;
	virtual TradeTimeType CheckTimeStatus(const MarketDepthBase2 *base) = 0;

#ifdef E15_Strategy_export
protected:
#else
public:
#endif
	union
	{
		void * triger_cbdata; //当triger回调时，上层可以用此数据进行关联
		E15_StrategyCallback * cbdata;
	};

#ifdef E15_Strategy_export
public:
#else
private:
#endif

	E15_Id id;
	union
	{
		void * data;
		InstrumentStrategyInfo  * info;
		StrategyImplement		* strategy;
	};

protected:
	E15_StrategyPluginObj * plugin;
	long long total_profit;

public:
//	long hash;
	virtual ~E15_StrategyBundle(){};

protected:
	E15_StrategyBundle(){};
	 //特殊处理
	friend class E15_StrategyPosMgr;
	friend class E15_StrategyModuleHelper;
	friend class StrategyHandler;
};

struct E15_StrategyPluginShareData; //自定义共享数据
//插件的接口
class E15_Strategy_API E15_StrategyPlugin
{
public:
	E15_StrategyPlugin(){};
	virtual ~E15_StrategyPlugin(){};

public :
	//默认采用线程 0执行即可
	virtual const char * Name() = 0; //策略名
	virtual const char * Description() = 0; //策略描述
	virtual E15_Value * LevelInfo(DiaTypeMap * dia_driver) = 0; //级别描述，n = "x分钟"

	//初始化订阅数据类型，如果使用默认配置类型，则不做任何操作，返回0即可,否则，将需要的类型添加到map中
	//该函数所有线程逐一执行
	virtual void OnInit(int thd_index , DiaTypeMap * map,const char * conf_str,int thread_cnt){};
	virtual void OnThreadInit(int thd_index, E15_Dispatch * dp){};
	virtual void OnThreadStop(int thd_index){};

	//传递json命令给策略
	//该函数所有线程逐一执行
	virtual int OnCmd( int thd_index,E15_String * cmd ){return 0;};

	//E15_QIF_Instrument * info,对应的user_obj 可以由插件来关联自己的数据
	//合约初始化()
	//返回0表示不需要该合约，返回1表示需要处理该合约
	//attach中存放用户对应的数据

	virtual int OnInit(int thread_index,E15_StrategyBundle * bundle,E15_StrategyTradeItem * first_pos,DiaTypeMap * dia_driver) = 0; //在这里加载策略持仓和行情数据
	virtual int OnReInit(int thread_index,E15_StrategyBundle * bundle,E15_StrategyTradeItem * first_pos,DiaTypeMap * dia_driver) = 0; //在这里加载策略持仓和行情数据

	virtual void DeInit(int thread_index,E15_StrategyBundle * bundle){};

	//行情数据驱动
	virtual void OnDepth(int thread_index,E15_StrategyBundle * bundle,const MarketDepthFull * depth,int history_flag = 0){};
	virtual void OnDepth(int thread_index,E15_StrategyBundle * bundle,const E15_DepthMinBlock * min_block,int history_flag = 0){};

	virtual void OnDia(int thread_index,E15_StrategyBundle * bundle,const MarketDepthFull * depth,DiaItem * tag,int history_flag = 0){};

	//交易行为驱动
	//对于需要根据开盘/收盘信号或者成交结果进行处理的策略
	//该函数所有线程逐一执行
	virtual void OnLoginOk(int thd_index ,E15_TradeUser * user,unsigned int trading_day){};
	virtual void OnUserReady(int thd_index ,E15_TradeUser * user,unsigned int trading_day){};
	//开盘信号
	//该函数所有线程逐一执行
	virtual void OnOpenQuotation(int thd_index ,E15_TradeUser * user,ExchangeTimeStamp * sync_time){};
	//收盘信号
	//该函数所有线程逐一执行
	virtual void OnCloseQuotation(int thd_index ,E15_TradeUser * user,ExchangeTimeStamp * sync_time){};
	//交易所时间信息
	//该函数所有线程逐一执行
	virtual void OnExchangeTime(int thd_index ,E15_TradeUser * user,ExchangeTimeStamp * sync_time ){};//交易所时间同步,diff是本地时间与交易所时间差,ms
	//同步定时器
	//该函数所有线程逐一执行
	virtual void OnSyncTimer(int thd_index ,E15_TradeUser * user,ExchangeTimeStamp * sync_time){};
	//高速交易驱动
	//该函数所有线程逐一执行
	virtual void OnHighSpeedDriver(int thd_index ,E15_TradeUser * user,ExchangeTimeStamp * sync_time){};

	virtual void OnOpenFailed(int thread_index,E15_TradeUser * user,E15_StrategyBundle * bundle,const TradeUUID2 * uuid,const E15_Id * id){};
	//由交易系统回调(成交回报)
	virtual void OnOpenTrade(int thread_index,E15_TradeUser * user,E15_StrategyBundle * bundle,long long price,int Trade_Volume,const TradeTaskStatus * position,const TradeUUID2 * uuid,const E15_Id * id){};
	//当开平仓结束后，系统自动释放任务
	virtual void OnCloseTrade(int thread_index,E15_TradeUser * user,E15_StrategyBundle * bundle,long long price,int Trade_Volume,const TradeTaskStatus * position,const TradeUUID2 * uuid,const E15_Id * id){};

	virtual void OnOpenFinish(int thread_index,E15_TradeUser * user,E15_StrategyBundle * bundle,const TradeTaskStatus * position,const TradeUUID2 * uuid,const E15_Id * id){};
	//当开平仓结束后，系统自动释放任务
	virtual void OnTaskFinish(int thread_index,E15_TradeUser * user,E15_StrategyBundle * bundle,const TradeTaskStatus * position,const TradeUUID2 * uuid,const E15_Id * id){};

	virtual void OnCancel(int thread_index,E15_TradeUser * user,E15_StrategyBundle * bundle,const TradeUUID2 * uuid,const E15_Id * id){};

	virtual int OnPositionChange(int thread_index,E15_TradeUser * user,E15_StrategyBundle * bundle){return 0;}; //profit为当天平盈,返回值非0,表示当前交易日禁止开仓

	virtual void SetThread(int thd_index,E15_StrategyBundle * bundle){};//通过bundle设置合约运行的线程hash,相同的hash值会在同一个线程中处理

	virtual void OnInsRemove(int thread_index,E15_StrategyBundle * bundle){};
	virtual int OnDominantChange(int thread_index,E15_StrategyBundle * bundle){return 0;};
	virtual int Enable(int thread_index,E15_StrategyBundle * bundle,int flag){return 0;};
	//测试结束,方便测试管理
	virtual void OnFinish(int thread_index,E15_StrategyBundle * bundle){};

	virtual void OnInstrumentStatus(int thread_index,E15_StrategyBundle * bundle,int status){};

	long strategy_id;
	E15_StrategyPluginShareData * data;
};

typedef struct E15_StrategyPluginInitInfo
{
	unsigned int strategy_id;
	const char * plugin_dir;
	void (*NotifyJson)(const char * json,int len);
	struct E15_script_glue_api * (*script_glue_by_suffix)(const char * suffix); //获取脚本支持
	void * (*CreateDB)(const void * app_data,int thd_index);
	void (*ReleaseDB)(void * db_data,const void * app_data,int thd_index);
}E15_StrategyPluginInitInfo;


extern "C"
{
	extern E15_Strategy_API E15_StrategyPlugin * Create_E15_StrategyPlugin(E15_StrategyPluginInitInfo * info);
	extern E15_Strategy_API int E15_StrategyInitDiaType(DiaTypeMap * map);
};

#endif
