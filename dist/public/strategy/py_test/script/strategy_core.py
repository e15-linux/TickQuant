from ffi_helper import ffi
from strategy_trade import StrategyTrade

# helper 是 Strategy_Msg对象，参看 ffi_strategy.py中的定义，K线，行情的数据结构，参看ffi_dia.py

class StrategyCore:
    def __init__(self):
        pass

    @classmethod
    def CheckCloseItem(cls,data,helper,trade):
        if trade.info.dir == 0 :
            return

        stop_close = False
        if trade.info.dir > 0 :
            trade.info.profit = helper.data.depth.base.nPrice - trade.info.open_price
            if helper.data.depth.base.nPrice < trade.info.raw_stop :
                stop_close = True  #止损
        else:
            trade.info.profit = trade.info.open_price - helper.data.depth.base.nPrice 
            if helper.data.depth.base.nPrice > trade.info.raw_stop :
                stop_close = True #止损

        if not stop_close : #没有发生止损，查看是否止赢
            if trade.info.profit < 100*helper.bundle.ins.info.product.price_tick:
                return
        #止损或止赢平仓
        StrategyTrade.doCloseTradeItem(data,helper,helper.data.depth.base.bid_ask.Bid,trade)
        return 

    @classmethod
    def CheckCloseBuy(cls,data,helper):
        cls.CheckCloseItem(data,helper,data.trade.buy[0])
        cls.CheckCloseItem(data,helper,data.trade.buy[1])
        cls.CheckCloseItem(data,helper,data.trade.buy[2])

    @classmethod
    def CheckCloseSell(cls,data,helper):
        cls.CheckCloseItem(data,helper,data.trade.sell[0])
        cls.CheckCloseItem(data,helper,data.trade.sell[1])
        cls.CheckCloseItem(data,helper,data.trade.sell[2])

    @classmethod
    def CheckOpenBuy(cls,data,helper):
        if data.step != 1:
            #价格远离60均线
            if helper.data.depth.base.nPrice > data.k_avg60 + 30*helper.bundle.ins.info.product.price_tick:
                data.step = 1
                print("+ data.step=1")
                return
        if data.step == 1:
            if helper.data.depth.base.nPrice > data.k_avg60 + 8*helper.bundle.ins.info.product.price_tick:
                return
            #价格回归均线附近
            if helper.data.depth.base.nPrice > data.k_avg60:
                #开第一份仓
                data.step = 2
                print("+ data.step=2")
                StrategyTrade.doOpenTrade(data,helper,1,helper.data.depth.base.bid_ask.Ask,0)
                return
            #开第2份仓(考虑价格跳动，直接)
            data.step = 3
            print("+ data.step=3")
            StrategyTrade.doOpenTrade(data,helper,1,helper.data.depth.base.bid_ask.Ask,1)
            return
        if data.step == 2:
            if helper.data.depth.base.nPrice > data.k_avg60:
                return
            #开第2份仓
            data.step = 3
            print("+ data.step=3")
            StrategyTrade.doOpenTrade(data,helper,1,helper.data.depth.base.bid_ask.Ask,1)
            return
        if data.step == 3:
            if helper.data.depth.base.nPrice < data.k_avg60 - 10*helper.bundle.ins.info.product.price_tick:
                return
            print("+ data.step=4")
            data.step = 4
            #开第3份仓
            StrategyTrade.doOpenTrade(data,helper,1,helper.data.depth.base.bid_ask.Ask,2)


    @classmethod
    def CheckOpenSell(cls,data,helper):
        if data.step != 1:
            #价格远离60均线
            if helper.data.depth.base.nPrice < data.k_avg60 - 30*helper.bundle.ins.info.product.price_tick:
                data.step = 1
                print("- data.step=1")
                return
        if data.step == 1:
            if helper.data.depth.base.nPrice < data.k_avg60 - 8*helper.bundle.ins.info.product.price_tick:
                return
            #价格回归均线附近
            if helper.data.depth.base.nPrice < data.k_avg60:
                #开第一份仓
                data.step = 2
                print("- data.step=2")
                StrategyTrade.doOpenTrade(data,helper,-1,helper.data.depth.base.bid_ask.Ask,0)
                return
            #开第2份仓(考虑价格跳动，直接)
            data.step = 3
            print("- data.step=3")
            StrategyTrade.doOpenTrade(data,helper,-1,helper.data.depth.base.bid_ask.Ask,1)
            return
        if data.step == 2:
            if helper.data.depth.base.nPrice < data.k_avg60:
                return
            #开第2份仓
            data.step = 3
            print("- data.step=3")
            StrategyTrade.doOpenTrade(data,helper,-1,helper.data.depth.base.bid_ask.Ask,1)
            return
        if data.step == 3:
            if helper.data.depth.base.nPrice > data.k_avg60 + 10*helper.bundle.ins.info.product.price_tick:
                return
            print("- data.step=4")
            data.step = 4
            #开第3份仓
            StrategyTrade.doOpenTrade(data,helper,-1,helper.data.depth.base.bid_ask.Ask,2)

    @classmethod
    def CheckOpen(cls,data,helper):
        if data.step < 0:
            if data.tradingDay == helper.data.depth.base.nTradeDay:
                return  #发生止损，不再开仓
            data.step = 0
        
        dir = helper.level[1].dir + helper.level[2].dir
        if dir == 2:
            cls.CheckOpenBuy(data,helper)
            return
        if dir == -2:
            cls.CheckOpenSell(data,helper)
            return
