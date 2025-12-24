#ifndef __Trade_Limit_Imp_H
#define __Trade_Limit_Imp_H

#include "E15_tree.h"
#include "E15_pool.h"
#include "E15_db_client.h"

#include "trade_limit.h"

#include "stock_data.h"

class E15_StrategyLimit;
struct TradeLimitOperateParam;
struct  E15_TradeLimitData;

class E15_Key ;
class E15_Value;
class E15_Trade_Limit_API  E15_TradeLimitImp : public E15_TradeLimit
{
public:
	E15_TradeLimitImp();
	virtual ~E15_TradeLimitImp();

public:
	virtual int LoadConf(const char * dbfile,unsigned int strategy_id = 0) ;//策略信息（名称，描述，级别）,从策略直接发给交易软件
	virtual unsigned int FindStrategy(unsigned int strategy_id) ;

public:
	virtual int GetTradeVolume(unsigned int strategy_id,TradeVolumeParams * params );
public:
	//设置策略的总开关，买方向，卖方向，
	virtual void SetTradeCtrl (unsigned int strategy_id,int buy,int sell,int over ); // 当值 < 0,表示保留原值
	// 设置 主力，次主力、其他合约的开仓总开关
	virtual void SetProductCtrl (unsigned int strategy_id,int Dominant,int minor,int other ); // 当值 < 0,表示保留原值
	// 没有配置合约或品种的情况下，默认开仓量,初始值为0,即不开仓（适合交易账户的情况）
	virtual void SetDefVolume (unsigned int strategy_id,int buy,int sell,int over ); // 当值 < 0,表示保留原值	

public:
	virtual void ListStrategy(E15_Value * s = 0);
	virtual void PrintfAll(E15_InstrumentCache * mgr,E15_Value * s = 0) ;
	virtual void Printf(unsigned int strategy_id,E15_InstrumentCache * mgr,E15_Value * s = 0) ;

	virtual void PrintfUser(unsigned int strategy_id,E15_InstrumentCache * mgr,E15_Value * s = 0) ;
	virtual void PrintfProduct(unsigned int strategy_id,E15_InstrumentCache * mgr,E15_Value * s = 0) ;
	virtual void PrintfInstrument(unsigned int strategy_id,E15_InstrumentCache * mgr,E15_Value * s = 0) ;
	virtual void PrintfStrategy(unsigned int strategy_id,E15_InstrumentCache * mgr,E15_Value * s = 0) ;

	virtual void Printf(E15_StrategyLimit * sl,E15_InstrumentCache * mgr,E15_Value * s = 0) ;

	virtual void Set(unsigned int strategy_id,E15_Value* vt) ;
	virtual void Set(unsigned int strategy_id,E15_String * json) ;
	virtual void Set(unsigned int strategy_id,const char * json );

	virtual void SetStrategy(unsigned int strategy_id,E15_Value * vt) ;
	virtual void SetStrategy(unsigned int strategy_id,E15_String * json) ;
	virtual void SetStrategy(unsigned int strategy_id,const char * json );

	virtual void SetProduct(unsigned int strategy_id,E15_Value * vt) ;
	virtual void SetProduct(unsigned int strategy_id,E15_String * json) ;
	virtual void SetProduct(unsigned int strategy_id,const char * json ) ;

	virtual void SetInstrument(unsigned int strategy_id,E15_Value * vt) ;
	virtual void SetInstrument(unsigned int strategy_id,E15_String * json);
	virtual void SetInstrument(unsigned int strategy_id,const char * json );

	virtual void ClearProduct(unsigned int strategy_id);
	virtual void ClearInstrument(unsigned int strategy_id);

	virtual void SetItem(unsigned int strategy_id,E15_Value * vt) ;
	virtual void SetItem(unsigned int strategy_id,E15_String * json) ;
	virtual void SetItem(unsigned int strategy_id,const char * json ) ;

	void Printf( TradeLimitOperateParam * p);

private:
	E15_StrategyLimit * GetStrategy(unsigned int strategy_id) ;

	void LoadStrategy(unsigned int strategy_id = 0);
	void LoadProductLimit(unsigned int strategy_id = 0);
	void LoadInstrumentLimit(unsigned int strategy_id = 0);

	void ImportStrategy(E15_StrategyLimit * sl,E15_Value * vt ) ;
	void ImportProduct(E15_StrategyLimit * sl,E15_Value * vt) ;
	void ImportInstrument(E15_StrategyLimit * sl,E15_Value * v ) ;

	E15_TradeLimitData * GetLimitItem(unsigned int strategy_id,const char * product,int pro_or_ins = 1); // 0 pro, 1 

	E15_TradeLimitData * PeekInstrumentLimit(E15_StrategyLimit * sl,const char * id);
	int do_GetTradeVolume(unsigned int strategy_id,TradeVolumeParams * params );
private:
	E15_DB_Client * m_db;
	E15_SqlCmd * cmd_temp;

	E15_Pool  *m_strategy;

	InstrumentBaseInfo m_base;
	ProductBaseInfo  m_pinfo;
	E15_QIF_RateParams rate;
	E15_QIF_Margin     margin;
	E15_QIF_Charge     charge;
	// memset(&margin,0,sizeof(margin));
	// memset(&charge,0,sizeof(charge));
	// rate.margin = &margin;
	// rate.charge = &charge;
	E15_ContractInfo m_contact;
};

#endif
