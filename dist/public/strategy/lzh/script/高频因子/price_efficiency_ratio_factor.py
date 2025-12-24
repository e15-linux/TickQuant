import numpy as np
import pandas as pd

def calculate_price_efficiency_ratio_factor(np_arr, period, max_period):
    """
    计算价格效率比率因子 (Price Efficiency Ratio, PER)
    
    价格效率比率是一种高频交易因子，用于衡量价格变动的效率。
    它比较了价格净变动与价格总变动的比率，反映价格运动的方向性强度。
    
    计算公式:
    PER(t,n) = |P_t - P_{t-n}| / Σ|P_i - P_{i-1}|
    
    其中:
    - P_t 是当前时刻的价格
    - P_{t-n} 是n个时间单位之前的价格
    - Σ|P_i - P_{i-1}| 是期间所有价格变动绝对值的总和
    
    经济学意义:
    - 值接近1表示价格变动高度有效，几乎沿单一方向移动
    - 值接近0表示价格变动低效，存在大量来回波动
    - 可用于识别趋势的强度和质量
    
    参数:
        np_arr: 包含价格数据的numpy数组
        period: 计算周期
        max_period: 最大周期
        
    返回:
        float: 价格效率比率因子值，无法计算时返回0.0
    """

    # 获取最近period个价格数据
    prices = np_arr[1][-period:]
    net_price_change = prices[-1] - prices[0]
    
    # 计算总价格变动（所有相邻价格差的绝对值之和）
    total_price_movement = np.sum(np.abs(np_arr[0][-period+1:]))
    
    # 计算价格效率比率
    per = net_price_change / total_price_movement
    
    # 确保结果在有效范围内（0到1之间）
    per = max(0.0, min(1.0, per))
    
    return per