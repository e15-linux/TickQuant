import numpy as np
import pandas as pd

def calculate_market_impact_cost_factor(np_arr, period, max_period):
    """
    计算市场影响成本因子 (Market Impact Cost, MIC)
    
    市场影响成本是一种衡量交易行为对价格产生影响度的高频交易因子，
    它量化了当前交易价格相对于历史成交量加权平均价格的偏离程度，
    有助于评估交易时机和执行效率。
    
    计算公式:
    MIC(t) = [P_t - VWAP_{:t-1}] / VWAP_{:t-1}
    
    其中:
    - P_t 是当前时刻t的交易价格
    - VWAP_{:t-1} 是从数据开始到t-1时间点的成交量加权平均价格
    
    经济学意义:
    - 正值: 表示当前价格高于历史VWAP，可能存在买入压力或流动性不足
    - 负值: 表示当前价格低于历史VWAP，可能存在卖出压力或流动性过剩
    - 绝对值大小: 反映了价格偏离的程度，值越大说明市场影响成本越高
    
    参数:
        data: DataFrame，包含价格(LastPrice)和成交量(Volume)数据
        
    返回:
        float: 市场影响成本因子值，无法计算时返回NaN
    """
    price = np_arr[0][-1]
    vwap = np.sum(np_arr[0][-period:] * np_arr[1][-period:]) / np.sum(np_arr[1][-period:])
    if np.sum(np_arr[1][-period:]) == 0:
        return 0
    return (vwap - price)*1000000 / price