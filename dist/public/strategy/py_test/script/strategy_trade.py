from ffi_helper import ffi
from ffi_glue import *
from level_data import *

#helper 是 Strategy_Msg对象，参看 ffi_strategy.py，
# helper.api  Strategy_Api，主要是交易的接口.

class StrategyTrade:
    def __init__(self):
        pass

    @classmethod
    def doOpenTrade(cls,data,helper,dir,price,index):
        trade = ffi.NULL
        if dir > 0 :
            trade = data.trade.buy[index]
        else:
            trade = data.trade.sell[index]

        if trade.trade.id.id != 0:
            return
        
        data.seq = data.seq+1

        trade.info.dir = dir
        trade.info.top_profit = 0
        trade.info.profit = 0
        trade.info.profit_back = 0
        trade.info.profit_back_max = 0
        trade.info.open_price = price
        trade.info.top_value = price

        trade.trade.uuid.date = helper.data.depth.base.nTradeDay
        trade.trade.uuid.time = helper.data.depth.base.nTime
        trade.trade.uuid.level = data.index
        trade.trade.uuid.overweight = 0
        trade.info.stop_profit = 50*helper.bundle.ins.info.product.price_tick
        
        if dir > 0 :
            trade.trade.uuid.Direct = ffi.cast("char",1)
            trade.trade.sig.Direct = trade.trade.uuid.Direct
            trade.trade.sig.signal_id.h = 1
            trade.info.raw_stop =  price - trade.info.stop_profit
            trade.trade.sig.order_price = price + 20 *helper.bundle.ins.info.product.price_tick
        else:
            trade.trade.uuid.Direct = ffi.cast("char",-1)
            trade.trade.sig.Direct = trade.trade.uuid.Direct
            trade.trade.sig.signal_id.h = 0

            trade.info.raw_stop = price + trade.info.stop_profit
            
            trade.trade.sig.order_price = price - 20 *helper.bundle.ins.info.product.price_tick

        trade.trade.sig.strategy_price = price
        trade.trade.uuid.seq = data.seq
        
        trade.trade.sig.signal_id.l = trade.trade.uuid.seq
        trade.trade.sig.stop_price = trade.info.stop_price
        trade.trade.sig.dia_seq.uuid =  data.dia_uuid
        trade.trade.sig.tick_seq.uuid = helper.data.depth.base.uuid

        helper.api.strategy.OpenTask(helper.bundle,  trade.trade , data.dia_type , ffi.NULL)

    @classmethod
    def doCloseTradeItem(cls,data,helper,price,trade):
        print("doCloseTradeItem price=",price,"dir=",trade.info.dir)
        if trade.trade.id.l == 0 :
            return

        trade.info.dir = 0
        #平仓
        trade.trade.sig.order_price = 0
        trade.trade.sig.volume = 0;     #全部平仓
        trade.trade.sig.trade_mode = ffi.cast("char",2) #立即对价成交
        trade.trade.sig.strategy_price = price
        trade.trade.sig.tick_seq.uuid = helper.data.depth.base.uuid
        trade.trade.sig.dia_seq.uuid = data.dia_uuid

        helper.api.strategy.CloseTask(helper.bundle,trade.trade,data.dia_type,ffi.NULL)
        trade.trade.id.id = 0

    @classmethod
    def doCloseTrade(cls,data,helper,price,direct,index):
        if direct > 0 :
            StrategyTrade.doCloseTradeItem(data,helper,price,data.trade.buy[index])
        else:
            StrategyTrade.doCloseTradeItem(data,helper,price,data.trade.sell[index])



        