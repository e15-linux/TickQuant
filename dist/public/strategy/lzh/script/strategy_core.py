from ffi_helper import ffi
from strategy_trade import StrategyTrade
import numpy as np
from ffi_glue import *

#lib = ffi.dlopen(None)

# helper 是 Strategy_Msg对象，参看 ffi_strategy.py中的定义，K线，行情的数据结构，参看ffi_dia.py

class StrategyCore:
    def __init__(self):
        pass

    def CheckCloseBuy(self,data,helper):
        if data.trade.buy[0].dir == 0 :
            return 0
        if helper.bundle.trade_limit.time_info.current_state != 1: #lib.TradeTimeType_Invalid:
            # print(helper.bundle.trade_limit.time_info.current_state)
            return helper.data.depth.base.bid_ask.Bid
        
        data.trade.buy[0].profit = helper.data.depth.base.nPrice - data.trade.buy[0].raw_price
        if data.trade.buy[0].profit > data.trade.buy[0].stop_profit:
            return helper.data.depth.base.bid_ask.Ask - helper.bundle.ins.info.product.price_tick

        if data.trade.buy[0].profit > data.trade.buy[0].top_profit :
            data.trade.buy[0].top_value = helper.data.depth.base.nPrice
            data.trade.buy[0].top_profit = data.trade.buy[0].profit
            data.trade.buy[0].profit_back = 0
            data.trade.buy[0].profit_back_max = 0
        else :
            data.trade.buy[0].profit_back = data.trade.buy[0].top_profit - data.trade.buy[0].profit
            if  data.trade.buy[0].profit_back > data.trade.buy[0].profit_back_max :
                data.trade.buy[0].profit_back_max = data.trade.buy[0].profit_back

        if helper.data.depth.base.nPrice < data.trade.buy[0].raw_stop :
            return helper.data.depth.base.bid_ask.Ask - helper.bundle.ins.info.product.price_tick

        return 0

    def CheckCloseSell(self,data,helper):
        if data.trade.sell[0].dir == 0 :
            return 0
        if helper.bundle.trade_limit.time_info.current_state != 1: #lib.TradeTimeType_Invalid:
            #print(helper.bundle.trade_limit.time_info.current_state)
            return helper.data.depth.base.bid_ask.Ask
        
        data.trade.sell[0].profit = data.trade.sell[0].raw_price - helper.data.depth.base.nPrice 
        if data.trade.sell[0].profit > data.trade.sell[0].stop_profit:
            return helper.data.depth.base.bid_ask.Bid + helper.bundle.ins.info.product.price_tick
        
        if data.trade.sell[0].profit > data.trade.sell[0].top_profit :
            data.trade.sell[0].top_value = helper.data.depth.base.nPrice
            data.trade.sell[0].top_profit = data.trade.sell[0].profit
            data.trade.sell[0].profit_back = 0
            data.trade.sell[0].profit_back_max = 0
        else :
            data.trade.sell[0].profit_back = data.trade.sell[0].top_profit - data.trade.sell[0].profit
            if  data.trade.sell[0].profit_back > data.trade.sell[0].profit_back_max :
                data.trade.sell[0].profit_back_max = data.trade.sell[0].profit_back

        if helper.data.depth.base.nPrice > data.trade.sell[0].raw_stop :
            return helper.data.depth.base.bid_ask.Bid + helper.bundle.ins.info.product.price_tick

        return 0



    def dual_factor_trading_strategy(self,data,helper,current_factors):
        """
        基于iTurnover_derviation_factor和mid_price_deviation_factor的高频交易策略
        
        参数:
            current_factors: 数组，包含6个当前因子值 [mid_price_1, mid_price_2, mid_price_4, iTurnover_1, iTurnover_2, iTurnover_4]
            mid_price_10pct: mid_price因子的10%阈值数组 [top10%_1, top10%_2, top10%_4, bottom10%_1, bottom10%_2, bottom10%_4]
            iTurnover_10pct: iTurnover因子的10%阈值数组 [top10%_1, top10%_2, top10%_4, bottom10%_1, bottom10%_2, bottom10%_4]
            mid_price_20pct: mid_price因子的20%阈值数组 [top20%_1, top20%_2, top20%_4, bottom20%_1, bottom20%_2, bottom20%_4]
            iTurnover_20pct: iTurnover因子的20%阈值数组 [top20%_1, top20%_2, top20%_4, bottom20%_1, bottom20%_2, bottom20%_4]
            current_price: 当前价格
            position: 当前持仓状态，0表示无仓位，1表示多仓，-1表示空仓
            entry_price: 开仓价格，如果没有仓位则为None
            
        返回:
            字典，包含交易决策信息:
                {
                    'action': 'buy'/'sell'/'close'/'hold',  # 交易动作
                    'position': 新的持仓状态,
                    'entry_price': 开仓价格,
                    'reason': 交易原因
                }
        """
        if data.strategy_cache.current_day != helper.data.depth.base.nTradeDay:
            data.strategy_cache.pre_day = data.strategy_cache.current_day
            data.strategy_cache.current_day = helper.data.depth.base.nTradeDay
        # 拆分当前因子值
        #mid_price_1, mid_price_2, mid_price_4, iTurnover_1, iTurnover_2, iTurnover_4 = current_factors
        BuySellPressure1 = current_factors
        print("price=",helper.data.depth.base.nPrice/10000," Ask=",helper.data.depth.base.bid_ask.Ask/10000," Bid=",helper.data.depth.base.bid_ask.Bid/10000," Pressure=",BuySellPressure1)
        if data.trade.can_trade == 0:
            return #当前合约状态不可交易
        if data.trade.dir == 0:

            if helper.bundle.trade_limit.time_info.current_state != 1: #lib.TradeTimeType_Open:
                return 
            #无仓，检测是否可以开仓
            if BuySellPressure1 >= 3 :
                #print("做多信号")
                #result['reason'] = f'做多信号: {factors_in_top10}个因子在前10%'
                open_price = helper.data.depth.base.bid_ask.Bid + 1*helper.bundle.ins.info.product.price_tick

                data.trade.dir = 1
                data.trade.trade_vol = 0
                data.strategy_cache.check_close_index = 0
                StrategyTrade.doOpenTrade(data,helper,1,open_price,0)
                data.strategy_cache.top_value = helper.data.depth.base.bid_ask.Ask
                return
            
            if BuySellPressure1 <= -3:

                #print("做空信号")
                #result['reason'] = f'做空信号: {factors_in_bottom10}个因子在后10%'
                open_price = helper.data.depth.base.bid_ask.Ask - 1*helper.bundle.ins.info.product.price_tick
                
                data.trade.dir = -1
                data.trade.trade_vol = 0
                StrategyTrade.doOpenTrade(data,helper,-1,open_price,0)
                data.strategy_cache.check_close_index = 0
                data.strategy_cache.top_value = helper.data.depth.base.bid_ask.Bid
                return 
            return

        data.strategy_cache.check_close_index += 1
        if data.trade.trade_vol == 0:
            if data.strategy_cache.check_close_index > 4:
                if data.trade.dir > 0:
                    StrategyTrade.doCancelOpen(data,helper,data.trade.buy[0])
                else:
                    StrategyTrade.doCancelOpen(data,helper,data.trade.sell[0])
            return
        
        if data.strategy_cache.check_close_index < 4:
            return

        if data.trade.trade_vol != 0:
            if data.trade.dir > 0:
                if data.trade.closing_force == 1:
                    StrategyTrade.doChangeBuyClosePrice(data,helper,helper.data.depth.base.bid_ask.Bid,0)
                elif BuySellPressure1 <= 1 or data.trade.buy[0].profit_back >= 4*helper.bundle.ins.info.product.price_tick:# and BuySellPressure2 <= data.strategy_cache.percentiles_dict1[1]):
                    StrategyTrade.doChangeBuyClosePrice(data,helper,helper.data.depth.base.bid_ask.Bid,0)
                    data.trade.closing_wait2 = 0
                    data.trade.closing_force = 1
            else:
                if data.trade.closing_force == 1:
                    StrategyTrade.doChangeSellClosePrice(data,helper,helper.data.depth.base.bid_ask.Ask,0)
                elif BuySellPressure1 >= -1 or data.trade.sell[0].profit_back >= 4*helper.bundle.ins.info.product.price_tick:# and BuySellPressure2 >= data.strategy_cache.percentiles_dict1[2]):
                    StrategyTrade.doChangeSellClosePrice(data,helper,helper.data.depth.base.bid_ask.Ask,0)
                    data.trade.closing_wait2 = 0
                    data.trade.closing_force = 1

        data.trade.closing_wait2 += 1
