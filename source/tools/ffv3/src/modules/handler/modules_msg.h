#ifndef __Modules_Msg_H
#define __Modules_Msg_H

enum Modules_MsgType
{
	//用户交互指令
	Modules_Msg_User = 0,
	Modules_Msg_User_LoadDepthDB ,
	Modules_Msg_User_DiaConfig,
	Modules_Msg_User_SetSpeed,
	Modules_Msg_User_PauseResume,
	Modules_Msg_User_TestCtrl,


	//行情加载
	Modules_Msg_Depth = 0x10000,
	Modules_Msg_DepthLoadOk,
	Modules_Msg_DepthStatus,
	Modules_Msg_DepthLoadFinish, //加载完毕

	//图表数据
	Modules_Msg_Dia = 0x20000,

	//策略
	Modules_Msg_Strategy = 0x30000,
	Modules_Msg_Strategy_OpenTask,
	Modules_Msg_Strategy_CloseTask,
	Modules_Msg_Strategy_ClosePos,
	Modules_Msg_Strategy_CancelOpen,
	Modules_Msg_Strategy_CancelClose,
	Modules_Msg_Strategy_ChangeOpenPrice,
	Modules_Msg_Strategy_ChangeClosePrice,
	Modules_Msg_Strategy_MarkInfo, //图表标记信息
	Modules_Msg_Strategy_BusyStatus,
	Modules_Msg_Strategy_Finish,

	//http 用来展示测试结果分析数据
	Modules_Msg_Http = 0x40000,

	Modules_Msg_Max
};

#endif
