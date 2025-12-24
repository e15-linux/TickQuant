from ffi_glue import *

from ffi_strategy import E15_StrategyPlugin

from ffi_helper import ffi
from level_data import *

from strategy_factor import *
from strategy_core import StrategyCore
from strategy_trade import StrategyTrade

import numpy as np

class StrategyTest(E15_StrategyPlugin):
    def __init__(self,name):
        self.factor = StrategyFactor()
        self.core = StrategyCore()
        self.user_ready = False
        pass

    def __del__(self):
        pass

    def OnDepth(self,msg): # data 是一个 E15_StrategyMarketData 对象

        if msg.run_data == ffi.NULL:
            return 0
        if msg.run_data.can_trade == 0:
            return 0
        #处理止赢止损
        if msg.data.history_flag > 0 :
            depth = msg.api.strategy.CacheDepth(msg.bundle,msg.data.depth,2)
            if depth == ffi.NULL:
                return 0
            msg.data.depth = depth
            msg.api.strategy.CheckTimeStatus(msg.bundle,msg.data.depth.base)
        elif self.user_ready ==False:
            return 0
        
        if msg.run_data.trade.closing_wait == 0:
            close_price = 0
            if msg.run_data.trade.can_trade == 0:
                    return 0#当前合约状态不可交易     
            if msg.run_data.trade.dir > 0 :
                close_price = self.core.CheckCloseBuy(msg.run_data,msg)
            elif msg.run_data.trade.dir < 0:
                close_price = self.core.CheckCloseSell(msg.run_data,msg)
          
            if close_price != 0:
                StrategyTrade.doCloseTrade(msg.run_data,msg,close_price,msg.run_data.trade.dir,0)

        #计算新的因子，并检测开平仓信号
        r = self.factor.OnDepth(msg.run_data,msg)
        if r != None:
            self.core.dual_factor_trading_strategy(msg.run_data,msg,r)

        return 1
   
    def CheckMinBlock(self,data,helper):
        return True

    def OnDepthMinBlock(self,msg): # data 是一个 DepthMinBlockData 对象
        if msg.run_data == ffi.NULL:
            return 0
        if msg.run_data.can_trade == 0:
            return 0
        for j in range(msg.data.min_block.items.item_cnt) :
            msg.data.depth = msg.api.strategy.DepthAt(msg.data.min_block,j)
            self.OnDepth(msg)
        return 1

    #开仓成交
    def OnOpenTrade(self,helper):
        if helper.run_data == ffi.NULL:
            return 1
        if helper.run_data.trade.dir == 0:
            return 1
        data = helper.run_data
        # 成交后立即反向挂平仓单
        data.trade.trade_vol = helper.trade.Trade_Volume
        if data.trade.dir == 1:
            StrategyTrade.doCloseTradeItem(data,helper,helper.trade.price + data.trade.close_tick*helper.bundle.ins.info.product.price_tick,data.trade.buy[0])
        elif data.trade.dir == -1:
            StrategyTrade.doCloseTradeItem(data,helper,helper.trade.price - data.trade.close_tick*helper.bundle.ins.info.product.price_tick,data.trade.sell[0])

        data.trade.closing_wait = 1
        data.trade.closing_wait2 = 4
        return 1
    #任务完成
    def OnTaskFinish(self,helper):
        if helper.run_data == ffi.NULL:
            return 1
        data = helper.run_data
        if helper.run_data.trade.dir == 0:
            helper.run_data.trade.closing_wait = 0
            helper.run_data.trade.closing_wait2 = 0
            return 1

        if helper.run_data.trade.dir > 0:
            helper.run_data.trade.buy[0].dir = 0
            helper.run_data.trade.buy[0].trade.id.id = 0
        else:
            helper.run_data.trade.sell[0].dir = 0
            helper.run_data.trade.sell[0].trade.id.id = 0

        helper.run_data.trade.dir = 0
        
        data.trade.trade_vol = 0 
        helper.run_data.trade.closing_wait = 0
        helper.run_data.trade.closing_wait2 = 0
        data.strategy_cache.check_close_index = 0 
        data.trade.closing_force = 0
        return 1

    def OnDia(self,m): # data 是一个E15_StrategyMarketData对象
        return 1

    def OnInit(self,msg): # data 是一个 E15_StrategyInitInfo 对象
        # msg.run_data 是一个为了提高效率而定义的缓存对象，减少查找对象的消耗，即一个合约会对应一个level的数据对象
        # 也可以不采取此方式，而使用python本身的字典来处理，减少对C语言格式的依赖。
        # 即python来处理 合约以及对应的数据
        # StrategyLevelData 在level_data中定义，是一个cffi的格式
        if msg.bundle.params.ins == ffi.NULL:
            return 0

        ins_id = ffi.string(msg.bundle.ins.info.base.nick_id)
        print("初始化合约 ",ins_id)
        E15_GlueData.e15Api.cxx.value.api.Print(msg.bundle.params.ins,0)

        dict_data1 = ffi.NULL
        dict1 = E15_GlueData.e15Api.cxx.value.api.ValueS(msg.bundle.params.ins,b"percentiles1")
        if dict1 != ffi.NULL:
            dict_data1 = E15_GlueData.e15Api.cxx.value.api.GetDoubleArray(dict1,ffi.NULL)
			
        dict_data2 = ffi.NULL
        dict2 = E15_GlueData.e15Api.cxx.value.api.ValueS(msg.bundle.params.ins,b"percentiles2")
        if dict2 != ffi.NULL:
            dict_data2 = E15_GlueData.e15Api.cxx.value.api.GetDoubleArray(dict2,ffi.NULL)

        if msg.run_data != ffi.NULL :
            self.DeInit(msg)
            msg.run_data = ffi.NULL
        msg.run_data = ffi.cast("StrategyRuntimeData*", E15_GlueData.e15Api.sys.Alloc(ffi.sizeof("StrategyRuntimeData") ) )

        data = msg.run_data
        data.trade.close_tick = 2

        close_tick = E15_GlueData.e15Api.cxx.value.api.ValueS(msg.bundle.params.ins,b"close_tick")
        if close_tick != ffi.NULL:
            data.trade.close_tick = E15_GlueData.e15Api.cxx.value.api.GetInt(close_tick)
            if data.trade.close_tick < 2:
                data.trade.close_tick = 2

        if dict_data1 != ffi.NULL:
            data.strategy_cache.percentiles_dict[0] = dict_data1[0]
            data.strategy_cache.percentiles_dict[1] = dict_data1[1]
            data.strategy_cache.percentiles_dict[2] = dict_data1[2]
            data.strategy_cache.percentiles_dict[3] = dict_data1[3]
            data.strategy_cache.percentiles_dict_ok = 1
			
        if dict_data2 != ffi.NULL:
            data.strategy_cache.percentiles_dict1[0] = dict_data2[0]
            data.strategy_cache.percentiles_dict1[1] = dict_data2[1]
            data.strategy_cache.percentiles_dict1[2] = dict_data2[2]
            data.strategy_cache.percentiles_dict1[3] = dict_data2[3]
            data.strategy_cache.percentiles_dict_ok = 1

        data.can_trade = 1

        data.strategy_cache.pre_day = 0
        data.strategy_cache.current_day = 0
        data.strategy_cache.data = ffi.cast("double**",E15_GlueData.e15Api.sys.AllocArray(2,8*10240*8) ) #每天最多8万个tick,每个factor大小8字节
        data.strategy_cache.data_index = 0
        data.strategy_cache.check_close_index = 0


        data.factor_cache.data = ffi.cast("double**",E15_GlueData.e15Api.sys.AllocArray(7,8*10240*8) ) #每天最多8万个tick,每个factor大小8字节
        data.factor_cache.data_index = 0
        data.factor_cache.pre_price = 0
        data.factor_cache.pre_day = 0
        data.factor_cache.current_day = 0
        

        data.trade.data = msg.api.strategy.AllocTradeApiData(2)
        data.trade.buy = ffi.cast("StrategyPosition**", E15_GlueData.e15Api.sys.AllocArray(2,t_StrategyPosition_size ) )
        data.trade.sell = ffi.cast("StrategyPosition**", E15_GlueData.e15Api.sys.AllocArray(2,t_StrategyPosition_size ) )
        data.trade.buy[0].trade = data.trade.data.buy[0]
        data.trade.sell[0].trade = data.trade.data.sell[0]
        data.trade.buy[1].trade = data.trade.data.buy[1]
        data.trade.sell[1].trade = data.trade.data.sell[1]

        data.trade.dir = 0

        return 1

    def DeInit(self,msg): # data 是一个 E15_StrategyInitInfo 对象
        if msg.run_data == ffi.NULL:
            return
        
        E15_GlueData.e15Api.sys.FreeArray(msg.run_data.strategy_cache.data)
        msg.run_data.strategy_cache.data = ffi.NULL
        E15_GlueData.e15Api.sys.FreeArray(msg.run_data.factor_cache.data)
        msg.run_data.factor_cache.data = ffi.NULL

        msg.run_data.trade.buy.trade = ffi.NULL
        msg.run_data.trade.sell.trade = ffi.NULL
        E15_GlueData.e15Api.sys.Free(msg.run_data.trade._buy)
        msg.run_data.trade.buy = ffi.NULL
        E15_GlueData.e15Api.sys.Free(msg.run_data.trade.sell)
        msg.run_data.trade.sell = ffi.NULL

        msg.api.strategy.FreeTradeApiData(msg.run_data.trade.data)
        msg.run_data.trade.data = ffi.NULL

        msg.run_data.trade.dir = 0

        E15_GlueData.e15Api.sys.Free(msg.run_data)
        msg.run_data = ffi.NULL
        return 1
