#ifndef __Admin_Inf_H
#define __Admin_Inf_H

enum  StrategyServer_Msg
{
	StrategyServerMsg_Nothing = 0,
	StrategyServerMsg_List,
	StrategyServerMsg_UserClose,
	StrategyServerMsg_UserCloseRange, //平所有仓位
	StrategyServerMsg_SetOverweight,
	StrategyServerMsg_SetPlugin,
	StrategyServerMsg_ReOpen,
	StrategyServerMsg_PrintProduct,
	StrategyServerMsg_BatchReOrder,
	StrategyServerMsg_FilterChange,
	StrategyServerMsg_StrategyDrop,
	StrategyServerMsg_HttpOnline,
	StrategyServerMsg_UpdateDominant,

	StrategyServer_Msg_Max,
};

#endif
