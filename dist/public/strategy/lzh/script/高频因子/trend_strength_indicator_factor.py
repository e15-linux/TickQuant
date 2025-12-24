import numpy as np
import pandas as pd

def calculate_trend_strength_indicator_factor(np_arr, period ,max_period):
    """
    计算趋势强度指标 (Trend Strength Indicator)
    
    趋势强度指标是一种用于测量价格走势一致性或方向稳定性的高频交易因子。
    它能够帮助交易者识别市场趋势的强度，判断当前趋势是否可能持续，以及潜在的趋势转折点。
    
    计算公式:
    TS(t, n) = |∑(Sign(r_{t-i+1}))| / ∑(1)
    
    其中:
    - r_{t-i+1} 是t-i+1时刻的收益率
    - Sign() 是符号函数，返回+1(正收益率)、-1(负收益率)或0(无变化)
    - n 是回溯窗口大小，由数据长度决定
    
    指标值的范围为[0,1]:
    - 接近1表示强趋势市场(价格变动方向高度一致)
    - 接近0表示无趋势或震荡市场(价格上涨下跌次数接近均衡)
    
    参数:
        data: 包含价格数据的DataFrame，需要包含LastPrice列
        
    返回:
        float: 趋势强度指标值，范围为[0,1]
    """
    returns = np_arr[0][-period:]
    signs = np.sign(returns)
    sign_sum = signs.sum()
    trend_strength = (sign_sum) / period
    return trend_strength 