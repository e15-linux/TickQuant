#ifndef __E15_Trade_Api_H
#define __E15_Trade_Api_H

#ifdef E15_TradeInterface_export
	#ifndef E15_TradeInterface_API
		#ifdef WIN32
			#define E15_TradeInterface_API __declspec(dllexport)
		#else
			#define E15_TradeInterface_API __attribute__((visibility("default")))
		#endif
	#endif
#else
	#ifndef E15_TradeInterface_API
		#ifdef WIN32
			#define E15_TradeInterface_API __declspec(dllimport)
		#else
			#define E15_TradeInterface_API
		#endif
	#endif
#endif

#include <stdarg.h>

#include "E15_queue.h"
#include "E15_string.h"

#include "E15_quote_api.h"

class E15_Ini;
class E15_Dispatch;

#include "stock_data.h"


class E15_TIF_ChargeMarginRateData : public E15_QueueItem
{
public:
	E15_TIF_ChargeMarginRateData(){};
	virtual ~E15_TIF_ChargeMarginRateData(){};
public:
	E15_String ins;
	E15_QIF_Charge charge;
	long LongMargin;
	long ShortMargin;
	E15_Id  qry_id;
};

class E15_TIF_OrderData : public E15_QueueItem
{
public:
	union
	{
		const char * ins;
		const char * InstrumentID;
	};
	int status;

	struct
	{
		long long price;
		union
		{
			long amplification;
			long magnification;
		};
	};

	union
	{
		struct
		{
			long FrontID;
			long SessionID;
			long OrderRef;
		};
		union
		{
			long order_id[3];
			long sid[3];
		};
	};

	int VolumeTotalOriginal;
	int VolumeTraded;
	int submit_status;
	union
	{
		struct
		{
			char open_close; //0平仓，1开仓
			union
			{
				char direct;
				char Direction; // > 0 买，小于 0 卖
			};
			char OrderMode; //1、挂单，0，不成即撤
			char is_reject;	//被拒绝的标志
			char is_cancel;	//是否撤单
			char is_query; 	//查询操作的返回
			char is_finish; //订单是否已经完成（不再挂单中）
			char close_today; //是否今仓
		};
		long long flags;
		char flags_bytes[8];
	};
	int is_pos_over; //是否仓位不足
	long sdk_exchange_id;	//sdk对交易所的编码

	unsigned int order_day;		//报单日期
	unsigned int order_time;	//报单时间

	void * callback; //
public:
	E15_TIF_OrderData() {};
	virtual ~E15_TIF_OrderData() {};

	virtual const char * SetRawDataBuffer(const char * data,int len) = 0;
	virtual E15_String * Msg() = 0;
	virtual E15_String * UserData() = 0;
	virtual E15_String * ExchangeID() = 0;
	virtual E15_String * OrderSysID() = 0;
	virtual E15_String * OrderRefS() = 0;
	virtual const char * SetInstrument(const char * id) = 0;

};


class E15_TIF_TradeData : public E15_QueueItem
{
public:
	union
	{
		const char * ins;
		const char * InstrumentID;
	};
	struct
	{
		long long price;
		long amplification;
	};
	int volume;
	struct
	{
		char open_close; // 0平仓，1开仓，
		char close_today; //平今标志
	};
	struct
	{
		union
		{
			short direct;
			short Direction; // > 0 买，小于 0 卖
		};
		struct
		{
			char is_query; //是否查询的历史持仓交易信息
			char query_finish;
		};
	};
	struct
	{
		union
		{
			unsigned int TradingDay;
			unsigned int date;
			unsigned int day;
		};
		union
		{
			unsigned int TradingTime;
			unsigned int time;
		};
		long nTradeID;
	};

	union
	{
		struct
		{
			long FrontID;
			long SessionID;
			long OrderRef;
		};
		union
		{
			long order_id[3];
			long sid[3];
		};
	};
public:
	E15_TIF_TradeData(){};
	virtual ~E15_TIF_TradeData(){};

	virtual const char * SetRawData(const char * data,int len) = 0;
	virtual E15_String * Msg() = 0;
	virtual E15_String * UserData() = 0;
	virtual E15_String * OrderSysID() = 0;
	virtual E15_String * TradeID() = 0 ;
	virtual E15_String * OrderRefS() = 0;
	virtual E15_String * ExchangeID() = 0;
	virtual const char * SetInstrument(const char * id) = 0;

};


class E15_TradeCallback
{
public:
	E15_TradeCallback() {};
	virtual ~E15_TradeCallback() {};

public:
	virtual void OnConnected() = 0;
	virtual void OnDisConnected() = 0;

	virtual void OnLogin(unsigned int trading_day,	unsigned int server_time) = 0;
	virtual void OnLogout() = 0;
	virtual void OnLoginFailed(int is_pwd_error) = 0;

	virtual void RtnQryConfirmInfo(E15_String *& info){};
	virtual void RtnSettlementConfirm() = 0;
	virtual void RtnTradingAccount(long money,long FrozenMoney,long close_profit,long commission,int magnification = 100) = 0;	//账户权益 //对应查询账户的动作

	virtual void RtnHistoryPosition(const char * ins,long long open_price,int open_vol,int close_vol,
							int direct,unsigned int open_day,const char * TradeID,int bLast,int is_cost = 0) = 0;

	virtual void RtnHistoryPositionFinish() = 0;

