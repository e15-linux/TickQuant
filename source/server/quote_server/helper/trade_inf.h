#ifndef __Trade_Inf_H
#define __Trade_Inf_H

#include "E15_trade.h"
#include "E15_service.h"

class E15_TradeTrigerHelper : public E15_TradeTriger
{
public:
	E15_TradeTrigerHelper(E15_Service * s);
	virtual ~E15_TradeTrigerHelper();

public:
	virtual E15_QIF_Instrument * OnInstrumentInfo(const E15_QIF_Instrument * ins,const E15_QIF_DepthData * depth); //返回应用层对该合约的管理对象
	virtual void OnInstrumentRemove(E15_ContractInfo * info );
	
	virtual void OnProductStatus(ProductBaseInfo * info,int status,unsigned int day,unsigned int hhmiss );
	virtual void OnInstrumentStatus(E15_ContractInfo * info,int status,unsigned int day,unsigned int hhmiss );

	virtual void OnInstrumentFinish();
	virtual void OnUserInit(E15_TradeUser * user,const char * ini);

	virtual void OnTradeLoginOk(E15_TradeUser * user,unsigned int trading_day);
	virtual void OnQuoteLoginOk(E15_TradeUser * user,unsigned int trading_day);

	virtual void OnTradeDisConnect(E15_TradeUser * user,unsigned int trading_day);
	virtual void OnQuoteDisConnect(E15_TradeUser * user,unsigned int trading_day);

	virtual void OnDepth(E15_QIF_Instrument * info,E15_QIF_DepthData * depth,E15_QIF_DepthData * old) ;
	virtual void OnSettlementPrice(E15_QIF_Instrument * info,E15_QIF_DepthData * depth);
private:
	E15_Service * server;
	E15_ServiceCmd cmd_ins;
	E15_ServiceCmd cmd_depth;

};

#endif
