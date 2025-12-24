import numpy as np
import pandas as pd
def calculate_price_acceleration_factor(np_arr, period, max_period):
    """
    计算价格加速度因子 (PriceAcceleration)
    
    价格加速度是一种衡量价格变化速率变化的高频因子，可以帮助交易者识别价格趋势的增强或减弱。
    这个因子基于物理学中加速度的概念：不仅关注价格的变化（速度），还关注这种变化本身的变化（加速度）。
    
    数学定义:
    PAcc = 平均值[(Pt - Pt-1) - (Pt-1 - Pt-2)] / Pt-2
    
    其中:
    - Pt 是t时刻的价格
    
    参数:
        data: 包含LastPrice列的DataFrame
        
    返回:
        价格加速度因子值
    """
    prices = np_arr[0][-period:]
    first_diff = np.diff(prices)
    second_diff = np.diff(first_diff)
    denom = prices[:-2].copy()
    acceleration = second_diff / denom
    return np.mean(acceleration)