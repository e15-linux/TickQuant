#ifndef __Instrument_Mgr_H
#define __Instrument_Mgr_H

#ifdef E15_InstrumentMgr_export
	#ifndef E15_InstrumentMgr_API
		#ifdef WIN32
			#define E15_InstrumentMgr_API __declspec(dllexport)
		#else
			#define E15_InstrumentMgr_API __attribute__((visibility("default")))
		#endif
	#endif
#else
	#ifndef E15_InstrumentMgr_API
		#ifdef WIN32
			#define E15_InstrumentMgr_API __declspec(dllimport)
		#else
			#define E15_InstrumentMgr_API
		#endif
	#endif
#endif

#include "E15_tree.h"
#include "E15_queue.h"
#include "E15_value.h"

#include "stock_data.h"

class E15_QIF_Product;
class E15_QIF_DepthData;

class InstrumentTradeInfo;	//交易的对象私有数据
class InstrumentQuoteInfo;
class InstrumentStrategyInfo;
class InstrumentAdminInfo;
class InstrumentUserInfo;
class InstrumentDiaInfo;
class InstrumentStoreInfo;

class ProductUserInfo ;
class ProductTradeInfo;
class ProductQuoteInfo ;
class ProductStrategyInfo;
class ProductAdminInfo ;

struct E15_InstrumentAttach
{
	E15_Id id;
	void * data;
};

class E15_QIF_Arbitrage;
class E15_InstrumentMgr_API E15_QIF_Instrument : public E15_QueueItem
{
public:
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
public:
	virtual E15_QIF_DepthData * Replace(E15_QIF_DepthData * data) = 0;
	virtual E15_QIF_DepthData * SetDepth(const MarketDepthData2 * depth ) = 0;
	virtual E15_QIF_DepthData * SetDepth(const MarketDepthBase2 * base,const MarketDepthFix * ext) = 0;
	virtual E15_QIF_DepthData * SetDepth(const E15_String * s) = 0;
	virtual E15_QIF_DepthData * SetDepth(const MarketDepthFull * df) = 0;
	virtual E15_QIF_DepthData * Copy(const E15_QIF_DepthData * depth) = 0;
	virtual E15_QIF_DepthData * SetSettlement(long long settlement_price) = 0;
	virtual void SetData(void * obj,void (*del_obj)(void *)) = 0;

	//方便修改值
	virtual InstrumentBaseInfo * InstrumentInfo() = 0;
	virtual ProductBaseInfo * 	 ProductInfo() = 0;
	virtual E15_Value * Dump(E15_Value * vt) = 0;

	E15_QIF_Instrument(){};
	virtual ~E15_QIF_Instrument(){};
};

class E15_InstrumentMgr_API E15_QIF_Arbitrage : public E15_QueueItem
{
public:
	E15_QIF_Instrument * ins;	//虚拟出来的套利合约 price = ins_a - ins_b;
	E15_QIF_Instrument * a;		//主合约
	E15_QIF_Instrument * b;		//套利合约的其中次合约

	int vol_a;	//合约的配比
	int vol_b;  //合约的配比

	virtual void Init(E15_QIF_Instrument * ar,E15_QIF_Instrument * a,E15_QIF_Instrument * b) = 0;
	virtual void SetArbitrage(E15_QIF_Instrument * ar) = 0;
	virtual void SetFirst(E15_QIF_Instrument * a) = 0;
	virtual void SetSecond(E15_QIF_Instrument * b) = 0;

	virtual void OnDepth(E15_QIF_Instrument * ins) = 0;

	virtual void SetCallback(void (*ondepth)(E15_QIF_Instrument * ins,void * obj),void * obj ) = 0;
public:
	E15_QIF_Arbitrage(){};
	virtual ~E15_QIF_Arbitrage(){};

};

class E15_InstrumentMgr_API E15_QIF_InstrumentRef : public E15_QueueItem
{
public:
	E15_QIF_Instrument * ins;
	E15_QIF_InstrumentRef() {ins = 0;};
	virtual ~E15_QIF_InstrumentRef(){};
};

class E15_InstrumentMgr_API E15_QIF_ArbitrageRef : public E15_QueueItem
{
public:
	E15_QIF_Arbitrage * ar;
	E15_QIF_ArbitrageRef() {ar = 0;};
	virtual ~E15_QIF_ArbitrageRef(){};
};


struct E15_ProductDominant
{
	E15_StockDataUUID day_time; //更新时间
	unsigned int  tradeDay;
	union
	{
		struct
		{
			E15_QIF_Instrument * dominant; //当前主力合约
			E15_QIF_Instrument * minor; //当前次主力合约
		};
		E15_QIF_Instrument * ins[2];
	};
};

