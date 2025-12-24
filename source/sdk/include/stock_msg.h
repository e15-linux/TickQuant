#ifndef __Stock_Msg_H
#define __Stock_Msg_H

#ifndef __int64
#define __int64 long long
#endif

enum  Stock_Msg
{
	Stock_Msg_Nothing ,
	Stock_Msg_InstrumentList, //合约列表
	Stock_Msg_DepthMarket, 	//深度行情
	Stock_Msg_DiagramInfo, //数据指标列表(通过行情分析后的数据，如K线，均线、缠论等)
	Stock_Msg_DiagramList, //图表数据的合约列表
	Stock_Msg_DiagramData,	//分析处理后生成的数据
	Stock_Msg_DiagramTag,	//分析处理后生成的标签
	Stock_Msg_SubscribeAll,	//订阅所有合约
	Stock_Msg_UnSubscribeAll,	//订阅所有合约
	Stock_Msg_SubscribeById,//订阅指定合约
	Stock_Msg_UnSubscribeById,//订阅指定合约
	Stock_Msg_SubscribeSpeed,
	Stock_Msg_UnSubscribeSpeed,
	Stock_Msg_SubscribeLiveness,
	Stock_Msg_UnSubscribeLiveness,
	Stock_Msg_SpeedTop20,
	Stock_Msg_LivenessTop20,
	Stock_Msg_DiagramGroup, //多条图表数据混合(可减少消息的传输数量，提高效率)
	Stock_Msg_DepthHistoryReq,
	Stock_Msg_DiagramHistoryReq,
	Stock_Msg_DepthHistoryData,
	Stock_Msg_DiagramHistoryData,
	Stock_Msg_DiagramHistoryTag,

	TRADE_MSG_INPUT_ORDER,

	Stock_Msg_DiagramCacheData, //衔接实时数据和历史数据的中间数据
	Stock_Msg_DiagramCacheTag,	//衔接实时数据和历史数据的中间tag

	Stock_Msg_ReqDiagramCache,
	Stock_Msg_TradingDayChange, //交易日改变通知
	Stock_Msg_LatestPrice, //最新价格
	Stock_Msg_Account_Login,
	Stock_Msg_AccountChange,
	Stock_Msg_AttributeInstrumentList,
	Stock_Msg_StrategyList,
	Stock_Msg_QueryStrategyList,
	Stock_Msg_StrategyChange,

	Stock_Msg_SubscribeDepthByTradePos,
	Stock_Msg_SubscribeDepthByStrategyPos,
	Stock_Msg_UnSubscribeDepthByTradePos,
	Stock_Msg_UnSubscribeDepthByStrategyPos,

	Stock_Msg_StrategyTestStartPush,
	Stock_Msg_StrategyTestStopPush,
	Stock_Msg_StrategyTestSetSpeed,
	Stock_Msg_PluginNotifyJson,
	Stock_Msg_PluginCmd,

	Stock_Msg_DiaConfig,
	Stock_Msg_AddrInfo,
	Stock_Msg_QryDiagramList,

	Stock_Msg_QryInstrument,//查询指定日期之后的合约
	Stock_Msg_QryDominant,//查询指定日期主力合约
	Stock_Msg_QryClosePrice, //查询收盘价
	Stock_Msg_StrategyTestRange,//测试的时间范围
	Stock_Msg_StrategyTestFinish,

	Stock_Msg_QryPriceByIdAndTimeRange,

	Stock_Msg_QryLatestPrice,//查询最新价，
	Stock_Msg_QryLatestInstrument,//查询最新合约列表
	Stock_Msg_DiagramDataRealtime,
	Stock_Msg_DiaSet,

	Stock_Msg_InstrumentStatus,
	Stock_Msg_ProductStatus,
	
	Stock_Msg_MarkData,

	Stock_Msg_Max,

};

enum Trade_Msg
{
	Trade_Msg_SnatchSet = 1000, //开盘前抢单设置
	Trade_Msg_TrendSet,				//趋势开仓设置
	Trade_Msg_DiffSet,				//买卖价差设置
	Stock_Msg_Trade_Ok, 			//成交通知
	Trade_Msg_SnatchCancel,	 	//取消抢单任务
	Trade_Msg_SnatchOver, 		//抢单完成
	Trade_Msg_ShowTime,