	virtual void RtnMarginRate(const char * ins_product,long LongMargin,long ShortMargin,int ok,int is_last,E15_Id * qry_id) = 0 ;//查询保证金
	virtual void RtnCommissionRate(const char * ins_product,E15_QIF_Charge * charge,int is_last,E15_Id * qry_id) = 0;

	virtual E15_TIF_OrderData * CreateOrderInfo() = 0;

	//撤单错误
	virtual void OnCancelOrderResp(E15_TIF_OrderData * order,int status) = 0;
	//下单错误
	virtual void OnReqOrderFailed(E15_TIF_OrderData * order) = 0;
	//一笔订单，要么回报RtnOrder（订单正常处理流程，要么On...Failed）;


	virtual void OnOrderQueryFinish() = 0; //查询完成
	//交易所反馈的报单
	//order_mode == 0,不成即撤，1，挂单
	virtual void OnRtnOrder(E15_TIF_OrderData * order) = 0;

	virtual E15_TIF_TradeData * CreateTradeInfo() = 0;
	virtual void OnRtnTrade(E15_TIF_TradeData * trade) = 0;

	virtual void OnMarginRateAllFinish() = 0;
	virtual void OnCommissionRateAllFinish() = 0;

	virtual void Log(int level,const char * fmt,...) = 0;
	virtual void LogV(int level,const char * fmt,va_list ap) = 0;
};

typedef struct QryInsProductField
{
	const char * ins;
	const char * exchange;
	long sdk_exchange_id; //某些
}QryInsProductField;

class E15_TradeInterface_API E15_TradeApi : public E15_InstrumentApi
{
public:
	E15_TradeApi(){};
	virtual ~E15_TradeApi(){};

public:
	virtual int IsLoginTime(unsigned int day,unsigned int t) = 0;
	virtual int IsSupportBullAndBearPos() = 0; //是否支持同时持有多仓和空仓
	virtual long GetMagnification() = 0;// 获取价格放大系数

	//账户密码在应用层解密后传入
	virtual void Init(const char * broker_id,const char * user,const char * pwd ,const char * addr) = 0;
	virtual void Start(E15_TradeCallback * callback,E15_InstrumentCallback * cb) = 0;
	virtual void Stop() = 0;
	virtual void ReLogin(int force = 0) = 0;
	virtual long GetDelayBetweenReq() = 0 ; //两次请求间的流控速度

	virtual void ConfirmSettlementInfo() = 0;	//结算确认
	virtual void QueryTradingAccount() = 0;		//账户资金

	virtual void QueryOrder() = 0; //查询订单
	virtual void QueryPosition() = 0 ; //查询当前持仓

	//这两个查询，需要对应原始查询是合约或者品种，柜台返回不能确定原始值，需要标记
	virtual void QueryMargin(const char * ins,const ExchangeBaseInfo * exchange,const E15_Id * id = 0) = 0;	//查保证金
	virtual void QueryCommissionRate(const char * ins,const ExchangeBaseInfo * exchange,const E15_Id * id = 0) = 0;	//查手续费

	virtual void ReqOrder(E15_TIF_OrderData * order) = 0;	//开仓
	virtual void CancelOrder( E15_TIF_OrderData * order) = 0;	//撤单

	virtual int QueryAllMargin() = 0;			//查所有合约保证金
	virtual int QueryAllCommissionRate() = 0;	//查所有合约手续费

	virtual int NeedAuthen() {return 0;} ;
	virtual int NeedConfirmSettle() {return 1;} ;
	//不同账户需要不同的appid和auth_code(目前各期货公司间不同)
	virtual void SetAuthenticate(const char * appid,const char * auth_code){};	//支持穿透式监管的api，必须在start前调用

	virtual int QuerySettlementInfo() {return 0;};
	//virtual void TradingDayChange(unsigned int old,unsigned int current) {};
	virtual void Bank2Future(long money){};
	virtual void Future2Bank(long money){};

	virtual void SetServerAddr(const char * addr){};//可以调用多次增加多各ip地址
	
	virtual void SetPIN(const char * gm_type,const char * pin){}; //gm_type == smi,sms,smk
	
	virtual void SetUserProductInfo(const char * product_info){};	//支持穿透式监管的api，必须在start前调用
	virtual E15_BrokerCtrl * GetControl(){return 0;};
};


class E15_TradeInterface_API E15_TradeApiMgr
{
public:
	E15_TradeApiMgr(){};
	virtual ~E15_TradeApiMgr(){};

public:

	virtual int Init(const char * api_path,const char * version = "api") = 0;
	virtual E15_TradeApi * CreateApi(const char * data_path) = 0;

	virtual int IsSupportBullAndBearPos() = 0; //是否支持同时持有多仓和空仓
	virtual long GetMagnification() = 0 ;// 获取价格放大系数
	virtual int IsLoginTime(unsigned int day,unsigned int t) = 0; //查看系统是否可以登录,非登录期间，直接把API卸载，可以避免很多不必要的问题

	virtual int NeedAuthen() = 0; //是否需要支持穿透监管
	virtual long LoginDelay() {return 1000;};//登录时账户间等待时间（登录的流控）
};

extern "C"
{
	//该函数必须由插件开发者实现
	E15_TradeInterface_API E15_TradeApiMgr * Create_E15_TradeApiMgr();
}


#endif
