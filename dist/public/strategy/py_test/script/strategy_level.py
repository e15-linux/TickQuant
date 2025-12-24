from ffi_helper import ffi
from ffi_glue import *
from level_data import *

from strategy_core import StrategyCore
from strategy_trade import StrategyTrade

class StrategyLevel:

    def __init__(self):
        pass

    @classmethod
    def OnDepth(cls,data,helper):
        if data.index > 0 :
            #5分钟，25分钟趋势参考数据,交易日变化时作为开盘价格，开盘价格与均线比较来确定方向
            if data.tradingDay == helper.data.depth.base.nTradeDay:
                return
            if data.k_avg_ok == 0:
                return
            # if data.k_cnt < 60:
            #     return
            #已经收到有效均线数据
            data.tradingDay = helper.data.depth.base.nTradeDay
            if helper.data.depth.base.nPrice > data.k_avg60:
                data.dir = 1
            else:
                data.dir = -1
            print("level:",data.index,"tradingDay = ",data.tradingDay,"k_avg_ok=",data.k_avg_ok,"dir:",data.dir)
            return #5分钟，25分钟只作趋势参考，1分钟才进行交易

        # 1分钟，先检测是否需要平仓
        StrategyCore.CheckCloseBuy(data,helper)
        StrategyCore.CheckCloseSell(data,helper)
       
        StrategyCore.CheckOpen(data,helper)

    @classmethod
    def OnData(cls,data,helper,kdata):
        #获取均线
        data.dia_type = helper.data.di.type
        data.k_cnt = data.k_cnt + 1
        if helper.data.di.attach_tags == ffi.NULL:
            return
        di = E15_GlueData.e15Api.cxx.queue.api.Head(helper.data.di.attach_tags,0)
        if di == ffi.NULL:
            return
        avg60 = ffi.cast("DiaItem *",di)
        data.k_avg60 = avg60.tag._value
        data.k_avg_ok = 1

