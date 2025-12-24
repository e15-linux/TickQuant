import numpy as np

def calculate_volatility_ratio_factor(np_arr, period ,max_period):
    """
    计算波动率比率因子 (Volatility Ratio, VRatio)
    
    波动率比率是一种衡量不同时间周期波动率之间的比值的指标，用于识别波动率的相对变化和市场状态转换。
    
    计算公式:
    VRatio = RV(short) / RV(long)
    RV(n) = √(∑r²/n) × √T
    
    其中:
    - RV(short) 是短窗口的已实现波动率（使用数据的后半部分）
    - RV(long) 是长窗口的已实现波动率（使用全部数据）
    - r 是对数收益率
    
    参数:
        data: 包含LastPrice列的DataFrame
        
    返回:
        波动率比率因子值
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
    vratio = rv_short / rv_long
    return vratio