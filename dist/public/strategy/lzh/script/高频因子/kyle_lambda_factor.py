import numpy as np
import pandas as pd
def calculate_kyle_lambda_factor(np_arr,period,max_period):
    """
    计算Kyle Lambda因子
    
    Kyle Lambda因子表示每单位成交量对价格变动的影响，即价格对成交量的敏感度。
    Lambda值越高，表示市场深度越低，流动性越差；
    Lambda值越低，表示市场深度越高，流动性越好。
    
    计算公式:
    λ = Cov(r_t, V_t) / Var(V_t)
    
    其中:
    - r_t 是价格收益率
    - V_t 是带符号的成交量变化
    - Cov(r_t, V_t) 是收益率和成交量变化的协方差
    - Var(V_t) 是成交量变化的方差
    
    参数:
        data: 包含LastPrice和Volume列的DataFrame
        
    返回:
        Kyle Lambda因子值
    """
    price_return = np_arr[0][-period:]
    volume=np_arr[1][-period:]
    if np.sum(volume) == 0:
        return 0
    lambda_value = np.sum(price_return*volume)/np.sum(volume)
    
    return lambda_value