import numpy as np

def calculate_volatility_curvature_factor(np_arr, period ,max_period):
    """
    计算波动率曲率 (Volatility Curvature, VC) 因子
    
    波动率曲率是一种高频因子，用于衡量不同时间尺度下波动率的曲率特性，
    通过捕捉波动率结构的非线性变化来预测未来价格走势。
    
    计算公式:
    VC(t, n) = (RV(t, n) - 2 * RV(t, n/2) + RV(t, n/4)) / RV(t, n)
    
    其中:
    - RV(t, n) 是使用n个时间单位窗口计算的时刻t的实现波动率
    - RV(t, n/2) 是使用n/2个时间单位窗口计算的时刻t的实现波动率
    - RV(t, n/4) 是使用n/4个时间单位窗口计算的时刻t的实现波动率
    
    参数:
        data: 包含价格数据的DataFrame，需要包含LastPrice列
        
    返回:
        float: 波动率曲率因子值，无法计算时返回NaN
    """
    returns = np_arr[0][-period:]
    n_full = period
    n_half = period // 2
    n_quarter = period // 4
    rv_full = _calculate_realized_volatility(returns, n_full)
    rv_half = _calculate_realized_volatility(returns[-n_half:], n_half)
    rv_quarter = _calculate_realized_volatility(returns[-n_quarter:], n_quarter)
    vc = (rv_full - 2 * rv_half + rv_quarter) / rv_full
    return vc

def _calculate_realized_volatility(returns, n):
    """
    计算实现波动率
    
    公式：RV(t, n) = √(1/n * Σ(r_{t-i+1}^2))
    
    参数:
        returns: 收益率序列
        n: 窗口大小
        
    返回:
        float: 实现波动率值
    """
    # 计算实现波动率
    rv = np.sqrt(np.mean(returns**2))
    
    return rv 