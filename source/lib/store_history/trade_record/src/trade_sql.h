#ifndef __Trade_SQL_H
#define __Trade_SQL_H

#include "trade_record.h"
#include "E15_ini.h"
#include "E15_thread.h"

#include "E15_db_client.h"

class E15_Trade_Record_API  E15_TradeSql : public E15_TradeRecord
{
public:
	E15_TradeSql();
	virtual ~E15_TradeSql();

public:
	virtual void Init(const char * base_path,...);
	virtual void SetTradingDay(unsigned int trading_date);

	virtual void RecordTask(const char * instrument,
		unsigned int multiple,	//合约乘数，方便计算盈利和亏损,
		long long    price_tick,//合约乘数，方便计算盈利和亏损,
		TradeTaskRequest2  *  uid,  //任务信息
		long long strategy_price = 0,
		unsigned int trading_day = 0
		);

	virtual int UUID_By_TradeID(const char * instrument,TradeUUID2 * uuid,unsigned int trading_day,const char * exchange_id,const char * trade_id);
	virtual void UpdateOpen(const char * instrument,TradeUUID2  *  uid,unsigned int trading_day,long long price,int volume);
	virtual void UpdateClose(const char * instrument,TradeUUID2  *  uid,long long price,int volume,unsigned int date,unsigned int time,int reason = 0);

	virtual void RecordTrade(const char * instrument,TradeUUID2  *  uid,
			unsigned int trading_day,unsigned int nTime,const char * exchange_id,const char * trade_id,
			int dir,int open_close,long long price,int volume);

	virtual int LoadTask(void * obj,on_task_load pf);
	virtual int LoadTask(void * obj,int strategy,on_task_load pf);

	virtual int LoadTask(void * obj,const char * instrument,on_task_load pf);

	virtual int LoadHistory(void * obj,unsigned int day,on_history_load pf);

	virtual void Write();

	virtual void UpdateCharge(const char * ins,const E15_QIF_RateParams * rate) ;
	virtual void LoadCharge(void * callback_obj,void (*)(const char * ins,const E15_QIF_RateParams * rate,void * callback_obj),const char * ins_filter  = 0);

	virtual void UpdateMoney(unsigned int day,unsigned int t,long long money);
	virtual int LoadTrade(void * obj,unsigned int day,on_trade_history pf);
	virtual void UpdateProfit(const char * instrument,TradeUUID2  *  uid,unsigned int action_day,unsigned int time,long long money);

	virtual void ClearData() ;
private:
	void  OpenWorkingDB( );
	void  BackupFinishTask();

	int doLoadTask(void * obj,E15_SqlCmd * cmd,on_history_load pf);
	E15_SqlCmd * cmd_temp;
	E15_SqlCmd * cmd_history;

	E15_SqlCmd * cmd_insert_task;
	E15_SqlCmd * cmd_insert_trade;
	E15_SqlCmd * cmd_update_task_open;
	E15_SqlCmd * cmd_update_task_close;
	E15_SqlCmd * cmd_uuid_by_trade;
	E15_SqlCmd * cmd_update_profit;
	E15_SqlCmd * cmd_update_money;

	E15_DB_Client * m_task_db;
	unsigned int m_trading_day;

	HistoryCallbackData task_cb;
	TradeCallbackData	trade_cb;

private:
	E15_String m_basedir;
	E15_String m_dir;

};

#endif
