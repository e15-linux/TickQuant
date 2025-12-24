#ifndef __Trade_Server_Msg_H
#define __Trade_Server_Msg_H


enum TradeServerMsg
{
	TradeServerMsg_UserInit = 0,
	TradeServerMsg_UserUnInit,
	TradeServerMsg_UserLoginOk,
	TradeServerMsg_UserOffline,
	TradeServerMsg_UserReady,

	TradeServerMsg_InsInit ,
	TradeServerMsg_InsRemove,
	TradeServerMsg_InsFinish,
	TradeServerMsg_DepthData,

	TradeServerMsg_PrintProduct,
	TradeServerMsg_PrintPosition,
	TradeServerMsg_PrintInstrument,

	TradeServerMsg_PrintDepth,//指定合约的行情显示
	TradeServerMsg_SwitchPrintDepth, //

	TradeServerMsg_TaskInfo,
	TradeServerMsg_PrintTask,
	TradeServerMsg_RemoveTask,
	TradeServerMsg_CloseTask,

	TradeServerMsg_OrderInfo,
	TradeServerMsg_PrintOrder,
	TradeServerMsg_CancelOrder,

	TradeServerMsg_PositionChange,

	TradeServerMsg_PluginCmd,
	TradeServerMsg_PluginEnableOpen,
	TradeServerMsg_PluginDisableOpen,
	TradeServerMsg_UpdateDominant,

	TradeServerMsg_CloseAllPosition,
	TradeServerMsg_Base_Max,

    Self_Call_Msg_Web_OnLine = 100,
	Self_Call_Msg_Web_Offline,
    Self_Call_Msg_Web_StrategyChange,
    Self_Call_Msg_Web_AccountChange,
    Self_Call_Msg_Web_SubscribAccount,
    Self_Call_Msg_Web_UnSubscribAccount,
    Self_Call_Msg_Web_SubscribeDepthByTradePos,
    Self_Call_Msg_Web_SubscribeDepthByStrategyPos,
    Self_Call_Msg_Web_UnSubscribeDepthByTradePos,
    Self_Call_Msg_Web_UnSubscribeDepthByStrategyPos,
	Self_Call_Msg_Web_Base_Max,
	

    Self_Call_Msg_Web_StrategeGetLimt= 200,
    Self_Call_Msg_Web_StrategeSetUser,
    Self_Call_Msg_Web_StrategeSetProduct,
    Self_Call_Msg_Web_StrategeSetInstrument,
    Self_Call_Msg_Web_StrategeForceClose,
    Self_Call_Msg_Web_StrategeForceClose2,
    Self_Call_Msg_Web_GetHistoryTrade, 
    Self_Call_Msg_Web_UserOpen,
    Self_Call_Msg_Web_UserClose,
	Self_Call_Msg_Web_Strategy_Max,


    Self_Call_Msg_Web_StrategyPosRemove = 300,
    Self_Call_Msg_Web_StrategeGetTradeInfo,
    Self_Call_Msg_Web_StrategeListStrategy,
	Self_Call_Msg_Web_StrategyExt_Max,

    Self_Call_Msg_Web_StrategyPosClose = 400,
    Self_Call_Msg_Web_StrategyPosReopen,
    Self_Call_Msg_Web_StrategyFilter,
    Self_Call_Msg_Web_StrategyPlugin,
    Self_Call_Msg_Web_StrategyHistory,
    Self_Call_Msg_Web_BatchReOrder,
    Self_Call_Msg_Web_ClearPosition ,	
	Self_Call_Msg_Web_User_Max,


	TradeServerMsg_Max

};

#endif
