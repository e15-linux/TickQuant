#include "module_msg.h"

TradeModuleEventInit::TradeModuleEventInit()
{

}

TradeModuleEventInit::~TradeModuleEventInit()
{

}

TradeModuleEventUserCall::TradeModuleEventUserCall()
{
	obj = 0;
	user = 0;

}

TradeModuleEventUserCall::~TradeModuleEventUserCall()
{
	delete obj;
}
