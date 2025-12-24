import numpy as np
import pandas as pd
def calculate_macd_factor(np_arr,period,max_period):
    """
    计算MACD因子 (Moving Average Convergence Divergence)
    
    MACD是一种趋势跟踪的动量指标，通过比较两个不同周期的指数移动平均线来反映价格的变化趋势。
    
    计算步骤:
    1. 慢线EMA使用全部数据计算
    2. 快线EMA只使用最近一半数据计算
    3. MACD = 快线EMA - 慢线EMA
    
    参数:
        data: 包含LastPrice列的DataFrame，已经包含慢线所需全部数据
        
    返回:
        MACD因子值
    """
    # 设置快线和慢线周期
    slow_period = period  # 使用全部数据
    fast_period = period // 2
    
    # 计算慢线EMA（使用全部数据）
    slow_ema = calculate_ema(np_arr[0][-slow_period:], slow_period)
    
    fast_ema_recent = calculate_ema(np_arr[0][-fast_period:], fast_period)
    
    
    # 计算MACD值
    macd = slow_ema[-1] - fast_ema_recent[-1]
    
    return macd

def calculate_ema(values, period):
    """
    使用NumPy的cumsum高效计算EMA
    """
    alpha = 2.0 / (period + 1)
    
    # 计算权重
    weights = np.power(1 - alpha, np.arange(len(values)))
    
    # 反转权重以便最近的数据获得更高权重
    weights = weights[::-1]
    
    # 计算归一化因子
    weights /= weights.sum()
    
    # 使用卷积计算EMA
    result = np.convolve(values, weights, mode='full')[:len(values)]
    
    return result