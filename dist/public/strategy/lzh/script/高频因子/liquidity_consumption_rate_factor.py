import numpy as np
import pandas as pd

def calculate_liquidity_consumption_rate_factor(np_arr,period,max_period):
    """
    计算流动性消耗率因子 (Liquidity Consumption Rate, LCR)
    
    流动性消耗率是一种衡量市场交易活动与可用流动性之间关系的高频交易因子，
    用于反映市场参与者消耗订单簿中现有流动性的速度和深度。
    
    计算公式:
    LCR(t, n) = V_t / (BidVolume1_t + AskVolume1_t)
    
    其中:
    - V_t 是时刻t的成交量
    - BidVolume1_t 是时刻t买一档的挂单量
    - AskVolume1_t 是时刻t卖一档的挂单量
    
    经济学意义:
    - 值较高: 表示市场成交量相对于可用流动性较大，流动性消耗速度快
    - 值较低: 表示市场成交量相对于可用流动性较小，流动性消耗速度慢
    - 变化趋势: 指标上升表示市场流动性压力增加，下降表示市场流动性压力减少
    
    参数:
        data: DataFrame，包含成交量(Volume)、买一档挂单量(BidVolume1)和卖一档挂单量(AskVolume1)数据
        
    返回:
        float: 流动性消耗率因子值，无法计算时返回NaN
    """
    bid_ask_volume = np_arr[0][-period:]
    volume = np_arr[1][-period:]
    non_zero_mask = bid_ask_volume > 0
    if not np.any(non_zero_mask):
        return 0
    filtered_bid_ask = bid_ask_volume[non_zero_mask]
    filtered_volume = volume[non_zero_mask]
    lcr = np.sum(filtered_volume/filtered_bid_ask)
    return lcr 