#ifndef __E15_Quote_Api_H
#define __E15_Quote_Api_H

#ifdef E15_QuoteInterface_export
	#ifndef E15_QuoteInterface_API
		#ifdef WIN32
			#define E15_QuoteInterface_API __declspec(dllexport)
		#else
			#define E15_QuoteInterface_API __attribute__((visibility("default")))
		#endif
	#endif
#else
	#ifndef E15_QuoteInterface_API
		#ifdef WIN32
			#define E15_QuoteInterface_API __declspec(dllimport)
		#else
			#define E15_QuoteInterface_API
		#endif
	#endif
#endif

#include "E15_queue.h"
#include "E15_string.h"

class E15_Ini;
class E15_Dispatch;

#include "stock_data.h"

class E15_QIF_DepthData : public E15_QueueItem
{
public:
	const char * id;
	MarketDepthData2 * depth;
	MarketDepthFull  * info;
public:
	virtual MarketDepthData2 * Exchange(E15_String *& data) = 0; //节约内存拷贝，直接内存交换
	virtual E15_QIF_DepthData * SetIns( const char * id) = 0;
	virtual MarketBidAsk * InitBidAsk(int cnt) = 0;
	virtual void Dump(E15_String * buffer) const = 0 ;
	virtual void Import(const E15_String * buffer) = 0;
	virtual void Copy(const E15_QIF_DepthData * src ) = 0;
//	virtual void SetDepth(const MarketDepthFull * depth) = 0;
	virtual void SetDepth(const char * id,const MarketDepthFull * depth) = 0;
protected:
	E15_QIF_DepthData(){};

public:
	virtual ~E15_QIF_DepthData(){};
};

class E15_QIF_DepthDataRef : public E15_QueueItem
{
public:
	E15_QIF_DepthData * depth;
	int is_settlement;
public:
	E15_QIF_DepthDataRef(){depth = 0;is_settlement = 0;}
	~E15_QIF_DepthDataRef(){delete depth;};
};

class E15_QIF_InstrumentInfo : public E15_QueueItem
{
public:
	E15_ContractInfo info;
	virtual void Init(const char * exchange,const char * product,const char * id,const char * name,const char * UnderlyingInstrID) = 0;
	virtual InstrumentBaseInfo * InstrumentInfo() = 0;
	virtual ProductBaseInfo * ProductInfo() = 0;

protected:
	E15_QIF_InstrumentInfo(){};
public:
	virtual ~E15_QIF_InstrumentInfo(){};
};

enum TradingTime_Status
{
	TradingTime_Disable = 0,	//非交易时间
	TradingTime_BeforeTrading = '0', //盘前
	TradingTime_NoTrading = '1',//非交易
	TradingTime_Continous = '2',//连续交易
	TradingTime_AuctionOrdering ='3',//集合竞价报单
	TradingTime_AuctionBalance = '4',//集合竞价价格平衡
	TradingTime_AuctionMatch = '5' , //集合竞价撮合
	TradingTime_Closed = '6' //收盘
};	//当前时间的交易状态

class E15_InstrumentCallback
{

public:
	E15_InstrumentCallback() {};
	virtual ~E15_InstrumentCallback() {};

public:
	virtual void OnInstrument(E15_QIF_InstrumentInfo *) = 0; //获得一个完整有效的合约
	virtual void OnInstrumentFinish(unsigned int day) = 0 ; //合约列表完成

	virtual void OnInstrumentStatus(unsigned int date,unsigned int time,const char * ins,int status) = 0;
	virtual void OnProductStatus(unsigned int date,unsigned int time,const char * product,int status) = 0;

	virtual E15_QIF_InstrumentInfo * CreateInfo() = 0;
	//合约是否忽略
	virtual int Discard(E15_InstrumentType pt ,const char * exchange,const char * product,const char * id) = 0;

	virtual void Disable(int disable_flag) = 0;//多用户情况下，只保留1个有效，其余的都Disable掉
};

