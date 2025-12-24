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

void build_json_position(E15_TradeUser * user,E15_Value * s);
void build_json_task(E15_TradeUser * user,E15_Value * s);
int do_json_user(E15_TradeUser * cb,E15_Value * s);
int do_json_user_cb(E15_TradeUserCallback * user,E15_Value * json);

#endif
