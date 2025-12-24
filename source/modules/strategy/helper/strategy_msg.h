#ifndef __Strategy_Msg_H
#define __Strategy_Msg_H

enum StrategyHandler_MSG
{
	StrategyHandler_MSG_Init = 0,
	StrategyHandler_MSG_Depth = 1,
	StrategyHandler_MSG_ZipDepth ,
	StrategyHandler_MSG_ZipDepth2 ,
	
	StrategyHandler_MSG_DiaGroup ,
	StrategyHandler_MSG_Dia ,
	StrategyHandler_MSG_InstrumentThreadHash ,
	StrategyHandler_MSG_InitInstrument ,
	StrategyHandler_MSG_RemoveInstrument,
	StrategyHandler_MSG_DominantChange,
	StrategyHandler_MSG_Eanble,
	StrategyHandler_MSG_ReInitInstrument,
	StrategyHandler_MSG_ProductStatus,
	StrategyHandler_MSG_InstrumentStatus,

	StrategyHandler_MSG_InitThread, //初始化线程
	StrategyHandler_MSG_StopThread,
	StrategyHandler_MSG_DelObject,
	StrategyHandler_MSG_Close, //手动平仓的接口，保证只会从同一个线程开平仓
	StrategyHandler_MSG_ReOrder,	//手动补仓
	StrategyHandler_MSG_Admin_Cmd,

	StrategyHandler_MSG_User_LoginOk,
	StrategyHandler_MSG_User_UserReady,
	StrategyHandler_MSG_User_OpenQuotation,
	StrategyHandler_MSG_User_CloseQuotation,
	StrategyHandler_MSG_User_ExchangeTime,
	StrategyHandler_MSG_User_SyncTimer,
	StrategyHandler_MSG_User_HighSpeedDriver,
	StrategyHandler_MSG_User_OpenFailed,
	StrategyHandler_MSG_User_OpenTrade,
	StrategyHandler_MSG_User_CloseTrade,
	StrategyHandler_MSG_User_OpenFinish,
	StrategyHandler_MSG_User_TaskFinish,
	StrategyHandler_MSG_User_TaskCancel,
	
};

#endif
