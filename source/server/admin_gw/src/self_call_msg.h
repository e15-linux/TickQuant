#ifndef __Self_Call_Msg_H
#define __Self_Call_Msg_H

enum Self_Call_Msg
{
    Self_Call_Msg_Known = 0,
    Self_Call_Msg_Console_PrintServer = 1,
    Self_Call_Msg_RemoveServer,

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

    Self_Call_Msg_Web_StrategeGetLimt= 200,
    Self_Call_Msg_Web_StrategeSetUser,
    Self_Call_Msg_Web_StrategeSetProduct,
    Self_Call_Msg_Web_StrategeSetInstrument,
    Self_Call_Msg_Web_StrategeForceClose,
    Self_Call_Msg_Web_StrategeForceClose2,
    Self_Call_Msg_Web_GetHistoryTrade, 
    Self_Call_Msg_Web_UserOpen,
    Self_Call_Msg_Web_UserClose,

    Self_Call_Msg_Web_StrategyPosRemove = 300,
    Self_Call_Msg_Web_StrategeGetTradeInfo,
    Self_Call_Msg_Web_StrategeListStrategy,

    Self_Call_Msg_Web_StrategyPosClose = 400,
    Self_Call_Msg_Web_StrategyPosReopen,
    Self_Call_Msg_Web_StrategyFilter,
    Self_Call_Msg_Web_StrategyPlugin,
    Self_Call_Msg_Web_StrategyHistory,
    Self_Call_Msg_Web_BatchReOrder,
    Self_Call_Msg_Web_ClearPosition   

};

#endif