class E15_InstrumentMgr_API E15_QIF_Product : public E15_QueueItem
{
public:
	E15_Id uuid;
	const char * id;
	ProductBaseInfo base;

	E15_Queue * 		instruments;
	E15_QIF_Instrument  * master;//主连
	E15_QIF_RateParams 	*	rate;	//品种级别的费率、保证金率

	virtual void Init() = 0;

	E15_ProductDominant dominant;	//主力，次主力

	int 			update_flag;
	int				is_trading;
	E15_StockDataUUID time_status_id;	//交易状态改变时间
	E15_StockDataUUID depth_time; //最新行情时间
	unsigned int depth_trade_day;
	unsigned int depth_cnt;
	//该产品的
	struct
	{
		long long	     iVolume;  //成交总量
		long long	     iTurnover;//成交总金额，原始价格*10000，避免后续浮点计算
		long long		 OpenInterest;//持仓量
	}latest,pre;//产品的成交量和成交总金额

	virtual void Each(int (*)(E15_QIF_Instrument * ins,void * obj),void * callback_obj) = 0;
	virtual E15_Value * Dump(E15_Value * vt) = 0;

	union
	{
		void * data;
		ProductUserInfo * user_obj;

		ProductTradeInfo * trade_obj;
		ProductQuoteInfo * quote_obj;
		ProductStrategyInfo * strategy_obj;
		ProductAdminInfo * admin_obj;
	};

	virtual void SetData(void * obj,void (*del_obj)(void *)) = 0;
	virtual unsigned int Minute(unsigned int ms) = 0;

public:
	E15_QIF_Product(){};
    virtual ~E15_QIF_Product(){};
};

class E15_InstrumentStore;

struct E15_InstrumentImportCallback
{
	void * obj;
	int (*on_product)(E15_QIF_Product * p,void * obj);
	int (*on_ins)(E15_QIF_Instrument * ins,void * obj);

	int new_ins_cnt;
	int new_product_cnt;
};

class E15_InstrumentMgr_API E15_InstrumentCache
{
public:
	E15_InstrumentCache(){};
	virtual ~E15_InstrumentCache(){};

	virtual void Init(const char * ini) = 0;
	virtual void RemoveAll() = 0;
	virtual void RemoveInstrument(const char * id) = 0;
	virtual void RemoveProduct(const char * id) = 0;
public:
	E15_Tree 		m_data;
	E15_Queue * 	m_product;
	int 			update_flag;

	int m_dump_cnt;

public:
	virtual E15_QIF_Product * PeekProduct(const char * id) = 0;
	virtual E15_QIF_Instrument * PeekInstrument(const char * id) = 0;

	virtual int Discard(const InstrumentBaseInfo * info,const ProductBaseInfo * product) = 0;
	virtual E15_QIF_Product * InitProduct(const ProductBaseInfo * product) = 0;
	virtual E15_QIF_Instrument * CheckInstrument(const InstrumentBaseInfo * info,const ProductBaseInfo * product) = 0;

	virtual E15_Queue * ReSort(unsigned int trading_day) = 0; //重新排序，返回过期的合约列表

	virtual void Each( int (*)(E15_QIF_Instrument * ins,void * obj),void * callback_obj ) = 0;
	virtual void Each( int (*)(E15_QIF_Product * p,void * obj),void * callback_obj ) = 0;

	virtual E15_QIF_Instrument * Import(E15_QIF_Product * p,const char * id,E15_Value * v) = 0;

	virtual void Import(E15_Value * t, E15_InstrumentImportCallback * cb = 0) = 0;


	virtual void Dump(E15_Value * t,E15_InstrumentImportCallback * filter = 0) = 0;
	virtual void Dump(E15_Value * t,E15_QIF_Instrument * ins) = 0;

	virtual void PrintDominant() = 0;
	virtual int UpdateDominant(void (*onchange)(E15_QIF_Product *,E15_ProductDominant * old,void * ) = 0,void * params = 0,int force = 0) = 0;

	virtual void PrintInstrument() = 0;

	virtual void InitArbitrage(const char * arbitrage,int (*)(E15_QIF_Instrument * ins,void * obj),void * callback_obj) = 0; //通过配置文件生成套利合约(在合约已经初始化完比后再调用)
	virtual void DumpArbitrage(E15_Value * t) = 0;

	virtual E15_QIF_Product * ImportProduct(const char * pid,E15_Value * v) = 0;
};


typedef void (*E15_Instrument_read)(E15_QIF_Instrument * cb,const MarketDepthData2 *price,void * callback_obj);
typedef void (*E15_Product_read)(E15_QIF_Product * cb,E15_ProductDominant * dominant, void * callback_obj);

class E15_InstrumentMgr_API E15_InstrumentStore
{
public:
	E15_InstrumentStore(){};
	virtual ~E15_InstrumentStore(){};

