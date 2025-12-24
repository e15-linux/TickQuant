import numpy as np
import pandas as pd

def calculate_momentum_decay_factor(np_arr, period, max_period):
    """
    计算动量衰减因子 (Momentum Decay)
    
    动量衰减因子通过比较不同时间段的累积收益率，
    衡量价格趋势的持续性和动量的衰减程度。
    
    计算公式:
    MD(t, n, m) = rt-n,t-m / rt-m,t
    
    其中:
    - rt-n,t-m 是从t-n到t-m时间段的累积收益率(较早期间)
    - rt-m,t 是从t-m到t时间段的累积收益率(较近期间)
    - n > m > 0
    
    本实现中，近期数据区间长度设为数据总长度的一半。
    
    参数:
        data: 包含价格数据的DataFrame，需要包含LastPrice列
        
    返回:
        float: 动量衰减因子值
    """
    front=period//2
    price_front = np_arr[0][-period:-front]
    price_back = np_arr[0][-front:]
    log_return_front = np.log(price_front[-1] / price_front[0])
    log_return_back = np.log(price_back[-1] / price_back[0])
    if log_return_front == 0:
        return np.nan
    return log_return_back / log_return_front