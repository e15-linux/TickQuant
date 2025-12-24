#ifndef __Quote_Server_Msg_H
#define __Quote_Server_Msg_H


enum QuoteServerMsg
{
	QuoteServerMsg_CheckTimer = 0,
	QuoteServerMsg_SpeedTimer,
	QuoteServerMsg_InsInit,
	QuoteServerMsg_InsFinish,
	QuoteServerMsg_InsStatus,
	QuoteServerMsg_ProductStatus,
	QuoteServerMsg_DepthData,

	QuoteServerMsg_PrintProduct,
	QuoteServerMsg_PrintInstrument,
	QuoteServerMsg_Relogin,	//登录
	QuoteServerMsg_PrintDepth,//指定合约的行情显示
	QuoteServerMsg_SwitchPrintDepth, //
	QuoteServerMsg_QryClosePrice,
	QuoteServerMsg_QryPriceByIdAndTimeRange,
	QuoteServerMsg_QryInstrument,
	QuoteServerMsg_QryLatestPrice,
	QuoteServerMsg_QryFutLatestPrice,
	QuoteServerMsg_UpdateDominant,
	QuoteServerMsg_LoadHistory,
};

#endif