	virtual void Init(E15_InstrumentCache * cache,const char * path,unsigned int day = 0) = 0;
	virtual void Write() = 0;
	virtual void Reload(unsigned int day) = 0;

public:
	virtual E15_QIF_Instrument * WriteInstrument(E15_ContractInfo * ins,unsigned int TradingDay) = 0;
	//收盘时 刷新收盘价格，最高最低，成交量,刷新昨收，昨结算，涨跌停等
	virtual void UpdateInstrument(const char * ins,unsigned int TradingDay,const MarketDepthBase2 * base,const MarketDepthFix * ext) = 0;
	virtual void UpdateCharge(const char * ins,const E15_QIF_RateParams * rate) = 0;
	//date ==0 最早日期，date = 0xffffffff,最新日期，其他为特定日期，ins为指定合约，若为NULL,则查询所有合约
	virtual int ListInstrument(void * callback_obj,E15_Instrument_read pf,unsigned int date,const char * ins = 0) = 0;

	virtual unsigned int GetPreTradingDay(const char * instrument = 0,unsigned int date = 0xffffffff) = 0; //获得有效数据的前交易日
	virtual unsigned int GetNextTradingDay(const char * instrument = 0,unsigned int date = 0) = 0;

	virtual E15_QIF_Instrument * FindInstrument(const char * ins,MarketDepthData2 *price = 0) = 0; //获得指定合约的信息,当price不为NULL，则在price中返回指定日期的价格信息

	//记录产品信息（用于期货的主力、次主力等用途）
	virtual E15_QIF_Product * WriteProduct(E15_ContractInfo * ins,unsigned int TradingDay) = 0;
	virtual void UpdateProduct(unsigned int tradingDay,E15_StockDataUUID * day_time,const char * product,const char * dominant,const char * minor = 0) = 0;
	virtual int  ListProduct(void  * callback_obj,E15_Product_read f,unsigned int TradingDay ,const char * product = 0 ) = 0;
	virtual E15_QIF_Product *   FindProduct(const char * product,E15_ProductDominant * dominant) = 0; //获得指定产品的信息,当dominant不为NULL时，同时返回指定日期的主力合约
};

#pragma pack(1)
struct zip_store_header
{
    unsigned char zipType;  //压缩格式,1,zlib,2,zstd,0非压缩，
    unsigned char minCnt; //包含多少分钟
    union 
    {
        unsigned short depthCnt; //包含多少tick
        unsigned short diaCnt; //包含多少dia
    };
    unsigned char bid_ask_cnt;   //附加买卖档
    unsigned char insLen;   //合约ID长度    
};

#pragma pack()

extern "C"
{
	E15_InstrumentMgr_API E15_QIF_InstrumentRef * E15_Instrument_GetSlave(E15_QIF_InstrumentRef * master);

	E15_InstrumentMgr_API E15_ExchangeId get_exchange_index(const char * exchange);
	E15_InstrumentMgr_API const char * GetMarketNameByCode(E15_ExchangeId id);

	E15_InstrumentMgr_API E15_InstrumentStore * Create_E15_InstrumentStore();
	E15_InstrumentMgr_API E15_InstrumentCache * Create_E15_InstrumentCache();

	E15_InstrumentMgr_API int E15_Instrument_Compare(E15_QIF_InstrumentRef * obj1, E15_QIF_InstrumentRef * obj2,void * param);


	E15_InstrumentMgr_API E15_QIF_DepthData * Create_E15_QIF_DepthData(const char * ins);
	E15_InstrumentMgr_API void FormatTradeUUID2(const TradeUUID2 * uuid,E15_String * s = 0);
	E15_InstrumentMgr_API void AppendTradeUUID2(const TradeUUID2 * uuid,E15_String * s = 0);
	E15_InstrumentMgr_API E15_QIF_Arbitrage * Create_E15_QIF_Arbitrage();

	E15_InstrumentMgr_API int Decode_InstrumentPreData(const char * data,int dataLen,const char ** ins_id,const char **data_ptr);
	E15_InstrumentMgr_API const char * GetInstrumentByData(const char * data,int len);
	E15_InstrumentMgr_API void SerializeDepth(E15_String * s,const char * id,const MarketDepthFull * depth);
	E15_InstrumentMgr_API void * SerializeWithInstrumentID(E15_String * s,const char * id,int size);

	E15_InstrumentMgr_API const char * GetInstrumentAndData(const char * data,int len,const char ** ret);
	E15_InstrumentMgr_API void FormatTradeUUID2V(const TradeUUID2 * uuid,E15_Value *v );
	E15_InstrumentMgr_API unsigned int Normalization_Time(unsigned int ms,unsigned int ** minutes_map);
};

#endif
