import pandas as pd
import numpy as np

def calculate_volatility_jump_factor(np_arr, period ,max_period):
    """
    计算波动率跳跃因子 (Volatility Jump, VJ)
    
    波动率跳跃因子测量短期与长期已实现波动率之间的差异。
    
    计算公式:
    VJ = |RV(short) - RV(long)|
    RV(t,n) = √(∑r²/n) × √T
    
    参数:
        data: 包含LastPrice列的DataFrame
        
    返回:
        波动率跳跃因子值
    """
    # 计算对数收益率
    returns = np_arr[0][-period:]
    squared_returns = returns ** 2
    
    mid_point = len(squared_returns) // 2
    long_window_returns = squared_returns
    short_window_returns = squared_returns[mid_point:]
    
    # 假设数据是分钟级别的
    T = 252 * 24 * 60 * 240  # 年化因子
    
    # 计算长期已实现波动率
    n_long = len(long_window_returns)
    rv_long = np.sqrt(long_window_returns.sum() / n_long) * np.sqrt(T)
    
    # 计算短期已实现波动率
    n_short = len(short_window_returns)
    rv_short = np.sqrt(short_window_returns.sum() / n_short) * np.sqrt(T)
    
    # 计算波动率跳跃：短期波动率与长期波动率的绝对差
    vj = abs(rv_short - rv_long)
    
    return vj