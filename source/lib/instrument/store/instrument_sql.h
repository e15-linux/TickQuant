#ifndef __Instrument_SQL_H
#define __Instrument_SQL_H

#include "instrument_mgr.h"
#include "E15_db_client.h"

#include "E15_thread.h"

class E15_InstrumentMgr_API E15_InstrumentSql : public E15_InstrumentStore
{
public:
	E15_InstrumentSql();
	virtual ~E15_InstrumentSql();

	virtual void Init(E15_InstrumentCache * cache,const char * path,unsigned int day);
	virtual void Write();
	virtual void Reload(unsigned int day);

public:
	virtual E15_QIF_Instrument * WriteInstrument(E15_ContractInfo * ins,unsigned int TradingDay) ;
	//收盘时 刷新收盘价格，最高最低，成交量,刷新昨收，昨结算，涨跌停等
	virtual void UpdateInstrument(const char * ins,unsigned int TradingDay,const MarketDepthBase2 * base,const MarketDepthFix * ext);
	virtual void UpdateCharge(const char * ins,const E15_QIF_RateParams * rate);
	//date ==0 最早日期，date = 0xffffffff,最新日期，其他为特定日期，ins为指定合约，若为NULL,则查询所有合约
	virtual int ListInstrument(void * callback_obj,E15_Instrument_read pf,unsigned int date,const char * ins = 0) ;

	virtual unsigned int GetPreTradingDay(const char * instrument = 0,unsigned int date = 0xffffffff) ; //获得有效数据的前交易日
	virtual unsigned int GetNextTradingDay(const char * instrument = 0,unsigned int date = 0) ;

	virtual E15_QIF_Instrument * FindInstrument(const char * ins,MarketDepthData2 * price = 0) ; //获得指定合约的信息,当price不为NULL，则在price中返回指定日期的价格信息

	//记录产品信息（用于期货的主力、次主力等用途）
	virtual E15_QIF_Product * WriteProduct(E15_ContractInfo * ins,unsigned int TradingDay) ;


	virtual void UpdateProduct(unsigned int tradingDay,E15_StockDataUUID * day_time,const char * product,const char * dominant,const char * minor = 0) ;
	virtual int  ListProduct(void  * callback_obj,E15_Product_read f,unsigned int TradingDay ,const char * product = 0 ) ;
	virtual E15_QIF_Product *   FindProduct(const char * product,E15_ProductDominant * dominant) ; //获得指定产品的信息,当dominant不为NULL时，同时返回指定日期的主力合约

private:
	void LoadImap(unsigned int day);
	void LoadProduct();

public:
	void LoadPrice(MarketDepthData2 * depth,const char * id,unsigned int TradingDay,long long price_tick);
	void LoadDominant(const char * id,E15_ProductDominant * dominant);

private:

	E15_SqlCmd * cmd_temp;
	E15_DB_Client * m_db;

	E15_SqlCmd * cmd_WriteInstrument;

	E15_InstrumentCache * m_cache;

};

#endif
