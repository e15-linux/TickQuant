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
        stop_lost = 15*helper.bundle.ins.info.product.price_tick

        if dir > 0 :
            trade = data.trade.buy[index]
            trade.trade.uuid.Direct = ffi.cast("char",1)
            trade.raw_stop =  price - stop_lost
        else:
            trade = data.trade.sell[index]
            trade.trade.uuid.Direct = ffi.cast("char",-1)
            trade.raw_stop = price + stop_lost

        # if trade.trade.id.id != 0:
        #     return
        
        data.seq = data.seq+1

        trade.dir = dir
        trade.top_profit = 0
        trade.profit = 0
        trade.profit_back = 0
        trade.profit_back_max = 0
        trade.open_price = price
        trade.top_value = price
        trade.raw_price = price

        trade.trade.uuid.date = helper.data.depth.base.nTradeDay
        trade.trade.uuid.time = helper.data.depth.base.nTime
        trade.trade.uuid.level = 1
        trade.trade.uuid.overweight = 0

        trade.stop_profit = 20*helper.bundle.ins.info.product.price_tick

        trade.trade.uuid.seq = data.seq
        trade.trade.uuid.strategy = helper.api.strategy_id
        helper.api.user.OpenTask(helper.trade.user,helper.bundle.ins,trade.trade.uuid,price,dir,0,1)

    @classmethod
    def doChangeBuyOpenPrice(cls,data,helper,price,index):
        trade = data.trade.buy[index]
        # if trade.trade.id.l == 0 :
        #     return
        helper.api.user.ChangeOpenPrice(helper.trade.user,helper.bundle.ins,trade.trade.uuid,price)
        return 
    @classmethod
    def doChangeSellOpenPrice(cls,data,helper,price,index):
        trade = data.trade.sell[index]
        # if trade.trade.id.l == 0 :
        #     return
        helper.api.user.ChangeOpenPrice(helper.trade.user,helper.bundle.ins,trade.trade.uuid,price)
        return 

    @classmethod
    def doChangeBuyClosePrice(cls,data,helper,price,index):
        trade = data.trade.buy[index]
        # if trade.trade.id.l == 0 :
        #     return
        helper.api.user.ChangeClosePrice(helper.trade.user,helper.bundle.ins,trade.trade.uuid,price)
        return 

    @classmethod
    def doChangeSellClosePrice(cls,data,helper,price,index):
        trade = data.trade.sell[index]
        # if trade.trade.id.l == 0 :
        #     return
        helper.api.user.ChangeClosePrice(helper.trade.user,helper.bundle.ins,trade.trade.uuid,price)
        return 

    @classmethod
    def doCancelOpen(cls,data,helper,trade):
        # if trade.trade.id.l == 0 :
        #     return
        helper.api.user.CancelOpen(helper.trade.user,helper.bundle.ins,trade.trade.uuid)
        return 

    @classmethod
    def doCloseTradeItem(cls,data,helper,price,trade):
        # if trade.trade.id.l == 0 :
        #     return
        helper.api.user.CloseTask(helper.trade.user,helper.bundle.ins,trade.trade.uuid,price,0,1) #全部平仓#挂单

    @classmethod
    def doCloseTrade(cls,data,helper,price,direct,index):
        if direct > 0 :
            StrategyTrade.doCloseTradeItem(data,helper,price,data.trade.buy[index])
        else:
            StrategyTrade.doCloseTradeItem(data,helper,price,data.trade.sell[index])
        data.trade.closing_wait = 1





        