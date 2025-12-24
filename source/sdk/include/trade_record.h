#ifndef __Trade_Record_H
#define __Trade_Record_H

#ifdef E15_Trade_Record_export
	#ifndef E15_Trade_Record_API
		#ifdef WIN32
			#define E15_Trade_Record_API __declspec(dllexport)
		#else
			#define E15_Trade_Record_API __attribute__((visibility("default")))
		#endif
	#endif
#else
	#ifndef E15_Trade_Record_API
		#ifdef WIN32
			#define E15_Trade_Record_API __declspec(dllimport)
		#else
			#define E15_Trade_Record_API
		#endif
	#endif
#endif

#include "stock_data.h"


struct HistoryCallbackData
{
	void * obj;
	const char * instrument;
	TradeTaskRequest2 * req;
	unsigned int trading_day;
	long long open_price;
	long long close_price;
	int open_volume;
	int close_volume;
	unsigned int close_date;
	unsigned int close_time;
	unsigned int multiple;
	long long    price_tick;

};

struct TradeCallbackData
{
	void * obj;
	const char * instrument;
	E15_StockDataUUID daytime;
	int dir;
	long long price;
	int volume;
	int open_close;
};

typedef void (*on_task_load)(HistoryCallbackData * cbdata);
typedef void (*on_history_load)(HistoryCallbackData * cbdata);
typedef void (*on_trade_history)(TradeCallbackData * cbdata);
class E15_Trade_Record_API E15_TradeRecord
{
public:
	E15_TradeRecord(){};
	virtual ~E15_TradeRecord(){};

public:
	virtual void Init(const char * base_path,...) = 0;
	virtual void SetTradingDay(unsigned int trading_date) = 0;

	virtual void RecordTask(const char * instrument,
		unsigned int multiple,	//合约乘数，方便计算盈利和亏损,
		long long    price_tick,//合约乘数，方便计算盈利和亏损,
		TradeTaskRequest2  *  req,  //任务信息
		long long strategy_price = 0,
		unsigned int trading_day = 0
		) = 0;

	virtual int UUID_By_TradeID(const char * instrument,TradeUUID2 * uuid,unsigned int trading_day,const char * exchange_id,const char * trade_id) = 0;
	virtual void UpdateOpen(const char * instrument,TradeUUID2  *  uid,unsigned int trading_day,long long price,int volume) = 0;
	virtual void UpdateClose(const char * instrument,TradeUUID2  *  uid,long long price,int volume,unsigned int date,unsigned int time,int reason = 0) = 0;

	virtual void RecordTrade(const char * instrument,TradeUUID2  *  uid,
			unsigned int trading_day,unsigned int nTime,const char * exchange_id,const char * trade_id,
			int dir,int open_close,long long price,int volume) = 0;

	virtual int LoadTask(void * obj,on_task_load pf) = 0;
	virtual int LoadTask(void * obj,int strategy,on_task_load pf) = 0;
	virtual int LoadTask(void * obj,const char * instrument,on_task_load pf) = 0;
	virtual void Write() = 0;

	//增加手续费率记录（为了减少文件句柄占用，与交易记录数据库合并）
	virtual void UpdateCharge(const char * ins,const E15_QIF_RateParams * rate) = 0;
	virtual void LoadCharge(void * callback_obj,void (*)(const char * ins,const E15_QIF_RateParams * rate,void * callback_obj),const char * ins_filter  = 0) = 0;

	virtual void UpdateMoney(unsigned int day,unsigned int t,long long money) = 0;

	virtual int LoadHistory(void * obj,unsigned int day,on_history_load pf) = 0;
	virtual int LoadTrade(void * obj,unsigned int day,on_trade_history pf) = 0;

	//记录盈利轨迹，方便绘制策略曲线
	virtual void UpdateProfit(const char * instrument,TradeUUID2  *  uid,unsigned int action_day,unsigned int time,long long money) = 0;
	virtual void ClearData() = 0;
};

extern "C"
{
	E15_Trade_Record_API E15_TradeRecord * Create_E15_TradeRecord();
	E15_Trade_Record_API void TradeUUID2Conv1(TradeUUID2 * idv2,TradeUUID * idv1);
	E15_Trade_Record_API void TradeUUID1Conv2(TradeUUID * idv1,TradeUUID2 * idv2,int direct);
};

#endif
