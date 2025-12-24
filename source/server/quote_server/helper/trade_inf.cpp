#include "E15_debug.h"

#include "stock_msg.h"

#include "trade_inf.h"
#include "quote_server_data.h"
#include "quote_server_msg.h"


E15_TradeTrigerHelper::E15_TradeTrigerHelper(E15_Service  * s)
{
	server = s;
	cmd_ins.cmd = QuoteServerMsg_InsInit;
	cmd_depth.cmd = QuoteServerMsg_DepthData;
}

E15_TradeTrigerHelper::~E15_TradeTrigerHelper()
{

}


E15_QIF_Instrument * E15_TradeTrigerHelper::OnInstrumentInfo(const E15_QIF_Instrument * ins,const E15_QIF_DepthData * depth )
{
	E15_QIF_Instrument * ret = 0;
	InstrumentInitEvt * e = new InstrumentInitEvt;
	e->trade_ins = ins;
	e->depth = depth;
	cmd_ins.cmd = QuoteServerMsg_InsInit;
	server->SelfCall(0,&cmd_ins,e);
	e->e->Wait();
	ret = e->ins;
	delete e;
	return ret;
}

void E15_TradeTrigerHelper::OnInstrumentRemove(E15_ContractInfo * info )
{

}

void E15_TradeTrigerHelper::OnProductStatus(ProductBaseInfo * info,int status,unsigned int day,unsigned int hhmiss )
{
	E15_String * s = new E15_String;
	s->Resize(sizeof(TradeStatus));
	TradeStatus * st = (TradeStatus*)s->c_str();
	st->ms = 0;
	st->day = day;
	st->time = hhmiss;
	st->state = status;

	s->Strcat(info->id);

	cmd_ins.cmd = QuoteServerMsg_ProductStatus;

	server->SelfCall(0,&cmd_ins,s,1);
}

void E15_TradeTrigerHelper::OnInstrumentStatus(E15_ContractInfo * info,int status,unsigned int day,unsigned int hhmiss )
{
	E15_String * s = new E15_String;
	s->Resize(sizeof(TradeStatus));
	TradeStatus * st = (TradeStatus*)s->c_str();
	st->ms = 0;
	st->day = day;
	st->time = hhmiss;
	st->state = status;
	s->Strcat(info->base->nick_id);

	cmd_ins.cmd = QuoteServerMsg_InsStatus;
	server->SelfCall(0,&cmd_ins,s,1);
}

void E15_TradeTrigerHelper::OnInstrumentFinish()
{
	cmd_ins.cmd = QuoteServerMsg_InsFinish;
	server->SelfCall(0,&cmd_ins,(E15_Object*)0);
}

void E15_TradeTrigerHelper::OnUserInit(E15_TradeUser * user,const char * ini)
{
	E15_Debug::Printf(0,"%s OnUserInit\n",user->data->info->username);
}

void E15_TradeTrigerHelper::OnTradeLoginOk(E15_TradeUser * user,unsigned int trading_day)
{
	E15_Debug::PrintfNT(0,"[%u] %s OnTradeLoginOk\n",trading_day,user->data->info->username);
}

void E15_TradeTrigerHelper::OnQuoteLoginOk(E15_TradeUser * user,unsigned int trading_day)
{
	E15_Debug::PrintfNT(0,"[%u] %s OnQuoteLoginOk\n",trading_day,user->data->info->username);
}

void E15_TradeTrigerHelper::OnTradeDisConnect(E15_TradeUser * user,unsigned int trading_day)
{
	E15_Debug::PrintfNT(0,"[%u] %s OnTradeDisConnect\n",trading_day,user->data->info->username);
}

void E15_TradeTrigerHelper::OnQuoteDisConnect(E15_TradeUser * user,unsigned int trading_day)
{
	E15_Debug::PrintfNT(0,"[%u] %s OnQuoteDisConnect\n",trading_day,user->data->info->username);
}

void E15_TradeTrigerHelper::OnDepth(E15_QIF_Instrument * ins,E15_QIF_DepthData * depth,E15_QIF_DepthData * old)
{
	DepthEvt * e = new DepthEvt;
	e->ins = ins;
	depth->Dump(e->depth);
	cmd_depth.status = 0;
	server->SelfCall(0,&cmd_depth,e,1);
}

void E15_TradeTrigerHelper::OnSettlementPrice(E15_QIF_Instrument * ins,E15_QIF_DepthData * depth)
{
	E15_Debug::Log(0,"%s %u 结算价  = %lld\n",depth->id,depth->depth->base.nTradeDay,depth->depth->fix.SettlementPrice);
	DepthEvt * e = new DepthEvt;
	e->ins = ins;
	depth->Dump(e->depth);
	cmd_depth.status = 1;
	server->SelfCall(0,&cmd_depth,e,1);
}
