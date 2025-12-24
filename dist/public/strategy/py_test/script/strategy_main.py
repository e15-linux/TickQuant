from ffi_glue import *

from ffi_strategy import E15_StrategyPlugin

from level_data import *
from strategy_level import StrategyLevel

from ffi_helper import ffi

class StrategyTest(E15_StrategyPlugin):
    def __init__(self,name):      
        super().__init__(name)  # 调用父类的构造函数

    def OnDepth(self,msg): # data 是一个 E15_StrategyMarketData 对象
        for i in range(msg.init.level_cnt) :
            StrategyLevel.OnDepth(msg.level[i],msg)

        return 1
    
    def CheckMinBlock(self,data,helper):
        return True

    def OnDepthMinBlock(self,msg): # data 是一个 DepthMinBlockData 对象
        #所有级别都检查是否需要处理tick 行情数据
        # if self.CheckMinBlock(msg.level[i],msg):
        for j in range(msg.data.min_block.items.item_cnt) :
            msg.data.depth = msg.api.strategy.DepthAt(msg.data.min_block,j)
            
            for i in range(msg.init.level_cnt) :
                StrategyLevel.OnDepth(msg.level[i],msg)
        return 1

    def OnDia(self,m): # data 是一个E15_StrategyMarketData对象
        if m.data.di.type.parent_index == 0:
            #m.data.di.type.parent_index == 0 表示数据为主数据（K线），非 0 表示其他非同步附属数据，比如缠论的笔
            #data，处理K线，PBX
            level = m.level[m.data.di.type.type_index - 1]
            if level == ffi.NULL:
                E15_GlueData.e15Api.sys.Printf(0,ffi.from_buffer( ("%s DiaData级别 %d 没有初始化对象\n").encode('utf-8')) ,m.bundle.ins.nick_id, ffi.cast("int", m.data.di.type.type_index) )
                return 0

            level.dia_uuid = m.data.di.data.uuid
            
            if  m.data.di.data._state != 2 :
                #print("Dia 未完成 ",m.di.data._state)
                return 0

            StrategyLevel.OnData(level,m,m.data.di.kdata)
        return 1

    def InitTrade(self,msg, level ):
        level.trade.data = msg.api.strategy.AllocTradeApiData(trade_max_cnt)
        level.trade.dir = 0

        level.trade.buy = ffi.cast("StrategyPosition**", E15_GlueData.e15Api.sys.AllocArray(trade_max_cnt,t_StrategyPosition_size ) )
        level.trade.sell = ffi.cast("StrategyPosition**", E15_GlueData.e15Api.sys.AllocArray(trade_max_cnt,t_StrategyPosition_size ) )

        for i in range(trade_max_cnt) :
            level.trade.buy[i].trade = level.trade.data.buy[i]
            level.trade.sell[i].trade = level.trade.data.sell[i]


    def OnInit(self,msg): # data 是一个 E15_StrategyInitInfo 对象
        if msg.level == ffi.NULL :
            self.DeInit(msg)
            msg.level = ffi.NULL
        # msg.level是一个为了提高效率而定义的缓存对象，减少查找对象的消耗，即一个合约会对应一个level的数据对象
        # 也可以不采取此方式，而使用python本身的字典来处理，减少对C语言格式的依赖。
        # 即python来处理 合约以及对应的数据
        # StrategyLevelData 在level_data中定义，是一个cffi的格式
        
        msg.level = ffi.cast("StrategyLevelData**", E15_GlueData.e15Api.sys.AllocArray(msg.init.level_cnt,ffi.sizeof("StrategyLevelData") ) )

        for i in range(msg.init.level_cnt) :
            msg.level[i].index = i
            self.InitTrade(msg,msg.level[i])

        return 1

    def DeInit(self,msg): # data 是一个 E15_StrategyInitInfo 对象
        i = 0
        if msg.level == ffi.NULL:
            return
        for i in range(msg.init.level_cnt) :
            msg.level[i].trade_buy.trade = ffi.NULL
            msg.level[i].trade_sell.trade = ffi.NULL
            E15_GlueData.e15Api.sys.Free(msg.level[i].trade_buy)
            msg.level[i].trade_buy = ffi.NULL
            E15_GlueData.e15Api.sys.Free(msg.level[i].trade_sell)
            msg.level[i].trade_sell = ffi.NULL

            msg.api.strategy.FreeTradeApiData(msg.level[i].trade.data)
            msg.level[i].trade.dir = 0

        E15_GlueData.e15Api.sys.FreeArray(msg.level,msg.init.level_cnt)
        msg.level = ffi.NULL
        return 1
