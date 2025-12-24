#ifndef __Console_Msg_H
#define __Console_Msg_H

enum Trade_Console_Msg_Cmd
{
	Trade_Console_Msg_Exit = 0,

	Trade_Console_Msg_Start,
	Trade_Console_Msg_Stop,

	Trade_Console_Msg_ListUser,
	Trade_Console_Msg_SelectUser,
	Trade_Console_Msg_AddUser,
	Trade_Console_Msg_GwStatusNotify,

	Trade_Console_Msg_Broker = 1000,
	Trade_Console_Msg_Relogin ,
	Trade_Console_Msg_PrintTask ,
	Trade_Console_Msg_PrintHistory ,
	Trade_Console_Msg_CloseHistory,
	Trade_Console_Msg_Depth,
	Trade_Console_Msg_SetProduct,
	Trade_Console_Msg_SetInstrument,
	Trade_Console_Msg_SetUser,
	Trade_Console_Msg_SetStrategy,
	Trade_Console_Msg_PrintStrategy,
	Trade_Console_Msg_PrintLimit,
	Trade_Console_Msg_PrintProduct,
	Trade_Console_Msg_PrintInstrument,
	Trade_Console_Msg_Close,
	Trade_Console_Msg_PrintMS,
	Trade_Console_Msg_PrintMoney,
	Trade_Console_Msg_SetMoney,
	Trade_Console_Msg_PluginCmd,
	Trade_Console_Msg_Remove,
	Trade_Console_Msg_UserOpen,
	Trade_Console_Msg_UserClose,
	Trade_Console_Msg_PrintRate,
	Trade_Console_Msg_NotifyUserInfo, //账户登录成功后发送信息
	Trade_Console_Msg_PrintOrder,
	Trade_Console_Msg_CancelOrder,
	Trade_Console_Msg_SetOffsetMode, //锁仓模式


};

#endif
