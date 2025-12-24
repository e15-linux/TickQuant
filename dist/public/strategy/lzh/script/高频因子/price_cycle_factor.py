import numpy as np
import pandas as pd

def calculate_price_cycle_factor(np_arr, period, max_period):
    """
    计算价格平均周期因子 (Price Cycle Factor, PCF)
    
    价格平均周期因子是一种高频交易因子，用于估计价格完成一个完整周期所需的平均时间。
    它通过计算价格方向变化的频率来推断市场的周期性特征。
    
    计算公式:
    Cycle(t,n) = n / (SignChanges(P_{t-n:t})/2)
    
    其中:
    - n 是样本窗口大小
    - SignChanges(P_{t-n:t}) 是价格序列中方向变化的次数
    - 除以2是因为一个完整周期包含上升和下降两个方向变化
    
    经济学意义:
    - 较大的周期因子值表示市场变化较慢，趋势持续时间较长
    - 较小的周期因子值表示市场变化频繁，可能处于振荡或高波动状态
    - 可用于识别市场周期的变化，优化交易时机
    
    参数:
        data: DataFrame，包含价格(LastPrice)数据
        
    返回:
        float: 价格平均周期因子值，无法计算时返回NaN
    """
    price_diff = np_arr[0][-period:]
    signs = np.sign(price_diff)
    signs = signs[signs != 0]
    sign_diff = np.diff(signs)
    sign_changes = np.sum(sign_diff != 0)
    if sign_changes == 0:
        return float(period)
    cycle_factor = (period * 2) / sign_changes
    
    return cycle_factor