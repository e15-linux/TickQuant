from ffi_helper import *
from ffi_glue import *

E15_GlueData.glue = cast_int_to_ptr(glue_api_ptr,"E15_script_glue*")
E15_GlueData.e15Api = cast_int_to_ptr(e15_api_ptr,"E15_object_api*")

from strategy_main import StrategyTest 
StrategyPlugin = StrategyTest("bear")  #StrategyTest为strategy_main提供的策略实现对象，可根据需要修改
#策略的实际逻辑在strategy_main,strategy_level,strategy_core中，
#strategy_main 处理数据初始化，级别分拆
#strategy_level 级别一般指K线的时间级别，比如5分钟，1小时等，主要负责本级别的数据分析和预处理
#strategy_core 负责开平仓逻辑处理
#strategy_trade 负责交易接口（开仓，平仓）

# ******************************************************************************
#本文件以下部分基本上不需要作修改，除非你明确知道修改细节
# ******************************************************************************

#通用api接口和数据对象，其中
# glue为线程内数据和API，
# e15Api为基本的C/c++函数接口，包括字符串，kv,压缩，加密解密、与内部节点通信等

def msg_handler_once(glue,msg):
    match msg.msg_type :
        case 0 :
            if msg.msg_ext == 0 :#tick数据
                msg.ret = StrategyPlugin.OnDepth(msg.app_msg)
                return
            if msg.msg_ext == 1 :#图表数据，（K线，其他非同步指标（C点，笔等））
                msg.ret = StrategyPlugin.OnDia(msg.app_msg)
                return

            if msg.msg_ext == 2 : #按分钟组合的tick block数据
                msg.ret = StrategyPlugin.OnDepthMinBlock(msg.app_msg)
                return
            if msg.msg_ext == 3 : #合约交易状态
                msg.ret = 1
                # TradingTime_Disable = 0,	//非交易时间
                # TradingTime_BeforeTrading = '0', //盘前
                # TradingTime_NoTrading = '1',//非交易
                # TradingTime_Continous = '2',//连续交易
                # TradingTime_AuctionOrdering ='3',//集合竞价报单
                # TradingTime_AuctionBalance = '4',//集合竞价价格平衡
                # TradingTime_AuctionMatch = '5' , //集合竞价撮合
                # TradingTime_Closed = '6' //收盘
                if msg.app_msg.run_data == ffi.NULL:
                    return
                ins_id = ffi.string(msg.app_msg.bundle.ins.info.base.nick_id)
                print(ins_id," 交易状态 = ",msg.app_msg.data.status )

                # ins_id = ffi.string(msg.app_msg.bundle.ins.info.base.nick_id)
                # print(ins_id," 交易状态 = ",msg.app_msg.data.status )
                if msg.app_msg.data.status == 50:
                    msg.app_msg.run_data.trade.can_trade = 1
                else:
                    msg.app_msg.run_data.trade.can_trade = 0

        case 1 :
            match  msg.msg_ext:
                case 0: #合约初始化
                    msg.ret = StrategyPlugin.OnInit( msg.app_msg )
                    return
                case 5 :#合约初始化(重新初始化)
                    msg.ret = StrategyPlugin.OnInit( msg.app_msg )
                case 6 :
                    msg.ret = StrategyPlugin.DeInit( msg.app_msg )
                case 1 : #可以重新指定合约的线程HASH值，可以让同一组合约在同一个线程中执行，避免线程同步问题
                    return
                case 2: #旧合约过期后清理
                    # OnInsRemove
                    return
                case 3 : #主力合约切换
                    #Enable
                    if msg.app_msg.bundle.params.ins == ffi.NULL:
                        msg.ret = 0
                    else:
                        msg.ret = 1
                    return
                case 4 : #是否需要对应合约的行情
                    #Enable
                    if msg.app_msg.bundle.params.ins == ffi.NULL:
                        msg.ret = 0
                    else:
                        msg.ret = 1
                    return
        #只有以交易插件运行时才有以下消息
        case 2 :
            #交易，成交回报等
            print("########debug",msg.msg_type,msg.msg_ext)
            if msg.msg_ext == 0: #登录成功
                StrategyPlugin.user_ready = False               
                return

            if msg.msg_ext == 3: #初始化完成
                StrategyPlugin.user_ready = True
                info = msg.app_msg.trade.user.data.info
                print("!!!!!!!!!!!!!!!!!!!!",info.tradingDay,ffi.string(info.username),info.money)
                return

            if msg.app_msg.run_data == ffi.NULL:
                return

            if msg.msg_ext == 5:
                StrategyPlugin.OnOpenTrade(msg.app_msg)
                return

            if msg.msg_ext == 8:
                #交易任务完结
                StrategyPlugin.OnTaskFinish(msg.app_msg)
                return
            return 
        case 3 :
            #交易所状态，开盘，收盘等
            return
        case 10 : #reload ,重新加载脚本，暂未实现
            return

#与C++代码消息交互的内容，其中 “glue_msg_gen”名称需要固定，
def msg_handler():
    while True:
        if E15_GlueData.glue.api.msg.WaitMsg(E15_GlueData.glue) == 0 :
            yield

        msg = E15_GlueData.glue.api.msg.GetMsg(E15_GlueData.glue)
        if msg != ffi.NULL:
            msg_handler_once(E15_GlueData.glue,msg)


glue_msg_gen = ThreadLocalGenerator(msg_handler)

# # 创建包装器实例（这个是另外一种实现方式（函数回调），目前未支持）
# wrapper = ffi_helper.CallbackWrapper()
# msg_loop_ptr = wrapper.wrap_callback(msg_handler_once, "int (E15_script_glue * glue,E15_script_msg * msg)")
# glue_api.api.msg.RegisterHandler(glue_api,msg_loop_ptr)

