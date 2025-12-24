#ifndef __Strategy_Engine_H
#define __Strategy_Engine_H

#include "E15_queue.h"
#include "E15_strategy.h"

class E15_StrategyHelper;
class E15_StrategyPlugin;
class E15_StrategyTriger;
class E15_StrategyModuleHelper;
class E15_StrategyPosMgr;
class DiaTypeMap;
class E15_TradeLimit ;

class E15_StrategyPluginObjItem : public E15_StrategyPluginObj
{
public:
	E15_StrategyPosMgr * pos;
	//DiaTypeMap * m_map;

	virtual long long ListPos( int (*OnPos)(E15_StrategyTradeItem * pos,void * cbdata),void * cbdata, const char * id_filter);

	virtual void ClosePos(const char * id_filter);
	virtual void ClosePos(E15_StrategyBundle * bundle,E15_Id * rid,TradeUUID2 *uuid);

	virtual void ReOrder(E15_StrategyBundle * bundle,E15_Id * rid,TradeUUID2 *uuid);

	virtual void ReOrderByType(int type ,const char * filter);

	virtual void OnLoginOk(E15_TradeUser * user,unsigned int trading_day);
	virtual void OnUserReady(E15_TradeUser * user,unsigned int trading_day);
	virtual void OnOpenQuotation(E15_TradeUser * user,ExchangeTimeStamp * sync_time) ;
	//收盘信号
	virtual void OnCloseQuotation(E15_TradeUser * user,ExchangeTimeStamp * sync_time) ;
	//交易所时间信息
	virtual void OnExchangeTime(E15_TradeUser * user,ExchangeTimeStamp * sync_time ) ;//交易所时间同步,diff是本地时间与交易所时间差,ms
	//同步定时器
	virtual void OnSyncTimer(E15_TradeUser * user,ExchangeTimeStamp * sync_time) ;
	//高速交易驱动
	virtual void OnHighSpeedDriver(E15_TradeUser * user,ExchangeTimeStamp * sync_time) ;

	virtual void OnOpenFailed(E15_TradeUser * user,E15_StrategyBundle * ins,TradeTaskCallback *cb) ;
	//由交易系统回调(成交回报)
	virtual void OnOpenTrade(E15_TradeUser * user,E15_StrategyBundle * ins,TradePosition * position,long long price,int Trade_Volume,TradeTaskCallback *cb) ;
	//当开平仓结束后，系统自动释放任务
	virtual void OnCloseTrade(E15_TradeUser * user,E15_StrategyBundle * ins,TradePosition * position,long long price,int Trade_Volume,TradeTaskCallback *cb) ;

	virtual void OnOpenFinish(E15_TradeUser * user,E15_StrategyBundle * ins,TradeTaskCallback *cb) ;
	//当开平仓结束后，系统自动释放任务
	virtual void OnTaskFinish(E15_TradeUser * user,E15_StrategyBundle * ins,TradeTaskCallback *cb) ;

	virtual void OnCancel(E15_TradeUser * user,E15_StrategyBundle * ins,TradeTaskCallback *cb);
	virtual void OnProductStatus(ProductBaseInfo * info,int status,unsigned int day,unsigned int hhmiss ) ;
	virtual void OnInstrumentStatus(E15_StrategyBundle * ins,int status,unsigned int day,unsigned int ms ) ;

	virtual void DisableOpen(int disable = 1);

	virtual long long ResetPos( const char * id_filter = 0);

	virtual int CtrlStrategy(E15_Value * s); //策略级别控制
	virtual int CtrlProductIns(E15_Value * s) ;  //合约/品种级别控制	
	virtual void GetCtrlInfo(E15_Value * s) ;
	virtual void ClearOldData();

public:
	E15_StrategyPluginObjItem();
	virtual ~E15_StrategyPluginObjItem();

public:
	E15_StrategyModuleHelper * module;

public:
	void InitGroup(const char * gf);
	E15_Queue * group_list; //产品组
	E15_Tree    product;	//产品与组的影射关系
	E15_Queue * product_list; //产品组

	StrategyTradeDisableOpen  disable_open;

	E15_Queue * params_list;
	void InitProductIns(const char * main_dir);
};

class E15_StrategyEngine
{
public:
	E15_StrategyEngine();
	virtual ~E15_StrategyEngine();

	void Load(unsigned long id,const char * plugin_path);
	E15_StrategyPluginObj * CreatePlugin(StrategyPluginCreateInfo * info);

	unsigned int strategy_id;

	E15_String m_driver; //图表数据类型配置文件名
	E15_String m_ini;
	E15_String m_bundle; //产品分组
	E15_String m_limit;  //时间和撤单配置

	E15_Queue * m_plugins;

	DiaTypeMap  map;
private:
	void InitType(const char * ini_file);
	void * 				 m_engine; //存储器插件
	E15_StrategyPlugin * (*pCreateFunc)( E15_StrategyPluginInitInfo * info );
	int (*fInitDiaType)(DiaTypeMap * map);

	E15_String plugin_dir;

};



#endif
