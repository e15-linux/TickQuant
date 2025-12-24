import numpy as np
import pandas as pd

def calculate_liquidity_consumption_imbalance_factor(np_arr,period,max_period):
    """
    计算流动性消耗不平衡因子 (Liquidity Consumption Imbalance, LCI)
    
    这个因子衡量市场买卖双方的流动性消耗不平衡程度，
    可以提供关于市场方向性压力的信息，对预测短期价格走势有帮助。
    
    计算公式:
    LCI(t) = (V_buy_t / BidVolume1_t) - (V_sell_t / AskVolume1_t)
    
    其中:
    - V_buy_t 是时刻t的买入成交量
    - V_sell_t 是时刻t的卖出成交量
    - BidVolume1_t 是时刻t买一档的挂单量
    - AskVolume1_t 是时刻t卖一档的挂单量
    
    经济学意义:
    - 正值: 买方消耗流动性速度快于卖方，可能预示价格上涨压力
    - 负值: 卖方消耗流动性速度快于买方，可能预示价格下跌压力
    - 接近零: 买卖双方流动性消耗平衡，可能维持当前价格水平
    
    参数:
        data: DataFrame，包含买入成交量(VolumeBuy)、卖出成交量(VolumeSell)、
             买一档挂单量(BidVolume1)和卖一档挂单量(AskVolume1)数据
        
    返回:
        float: 流动性消耗不平衡因子值，无法计算时返回NaN
    """
    bid_ask_volume = np_arr[0][-period:]
    volume = np_arr[1][-period:]
    non_zero_mask = volume > 0
    if not np.any(non_zero_mask):
        return 0
    filtered_bid_ask = bid_ask_volume[non_zero_mask]
    filtered_volume = volume[non_zero_mask]
    lci = np.sum(filtered_bid_ask/filtered_volume)
    return lci 