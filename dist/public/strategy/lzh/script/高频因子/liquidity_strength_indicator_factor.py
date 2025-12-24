import numpy as np
import pandas as pd

def calculate_liquidity_strength_indicator_factor(np_arr,period,max_period):
    """
    计算流动性强度指标 (Liquidity Strength Indicator, LSI)
    
    流动性强度指标(LSI)是一种衡量市场流动性质量的高频交易因子，用于评估市场中成交量与价格变动的关系，
    帮助交易者识别流动性环境并优化交易决策。
    
    计算公式:
    LSI(t, n) = Σ(i=1 to n) V_{t-i} / Σ(i=1 to n) |P_{t-i} - P_{t-i-1}| + ε
    
    其中:
    - V_{t-i} 是第t-i个时间点的成交量
    - P_{t-i} 是第t-i个时间点的价格
    - |P_{t-i} - P_{t-i-1}| 是价格的绝对变动
    - ε 是一个很小的正数，用于避免除以零
    - n 是回溯窗口大小，默认使用所有可用数据
    
    参数:
        data: 包含价格和成交量数据的DataFrame，需要包含LastPrice和Volume列
        
    返回:
        float: 流动性强度指标因子值，无法计算时返回NaN
    """
    price_spread = np_arr[0][-period:] 
    volume = np_arr[1][-period:]
    p_s=np.sum(np.abs(price_spread))
    if p_s == 0:
        return 0
    v_s=np.sum(volume)
    return v_s/p_s 