class E15_QuoteCallback
{
public:
	E15_QuoteCallback() {};
	virtual ~E15_QuoteCallback() {};

public:
	virtual void OnConnected() = 0;
	virtual void OnDisConnected() = 0;

	virtual void OnLogin(unsigned int trading_day,	unsigned int server_time) = 0;
	virtual void OnLogout() = 0;
	virtual void OnLoginFailed(int is_pwd_error) = 0;

	virtual E15_QIF_DepthData * CreateDepthData(const char * id) = 0 ;	//成对调用，内存指针传递，减少拷贝
	virtual void OnDepthData(E15_QIF_DepthData * depth,int settlement = 0) = 0;
	virtual void OnDepthData(E15_Queue * q) = 0;

	virtual void Disable(int disable_flag) = 0;//多用户情况下，只保留1个有效，其余的都Disable掉
};


class E15_InstrumentApi
{
public:
	E15_InstrumentApi(){};
	virtual ~E15_InstrumentApi(){};
public:
	virtual int QueryInstrument(E15_InstrumentCallback * cb) = 0 ; //查询合约列表，返回0表示不支持,此时只能从交易插件获取合约列表
};

class E15_BrokerCtrl;

class E15_QuoteInterface_API E15_QuoteApi : public E15_InstrumentApi
{
public:
	E15_QuoteApi(){};
	virtual ~E15_QuoteApi(){};

public:
	//账户密码在应用层解密后传入
	virtual int IsLoginTime(unsigned int day,unsigned int t) = 0;

	virtual void Init(const char * broker_id,const char * user,const char * pwd ,const char * addr) = 0;
	virtual void Start(E15_QuoteCallback * callback) = 0;
	virtual void Stop() = 0;
	virtual void ReLogin(int force = 0) = 0;

	virtual int SubscribeMarketData(const char * pInstrumentID,const ExchangeBaseInfo * exchange = 0) = 0;	//订阅行情
	virtual int UnSubscribeMarketData(const char *pInstrumentID,const ExchangeBaseInfo * exchange = 0) = 0;	//取消订阅
	virtual void SetServerAddr(const char * addr) {}

	//批量订阅，目前CTP同时订阅64个没有问题
	virtual int SubscribeMarketData(const char **  ins_list,int cnt,const ExchangeBaseInfo * exchange = 0) = 0;	//订阅行情
	virtual int UnSubscribeMarketData(const char **  ins_list,int cnt,const ExchangeBaseInfo * exchange = 0) = 0;	//取消订阅

	virtual E15_BrokerCtrl * GetControl() = 0;
//	virtual void TradingDayChange(unsigned int old,unsigned int current) {};
};

//主要是为了在多用户情况下减少真正的dll加载次数,从而减少句柄和内存消耗
class E15_QuoteInterface_API E15_QuoteApiMgr
{
public:
	E15_QuoteApiMgr(){};
	virtual ~E15_QuoteApiMgr(){};

public:
	virtual int Init(const char * api_path,const char * auth = 0) = 0;
	virtual E15_QuoteApi * CreateApi(const char * data_path) = 0;
	virtual int IsSupportQueryInstrument() = 0;
	//根据合约信息再次调整或者过滤部分数据(主要是针对部分交易所成交量和成交额)，当返回 -1，表示该数据被放弃（由于行情中无交易所字段，所以通过回调的方式来处理）
	virtual int AdjustDepth(E15_ContractInfo * ins,MarketDepthData2 * depth,const MarketDepthData2 * pre_tick) {return 0;};
	virtual int IsLoginTime(unsigned int day,unsigned int t) = 0;
	virtual int BatchSubscribeList() = 0;
};

extern "C"
{
	//该函数必须由插件开发者实现
	E15_QuoteInterface_API E15_QuoteApiMgr * Create_E15_QuoteApiMgr();
}

#endif
