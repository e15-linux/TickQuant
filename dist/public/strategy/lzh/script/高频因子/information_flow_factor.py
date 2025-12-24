import numpy as np
import pandas as pd

def calculate_information_flow_factor(np_arr,period,max_period):
    """
    计算信息流动量因子 (Information Flow, IF)
    
    信息流动量是一种高频交易因子，用于衡量价格变动与买卖价差的关系，
    反映了市场中信息的流动效率。较高的信息流动量表示价格变动相对于买卖价差较大，
    可能意味着市场中有更多的新信息被快速地纳入价格。
    
    计算公式:
    IF(t,n) = Σ|P_i - P_{i-1}| / Σ(BidAskSpread_i)
    
    其中:
    - P_i 是时刻i的价格
    - BidAskSpread_i 是时刻i的买卖价差，即AskPrice_i - BidPrice_i
    
    经济学意义:
    - 较高的IF值表示市场信息效率较高，价格变动较快地反映了新信息
    - 较低的IF值表示市场信息效率较低，价格对新信息的反应较缓慢
    - 可用于评估市场的信息吸收能力和价格发现效率
    
    参数:
        data: DataFrame，包含价格(LastPrice)、买一价(BidPrice1)和卖一价(AskPrice1)数据
        
    返回:
        float: 信息流动量因子值，无法计算时返回NaN
    """
    price_diff = np_arr[0][-period:]
    bid_ask_spread = np_arr[1][-period:]
    if np.sum(bid_ask_spread) == 0:
        return 0
    if_factor = np.sum(abs(price_diff))/np.sum(bid_ask_spread)
    return if_factor
