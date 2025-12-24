import numpy as np
import pandas as pd

def calculate_directional_trading_energy_factor(np_arr,period,max_period):
    """
    计算方向性交易能量因子 (Directional Trading Energy, DTE)
    
    方向性交易能量是一种高频交易因子，用于衡量价格变动方向上的交易能量，
    通过将交易量与价格变动的平方相乘，测量市场中价格变动的能量水平。
    
    计算公式:
    DTE(t) = Σ V_{i} × (P_{i} - P_{i-1})²
    
    其中:
    - V_{i} 是时刻i的成交量
    - P_{i} - P_{i-1} 是时刻i的价格变动
    - 此公式对所有输入数据中的记录进行求和
    
    经济学意义:
    - 较高的DTE值表示市场在价格变动方向上的能量较强，可能预示趋势的强化
    - 较低的DTE值表示市场在价格变动方向上的能量较弱，可能预示趋势的减弱
    - DTE可用于识别市场中的动量和波动性模式
    
    参数:
        data: DataFrame，包含价格(LastPrice)和成交量(Volume)数据，假设数据已经是滚动处理过的
        
    返回:
        float: 方向性交易能量因子值，无法计算时返回NaN
    """
    # 确保数据中包含必要的列
    square_price = np_arr[0][-period:]
    volume = np_arr[1][-period:]
    total_energy = np.sum(square_price * volume)
    return total_energy