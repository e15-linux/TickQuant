#ifndef __Broker_Msg_H
#define __Broker_Msg_H

enum E15_Broker_Msg_Category
{
	E15_Broker_Msg_Category_Module = 0,
	E15_Broker_Msg_Category_Driver,	//自驱动消息，比如定时器
	E15_Broker_Msg_Category_Api,		//其他类型的请求
	E15_Broker_Msg_Category_TaskReq,	//发送的请求为  InstrumentID(32) + TradeTaskRequest2
	E15_Broker_Msg_Category_Trade,
	E15_Broker_Msg_Category_Instrument,
	E15_Broker_Msg_Category_Quote,
	E15_Broker_Msg_Category_Max,
};

enum E15_Broker_Quote_Msg
{
	E15_Broker_Quote_Msg_First = 1000,
	E15_Broker_Quote_Msg_Connected,		//行情服务器连接成功
	E15_Broker_Quote_Msg_DisConnected,	//行情服务器断开连接
	E15_Broker_Quote_Msg_LoginOk,
	E15_Broker_Quote_Msg_Logout,		//行情服务器登录状态回报
	E15_Broker_Quote_Msg_LoginFailed,	//行情服务器登录状态回报
	E15_Broker_Quote_Msg_ReLogin,
	E15_Broker_Quote_Msg_Depth,			//行情数据
	E15_Broker_Quote_Msg_Settment, 		//结算价数据
	E15_Broker_Quote_Msg_CalcSpeedTimer,	//计算行情速度的定时器事件
	E15_Broker_Quote_Msg_DepthCheckGroup,
	E15_Broker_Quote_Msg_DepthArray,//行情数据
	E15_Broker_Quote_Msg_Last,				//
};

enum E15_Broker_Trade_Msg
{
	E15_Broker_Trade_Msg_First = 2000,
	E15_Broker_Trade_Msg_Start,
	E15_Broker_Trade_Msg_Connected,			//交易服务器连接成功
	E15_Broker_Trade_Msg_DisConnected,		//交易服务器断开连接
	E15_Broker_Trade_Msg_LoginOk,			//
	E15_Broker_Trade_Msg_Logout,			//交易服务器登录状态回报
	E15_Broker_Trade_Msg_LoginFailed,		//交易服务器登录状态回报
	E15_Broker_Trade_Msg_RtnSettmentConfirmInfo,
	E15_Broker_Trade_Msg_SettmentConfirmOk,	//结算确认完成
	E15_Broker_Trade_Msg_ReLogin,			//重新登录
	E15_Broker_Trade_Msg_ReLoginTimerTriger,			//重新登录
	E15_Broker_Trade_Msg_Timer,
	E15_Broker_Trade_Msg_Timer_CheckTime,	//检测当前是否可交易时间
	E15_Broker_Trade_Msg_Timer_QrySettmentInfo,
	E15_Broker_Trade_Msg_Timer_SettmentConfirm,	//结算确认
	E15_Broker_Trade_Msg_Timer_QueryInstrument,	//请求合约列表

	E15_Broker_Trade_Msg_Query,
	E15_Broker_Trade_Msg_Timer_QueryAccount,	//查询账户资金
	E15_Broker_Trade_Msg_QueryAccountOk,
	E15_Broker_Trade_Msg_Timer_QueryOrder,	//请求历史Order
	E15_Broker_Trade_Msg_QueryOrderRsp,
	E15_Broker_Trade_Msg_QueryOrderFinish,
	E15_Broker_Trade_Msg_Timer_QueryPosition,	//查询账户持仓
	E15_Broker_Trade_Msg_QueryPositionRsp,		//
	E15_Broker_Trade_Msg_QueryPositionFinish,	//

	//按合约查询
	E15_Broker_Trade_Msg_Timer_QueryCommissionRate,	//请求手续费查询
	E15_Broker_Trade_Msg_QueryCommissionRateRsp,
	E15_Broker_Trade_Msg_Timer_QueryMarginRate,	//保证金查询
	E15_Broker_Trade_Msg_QueryMarginRateRsp,	//

	//(按品种查询，CTP 6.7.11支持)
	E15_Broker_Trade_Msg_Timer_QueryCommissionRateV2,	//请求手续费查询
	E15_Broker_Trade_Msg_QueryCommissionRateRspV2,
	E15_Broker_Trade_Msg_Timer_QueryMarginRateV2,	//保证金查询
	E15_Broker_Trade_Msg_QueryMarginRateRspV2,	//

	E15_Broker_Trade_Msg_QueryMarginRateFinish,	// 当支持查询所有合约时，指示查询完成
	E15_Broker_Trade_Msg_QueryCommissionRateFinish,	// 当支持查询所有合约时，指示查询完成

	//其他请求的正常反馈（请求的响应或通知）
	E15_Broker_Trade_Msg_Notify,
	E15_Broker_Trade_Msg_N_RspOrder,//订单响应
	E15_Broker_Trade_Msg_N_RtnOrder,//订单状态通知
	E15_Broker_Trade_Msg_N_RspCancelOrder,//订单状态通知
	E15_Broker_Trade_Msg_N_RtnTrade,//成交
	E15_Broker_Trade_Msg_Timer_RedoCancel, //重新发起撤单

	E15_Broker_Trade_Msg_Last,				//
};

enum E15_Broker_Instrument_Msg
{
	E15_Broker_Instrument_Msg_Info = 3000,
	E15_Broker_Instrument_Msg_Finish,
	E15_Broker_Instrument_Msg_InsStatus,
	E15_Broker_Instrument_Msg_ProductStatus,
	E15_Broker_Instrument_Msg_CheckDiscard,
};

#endif
