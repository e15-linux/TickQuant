#ifndef __E15_Trade_H
#define __E15_Trade_H

#ifdef E15_Trade_export
	#ifndef E15_Trade_API
		#ifdef WIN32
			#define E15_Trade_API __declspec(dllexport)
		#else
			#define E15_Trade_API __attribute__((visibility("default")))
		#endif
	#endif
#else
	#ifndef E15_Trade_API
		#ifdef WIN32
			#define E15_Trade_API __declspec(dllimport)
		#else
			#define E15_Trade_API
		#endif
	#endif
#endif

#include "E15_log.h"
#include "E15_queue.h"

#include "stock_data.h"
#include "instrument_mgr.h"
#include "E15_trade_api.h"

class E15_String;

class E15_TradeTriger;
class E15_TradeUserCallback;
//接口

struct E15_TradeUserBaseInfo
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
};

class E15_TradeRecord;
class E15_TradeLimit;


typedef struct E15_TradeUserData
{
	const E15_TradeUserBaseInfo * info;
	E15_Log * log;
	E15_TradeRecord  			* history; // 交易记录
	E15_TradeLimit 				* limit;	//开仓限制信息
	union
	{
		void * callback;
		E15_TradeUserCallback * cb;
	};
}E15_TradeUserData;

class E15_Trade_API E15_TradeUser
{
public:
	E15_TradeUserData * data;
public:
	//与策略无关，纯粹的账户开平仓
	virtual void Open(const char * ins,long long order_price,int direct,int volume,int mode) = 0;
	virtual void Close(const char * ins,long long order_price,int direct,int volume,int mode) = 0;
public:
	//对于套利，单独给个标志
	virtual void OpenTask(E15_QIF_Instrument * ins,const TradeUUID2 * uuid,long long order_price,int direct,int volume,int mode,const E15_Id * id = 0) = 0;
	virtual void CloseTask(E15_QIF_Instrument * ins,const TradeUUID2 * uuid,const E15_Id * user_id = 0,long long order_price = 0,int vol = 0,char trade_mode = 2) = 0; //整个任务平仓
	virtual void RemoveTask(E15_QIF_Instrument * ins,const TradeUUID2 * uuid,const E15_Id * user_id = 0) = 0; //强制移除已经无效的任务(被第三方平仓后仓位不存在等情况)


	virtual unsigned int Close(E15_QIF_Instrument * ins,const TradeUUID2 * uuid,long long order_price,int volume,int mode,const E15_Id * user_id = 0) = 0;
	//更改挂单价格(撤单，重挂)
	virtual void ChangeOpenPrice(E15_QIF_Instrument * ins,const TradeUUID2 * uuid,long long order_price,const E15_Id * user_id = 0) = 0;
	//所有未平仓的部分都需要重新挂单(先撤，再挂)
	virtual void ChangeClosePrice(E15_QIF_Instrument * ins,const TradeUUID2 * uuid,long long order_price,const E15_Id * user_id = 0) = 0;

	//撤销开仓单
	virtual void CancelOpen(E15_QIF_Instrument * ins,const TradeUUID2 * uuid,const E15_Id * user_id = 0) = 0;
	//撤销所有平仓挂单
	virtual void CancelClose(E15_QIF_Instrument * ins,const TradeUUID2 * uuid,const E15_Id * user_id = 0) = 0;

