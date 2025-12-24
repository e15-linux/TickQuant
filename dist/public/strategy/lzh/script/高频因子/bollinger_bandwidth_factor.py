import numpy as np
import pandas as pd
def calculate_bollinger_bandwidth_factor(np_arr,period,max_period):
    """
    计算布林带宽度因子 (Bollinger Bandwidth)
    
    布林带宽度是一个衡量市场波动性的重要指标，它描述了价格的波动范围相对于平均价格的程度。
    
    计算步骤:
    1. 计算中轨(MA): 当前数据窗口的简单移动平均
    2. 计算当前数据窗口的标准差(σ)
    3. 计算上轨(BBU): MA + k × σ
    4. 计算下轨(BBL): MA - k × σ
    5. 计算布林带宽度(BBW): (BBU - BBL) / MA
    
    参数:
        data: 包含LastPrice列的DataFrame
        k: 标准差的倍数，默认为2
        
    返回:
        布林带宽度因子值(BBW)
    """
    # 计算移动平均(MA)
    LastPrice = np_arr[0][-period:]
    ma = LastPrice.mean()
    # 计算标准差(σ)
    std = LastPrice.std()
    
    # 计算上轨(BBU)和下轨(BBL)
    upper_band = ma + 2 * std
    lower_band = ma - 2 * std
    
    # 计算布林带宽度(BBW)
    epsilon = 1e-11  # 防止除零错误
    bbw = (upper_band - lower_band) / (ma + epsilon)
    
    return bbw