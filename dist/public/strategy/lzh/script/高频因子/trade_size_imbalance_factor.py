import numpy as np

def calculate_trade_size_imbalance_factor(np_arr, period ,max_period):
    """
    计算交易规模不平衡因子 (Trade Size Imbalance, TSI)
    
    交易规模不平衡是一种高频交易因子，它通过比较买入和卖出交易的平均规模来衡量市场买卖力量的不平衡程度。
    可以揭示市场参与者的行为模式和潜在的价格走势。
    
    计算公式:
    TSI(t) = AvgSize(Buys)_t / AvgSize(Sells)_t
    
    使用订单簿数据中的买一档量和卖一档量：
    TSI(t) = Avg(BidVolume1)_t / Avg(AskVolume1)_t
    
    其中:
    - Avg(BidVolume1)_t 是所有数据点的买一档量平均值
    - Avg(AskVolume1)_t 是所有数据点的卖一档量平均值
    
    经济学意义:
    - 值大于1: 表示买方力量相对更强，可能预示价格上涨
    - 值小于1: 表示卖方力量相对更强，可能预示价格下跌
    - 值接近1: 表示买卖力量相对平衡
    - 极端值: 可能表示市场情绪异常或流动性不平衡
    
    参数:
        data: DataFrame，包含买一档量(BidVolume1)和卖一档量(AskVolume1)数据
        
    返回:
        float: 交易规模不平衡因子值，无法计算时返回NaN
    """
    bid_volume = np_arr[0][-period:]
    ask_volume = np_arr[1][-period:]
    tsi = np.mean(bid_volume) / np.mean(ask_volume)
    return tsi 