	virtual void ReqSyncTimer(int ExchangeId,long ms ) = 0;
	virtual void ReqHighSpeedDriver(int ExchangeId,int working ) = 0;
	virtual void ClearTask() = 0; //所有任务
	virtual void ClearPos() = 0;	//所有持仓

public:
	//查询显示类API接口
	virtual void PrintRate(const char * id = 0) = 0;
	virtual void SetInitMoney(double m) = 0;
	virtual void QryPositionInfo() = 0;
	virtual void CancelOrder(const char * ins,E15_String * sys_order_id) = 0; //撤单
	virtual const InstrumentTradeInfoByUser * GetInstrumentInfo(const char * ins) = 0;
	//银期转帐
	virtual void Bank2Future(long money) = 0;
	virtual void Future2Bank(long money) = 0;
public:
	virtual void ConfirmSettlement(int yes_no) = 0;//确认结算单，单独接口，避免再回调函数中等待用户按键而阻塞
	virtual void SetFollowed(int followed) = 0; //设置该账户为被跟单账户,当本账户开平仓后，其他账户按照follwed倍数跟单
public:
	E15_TradeUser(){};
	virtual ~E15_TradeUser(){};	
};

class E15_TIF_OrderData;
//回调通知
class E15_Trade_API E15_TradeTriger
{
public:
	virtual E15_QIF_Instrument * OnInstrumentInfo(const E15_QIF_Instrument * ins,const E15_QIF_DepthData * depth){return 0;}; //返回应用层对该合约的管理对象
	virtual void OnInstrumentFinish() {}; //合约列表查询完毕
	virtual void OnInstrumentRemove(E15_ContractInfo * info ){}

	virtual void OnProductStatus(ProductBaseInfo * info,int status,unsigned int day,unsigned int hhmiss ){}
	virtual void OnInstrumentStatus(E15_ContractInfo * info,int status,unsigned int day,unsigned int hhmiss ){}

	virtual void OnUserInit(E15_TradeUser * user,const char * ini){};
	virtual void OnUserUnInit(E15_TradeUser * user){};

	virtual void OnTradeLoginOk(E15_TradeUser * user,unsigned int trading_day){};
	virtual void OnQuoteLoginOk(E15_TradeUser * user,unsigned int trading_day){};

	virtual void OnTradeDisConnect(E15_TradeUser * user,unsigned int trading_day){};
	virtual void OnQuoteDisConnect(E15_TradeUser * user,unsigned int trading_day){};

	virtual int  OnSettlementConfirm(E15_TradeUser * user,const char * info){return 1;}; //结算信息确认(为将来软件的合规使用)

	virtual void OnDepth(E15_QIF_Instrument * info,E15_QIF_DepthData * depth,E15_QIF_DepthData * old) = 0;
	virtual void OnSettlementPrice(E15_QIF_Instrument * info,E15_QIF_DepthData * depth){};
	//获取用户列表时返回
	virtual void OnUserInfo(E15_TradeUser * user){};

//由于交易行为产生的异步事件
	//开盘信号
	virtual void OnOpenQuotation(E15_TradeUser * user,ExchangeTimeStamp * sync_time){};
	//收盘信号
	virtual void OnCloseQuotation(E15_TradeUser * user,ExchangeTimeStamp * sync_time){};
	//交易所时间信息
	virtual void OnExchangeTime(E15_TradeUser * user,ExchangeTimeStamp * sync_time ){};//交易所时间同步,diff是本地时间与交易所时间差,ms
	//同步定时器
	virtual void OnSyncTimer(E15_TradeUser * user,ExchangeTimeStamp * sync_time){};
	//高速交易驱动
	virtual void OnHighSpeedDriver(E15_TradeUser * user,ExchangeTimeStamp * sync_time){};

	virtual void OnOpenFailed(E15_TradeUser * user,E15_QIF_Instrument * ins,TradeTaskCallback * cb,const char * errmsg){};
	virtual void OnCloseFailed(E15_TradeUser * user,E15_QIF_Instrument * ins,TradeTaskCallback * cb,const char * errmsg){};
	//由交易系统回调(成交回报)
	virtual void OnOpenTrade(E15_TradeUser * user,E15_QIF_Instrument * ins,TradePosition * position,int direct,long long price,int Trade_Volume,TradeTaskCallback * cb){};
	//当开平仓结束后，系统自动释放任务
	virtual void OnCloseTrade(E15_TradeUser * user,E15_QIF_Instrument * ins,TradePosition * position,int direct,long long price,int Trade_Volume,TradeTaskCallback * cb){};