	Trade_Msg_StrategeOpen,				//程序化策率开仓
	Trade_Msg_StrategeClose,			//程序化策率平仓
	Trade_Msg_StrategeForceClose,	//程序化强制平仓，用于风控
	Trade_Msg_StrategeTradeResult,//交易状态报告(status = 0，交易完结)
	Trade_Msg_ReloginTrade,
	Trade_Msg_StrategeRemove,

	Trade_Msg_StrategeGetTradeInfo, //获取策略开仓列表
	Trade_Msg_StrategeGetLimt,			//获取策略开仓配置信息
	Trade_Msg_StrategeSetUser,		//设置用户总开仓限制
	Trade_Msg_StrategeSetProduct,		//设置品种开仓限制
	Trade_Msg_StrategeSetInstrument,//设置合约开仓限制

	Trade_Msg_StrategeTradeNotify,

	Trade_Msg_StrategeOpen2,				//程序化策率开仓version 2
	Trade_Msg_StrategeClose2,			//程序化策率平仓version 2
	Trade_Msg_StrategeForceClose2,	//程序化强制平仓，version 2,用于风控
	Trade_Msg_StrategeTradeResult2,//交易状态报告version 2(status = 0，交易完结)
	Trade_Msg_StrategeListStrategy,
	Trade_Msg_StrategeListAll,	//所有策略(//废弃)
	Trade_Msg_ListUser,	//所有用户
	Trade_Msg_GetHistoryTrade,	//历史交易
	Trade_Msg_AccountInfo,	//交易账号名称，初始资金
	Trade_Msg_PositionInfo,	//持仓和权益
	Trade_Msg_SubscribAccount,	//订阅持仓和权益
	Trade_Msg_UnSubscribAccount,	//订阅持仓和权益

	Trade_Msg_StrategeCancelOpen, 	//取消开仓任务
	Trade_Msg_StrategeCancelClose, 	//取消平仓任务

	Trade_Msg_ChangeOpenPrice, 	//改变挂单价格
	Trade_Msg_ChangeClosePrice, 	//改变挂单价格

	Trade_Msg_StrategyPosRemove,	//清除交易服务器中已经无效的策略仓位信息，
	Trade_Msg_UserOpen,				//人工开仓(由用户自行平仓)
	Trade_Msg_UserClose,			//人工平指定合约的指定仓位，与策略无关

	Trade_Msg_StrategyMsg,			//发送给策略服务器的接口
	Trade_Msg_StrategyPosClose, 	//平策略仓位（管理工具发送给策略服务器）
	Trade_Msg_StrategyPosReopen,	//补仓操作（管理工具发送给策略服务器）
	Trade_Msg_StrategyFilter,		//设置开仓过滤模式（管理工具发送给策略服务器）
	Trade_Msg_StrategyPlugin,		//传递给策略的json（管理工具发送给策略服务器）
	Trade_Msg_StrategyHistory,		//查询历史开仓（管理工具发送给策略服务器）
	Trade_Msg_StrategePosInfo,

	Trade_Msg_StrategeOpenSignal,	//策率服务器开仓信号(gw --- > ue)
	Trade_Msg_StrategeCloseSignal,	//策率服务器平仓信号(gw --- > ue)
	Trade_Msg_UserPostion,			//账户的持仓信息

	Trade_Msg_ClearPosition,		//清除仓位,status=1,清理当前选中账户仓位，status = 2,清理当前选中策略仓位，status = 3,清理所有策略的仓位
	Trade_Msg_BatchReOrder,		//按产品or合约补仓，也可以补所有
	Trade_Msg_TraderUserlist,	//交易服务器发送自己的用户列表

	Trade_Msg_StrategeDisplayInfo,//仅仅用于显示
	Trade_Msg_StrategeDisplayInfo_History,//仅仅用于显示

	Stock_Msg_DiagramGroup_History,//仅仅用于显示
	Trade_Msg_StrategeMoneyInfo, //用于展示策略的资金曲线
	Trade_Msg_StrategeMoneyInfo_History,
/*
	Trade_Msg_StrategySubscribe,	//订阅策略持仓盈亏数据
	Trade_Msg_StrategyUnSubscribe,	//订阅策略持仓盈亏数据
*/

	Trade_Msg_StrategeCtrlS,	//设置策略主开关
	Trade_Msg_StrategeCtrlP,	//设置策略品种开关
	Trade_Msg_StrategeMarkInfo_History,

	Trade_Msg_Max
};


#endif

