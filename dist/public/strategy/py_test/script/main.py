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

from ffi_helper import *
from ffi_glue import *

#通用api接口和数据对象，其中
# glue为线程内数据和API，
# e15Api为基本的C/c++函数接口，包括字符串，kv,压缩，加密解密、与内部节点通信等

E15_GlueData.glue = cast_int_to_ptr(glue_api_ptr,"E15_script_glue*")
E15_GlueData.e15Api = cast_int_to_ptr(e15_api_ptr,"E15_object_api*")

def msg_handler_once(glue,msg):
    match msg.msg_type :
        case 0 :
            if msg.msg_ext == 0 :#tick数据
                msg.ret = StrategyPlugin.OnDepth(msg.app_msg)
                return
            
            if msg.msg_ext == 1 :
                #图表数据，（K线，其他非同步指标（C点，笔等））
                msg.ret = StrategyPlugin.OnDia(msg.app_msg)
    
            if msg.msg_ext == 2 : #按分钟组合的tick block数据
                msg.ret = StrategyPlugin.OnDepthMinBlock(msg.app_msg)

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
                    # OnDominantChange
                    if msg.app_msg.bundle.ins.info.base.master_flag == 1:
                        msg.ret = 1  #主力合约，ret = 1表示需要该合约行情
                case 4 :#是否需要对应合约的行情
                    #Enable
                    msg.ret = 1
        #只有以交易插件运行时才有以下消息
        case 2 :
            #交易，成交回报等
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

