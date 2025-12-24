import numpy as np
import pandas as pd

def calculate_liquidity_efficiency_ratio_factor(np_arr,period,max_period):
    """
    计算流动性效率比率 (Liquidity Efficiency Ratio, LER)
    
    流动性效率比率是一种高频因子，用于衡量当前市场流动性效率相对于历史水平的变化。
    该指标通过比较当前的"单位价格变动所需成交量"与历史平均水平，评估市场流动性的效率。
    
    计算公式:
    LER(t, n) = (V_t / |P_t - P_{t-1}|) / MA(V / |ΔP|, n)_{t-1}
    
    其中:
    - V_t 是当时刻的成交量
    - |P_t - P_{t-1}| 是价格的绝对变动
    - MA(V / |ΔP|, n)_{t-1} 是过去所有可用数据点(除当前点外)的(V / |ΔP|)平均值
    
    经济学意义:
    - 值大于1: 表示当前流动性效率高于历史平均，市场可以以较少的价格波动吸收交易量
    - 值小于1: 表示当前流动性效率低于历史平均，市场对交易量的敏感性增加
    
    参数:
        data: 包含价格和成交量数据的DataFrame，需要包含LastPrice和Volume列
        
    返回:
        float: 流动性效率比率因子值，无法计算时返回NaN
    """
    returns = np_arr[0][-period:]  # 收益率
    volume = np_arr[1][-period:]   # 成交量
    
    # 避免除以零
    non_zero_mask = volume > 0
    
    if not np.any(non_zero_mask):
        return 0
    
    filtered_returns = returns[non_zero_mask]
    filtered_volume = volume[non_zero_mask]
    
    # 计算非流动性值 (平均|收益率|/成交量)
    illiquidity = -np.mean(filtered_returns/ filtered_volume)
    
    return illiquidity