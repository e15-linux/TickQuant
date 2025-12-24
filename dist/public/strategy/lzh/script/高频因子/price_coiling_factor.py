import numpy as np
import pandas as pd

def calculate_price_coiling_factor(np_arr, period, max_period):
    """
    计算价格盘整指标 (Price Coiling Factor, PCF)
    
    价格盘整指标是一种高频交易因子，用于衡量价格在一定时间范围内的盘整程度。
    当价格在一个区间内来回震荡但没有明显的方向性突破时，该指标值较高。
    
    计算公式:
    Coil(t,n) = (∑_{i=1}^{n} |P_{t-i+1} - P_{t-i}|) / |P_t - P_{t-n}|
    
    其中:
    - P_t 是当前价格
    - P_{t-i} 是过去某个时间点的价格
    - n 是分析的窗口大小
    
    经济学意义:
    - 较高的值表示价格在窄幅区间内震荡，可能处于盘整阶段
    - 较低的值（接近1）表示价格有明显的方向性运动
    - 可用于识别潜在的突破前盘整，或判断市场是否处于无方向性阶段
    
    参数:
        data: DataFrame，包含价格(LastPrice)数据
        
    返回:
        float: 价格盘整指标值，无法计算时返回NaN
    """
    price_diff_series = np.sum(np.abs(np_arr[0][-period+1:]))
    net_price_change = np.abs(np_arr[1][-1] - np_arr[1][0])
    if net_price_change < 1e-10:
        return 10
    coiling_factor = price_diff_series / net_price_change
    return coiling_factor 