	virtual void * OnTaskBegin(E15_TradeUser * user,E15_QIF_Instrument * ins,TradeTaskCallback * cb){return 0;};
	virtual void OnOpenFinish(E15_TradeUser * user,E15_QIF_Instrument * ins,TradeTaskCallback * cb){};
	//当开平仓结束后，系统自动释放任务
	virtual void OnTaskFinish(E15_TradeUser * user,E15_QIF_Instrument * ins,TradeTaskCallback * cb){};

	virtual void OnCancel(E15_TradeUser * user,E15_QIF_Instrument * ins,TradeTaskCallback * cb){};

	virtual void * OnOrderBegin(E15_TradeUser * user,E15_QIF_Instrument * ins,const E15_TIF_OrderData * order,TradeUUID2 * uuid = 0){return 0;};
	virtual void OnOrderStatus(E15_TradeUser * user,E15_QIF_Instrument * ins,const E15_TIF_OrderData * order){};
	virtual void OnOrderFinish(E15_TradeUser * user,E15_QIF_Instrument * ins,const E15_TIF_OrderData * order){};

	//用户合约撤单次数变化
	virtual void * OnPositionChange(E15_TradeUser * user,E15_QIF_Instrument * ins,const TradePosition * position){return 0;};
	virtual void OnInitOk(E15_TradeUser * user,unsigned int trading_day){}; //所有查询工作完毕，可以开始正常工作
public://查询动作的回调
	virtual void RspQryPisition(E15_TradeUser * user,E15_QIF_Instrument * ins,TradePosition * position){};

public:
	E15_TradeTriger(){};
	virtual ~E15_TradeTriger(){};

public:
	virtual void Printf(int level,const char * fmt,...){}; //用来显示一些信息
};

//交易的模块
class E15_Trade_API E15_TradeModule
{
public:
	E15_TradeModule(){};
	virtual ~E15_TradeModule(){};

	//arbitrage_file 自定义套利的配置文件
	//def_quote_engine 默认行情的broke_info文件

	virtual void Init(E15_TradeTriger * notify,int quote_only,const char * arbitrage_file = 0,const char * def_quote_engine = 0 ) = 0;
	virtual void Start(const char * start_user,const char * group) = 0;
	virtual void Stop() = 0;

	virtual void StartUser(const char * username) = 0;//开启已经配置好的用户

	// api = "ctp" /* ctp|simnow|rhzg|YS|IB|ess */
	//const char * addr_type = "auth_work"/*主席？次席？auth_work
	virtual E15_TradeUser * Login(const char * username,const char * broker,const char * id,const char * pwd,const char * addr_type ,const char * api) = 0;

	virtual E15_TradeUser * FindUser(const char * name) = 0;
	virtual E15_TradeUser * FindUser(const E15_Id * user_id) = 0;

	virtual void EachUser( int (*on_user)(E15_TradeUser * user,void * p),void * param ,const char * user_filter,const char * broker = 0) = 0;
	//外接其他行情服务器时
	virtual void doTick(E15_String *& depth,int history_flag = 0 ) = 0; //depth内容为标准的传输tick格式(Id[32Byte]+ MarketDepthData2)

	virtual void doRequest(long msgid,long submsg,const E15_Id *userid,E15_String *& req) = 0;
	virtual void doUpdateDomain() = 0;//主动更新主力合约(一般是第一次启动，数据还未正常的情况下)

	virtual void ReLogin(const char * name) = 0;

	virtual void SyncInstrument( E15_Value *& vt) = 0; //上层自己的合约信息，对于有些客户端，只用订阅行情，不用交易用户的场合
};


extern "C"
{
	E15_Trade_API E15_TradeModule * Create_E15_TradeModule();
};

#endif
