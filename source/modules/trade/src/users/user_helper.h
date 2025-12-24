#ifndef __User_Helper_H
#define __User_Helper_H

#include "E15_trade.h"
#include "E15_dispatch.h"

#include "user_data.h"

class E15_Log;
class E15_BrokerEngineItem;
class E15_UserTradeData;

typedef struct MarginCommisionQryMgr
{
	E15_Pool  * task;
	E15_Queue * list;	//查询手续费的队列
	int type; //0,按合約，1:按品种
}MarginCommisionQryMgr;

class E15_TradeQryId : public E15_Object
{
public:
	E15_TradeQryId(E15_Id * _id)
	{
		if( !_id )
			return;
		id.id = _id->id;
	}
	E15_Id id;
};

class  E15_TradeUserHelper : public E15_TradeUser
{
public:
	E15_Id id;
	E15_BrokerApi  broke;
	E15_TradeUserBaseInfo base;
	struct{
		long long   total;			//逐笔盈利
		long long   settlement;		//逐日
	}PosProfit;//持仓盈亏
	long long Margin;
	double	  charge;	//已平仓手续费(启动后查出来的)
	double	  profit;	//启动时查询出来的已平仓盈亏

	E15_BrokerEngineItem * ins_engine;
	E15_BrokerEngineItem * quote_engine;
	E15_UserTradeData * trade;

	MarginCommisionQryMgr query_mgr; //每个用户需要查询自己的费率
	E15_Queue * trade_info_list;   //每个用户都有自己的持仓管理
	E15_Tree  * product_info;		//用户独有的品种合约信息()

	E15_String trade_addr;
	E15_String quote_addr;

	ModuleShare * module;
	unsigned long arbitrage_seq;
	int followed;
	int quote_login_ok;
	int is_start;
	virtual void OpenTask(E15_QIF_Instrument * ins,const TradeUUID2 * uuid,long long order_price,int direct,int volume,int mode,const E15_Id * id = 0);
	virtual void CloseTask(E15_QIF_Instrument * ins,const TradeUUID2 * uuid,const E15_Id * user_id = 0,long long order_price = 0,int vol = 0,char trade_mode = 2 ); //整个任务平仓
	virtual void RemoveTask(E15_QIF_Instrument * ins,const TradeUUID2 * uuid,const E15_Id * user_id = 0);

	virtual void Open(const char * ins,long long order_price,int direct,int volume,int mode) ;
	virtual void Close(const char * ins,long long order_price,int direct,int volume,int mode) ;

	//更改挂单价格(撤单，重挂)
	virtual void ChangeOpenPrice(E15_QIF_Instrument * ins,const TradeUUID2 * uuid,long long order_price,const E15_Id * user_id = 0);
	//所有未平仓的部分都需要重新挂单(先撤，再挂)
	virtual void ChangeClosePrice(E15_QIF_Instrument * ins,const TradeUUID2 * uuid,long long order_price,const E15_Id * user_id = 0);

	//撤销开仓单
	virtual void CancelOpen(E15_QIF_Instrument * ins,const TradeUUID2 * uuid,const E15_Id * user_id = 0);
	//撤销所有平仓挂单
	virtual void CancelClose(E15_QIF_Instrument * ins,const TradeUUID2 * uuid,const E15_Id * user_id = 0);
	//开仓任务中，已成交部分的仓位进行平仓(返回一个平仓编号)
	virtual unsigned int Close(E15_QIF_Instrument * ins,const TradeUUID2 * uuid,long long order_price,int volume,int mode,const E15_Id * user_id = 0);

	InstrumentUserDataBundle * FindBundle(const char * ins_id);
	int delay_req(int msg,int delay,E15_Id * id = 0);

	virtual void Bank2Future(long money) ;
	virtual void Future2Bank(long money) ;
	virtual void ReqSyncTimer(int ExchangeId,long ms );
	virtual void ReqHighSpeedDriver(int ExchangeId,int working );
	virtual void ClearTask(); //所有任务
	virtual void ClearPos() ;	//所有持仓
	virtual void ConfirmSettlement(int);

public:

	virtual void PrintRate(const char * id = 0);
	virtual void SetInitMoney(double m);
	virtual void QryPositionInfo();
	virtual void CancelOrder(const char * ins,E15_String * sys_order_id); //撤单
	virtual const InstrumentTradeInfoByUser * GetInstrumentInfo(const char * ins);
	virtual void SetFollowed(int followed);

public:
	E15_TradeUserHelper(ModuleShare * dp,const char * name);
	virtual ~E15_TradeUserHelper();

private:

	unsigned  int close_index;
	E15_TradeUserData m_data;

};

enum E15_UserApi_Msg
{
	E15_UserApi_Msg_ReqLogin = 0,
	E15_UserApi_Msg_ConfirSettlement,
	E15_UserApi_Msg_PositionInfo,
	E15_UserApi_Msg_Open,
	E15_UserApi_Msg_Close,
	E15_UserApi_Msg_SyncTimer,
	E15_UserApi_Msg_HighSpeedOn,
	E15_UserApi_Msg_HighSpeedOff,
	E15_UserApi_Msg_HighCancelOrder,
	E15_UserApi_Msg_ClearTask,
	E15_UserApi_Msg_ClearPos,
};


#endif
