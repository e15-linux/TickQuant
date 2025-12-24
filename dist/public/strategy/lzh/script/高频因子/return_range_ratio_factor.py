import numpy as np
import pandas as pd

def calculate_return_range_ratio_factor(np_arr, period, max_period):
    """
    计算收益率范围比率 (Return Range Ratio)
    
    收益率范围比率(Return Range Ratio, RRR)是一种高频交易因子，用于衡量价格收益率的极值分布特性与
    波动率的关系，帮助交易者识别价格运动的均衡性和极端行为。
    
    计算公式:
    RRR(t, n) = (MAX(r_{t-n}) - MIN(r_{t-n})) / (RV(t, n) × sqrt(n))
    
    其中:
    - r_{t-n} 是从t到t-n时间窗口内的收益率序列
    - MAX(r_{t-n})是窗口内的最大收益率
    - MIN(r_{t-n})是窗口内的最小收益率
    - RV(t, n)是已实现波动率，通常计算为 sqrt(1/n * sum(r_{t-i}^2))
    - sqrt(n) 是时间尺度调整因子
    
    参数:
        data: 包含价格数据的DataFrame，需要包含LastPrice列
        
    返回:
        float: 收益率范围比率因子值
    """
    return_=np_arr[0][-period:]
    max_return = np.max(return_)
    min_return = np.min(return_)
    RV = np.sqrt(np.sum(return_**2)/period)
    return_range_ratio = (max_return - min_return) / (RV * np.sqrt(period))
    return return_range_ratio 