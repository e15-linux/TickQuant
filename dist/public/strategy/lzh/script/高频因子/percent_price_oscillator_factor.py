import numpy as np
import pandas as pd

def calculate_percent_price_oscillator_factor(np_arr, period, max_period):
    """
    计算价格偏离均线百分比因子 (Percent Price Oscillator, PPO)
    
    价格偏离均线百分比是一种动量型技术指标，它测量价格相对于移动平均线的百分比偏离程度，
    用于判断市场趋势的方向和强度。
    
    计算公式:
    PPO = [EMA_short - EMA_long] / EMA_long × 100
    
    其中:
    - EMA_short 是短期指数移动平均线（使用前半部分数据）
    - EMA_long 是长期指数移动平均线（使用全部数据）
    
    参数:
        np_arr: 包含价格数据的numpy数组列表
        period: 当前计算周期
        max_period: 最大周期
        
    返回:
        float: 价格偏离均线百分比因子值
    """
    # 获取价格数据
    prices = np_arr[0][-period:]
    
    # 设置短期和长期周期
    long_period = len(prices)
    short_period = max(long_period // 2, 2)  # 确保至少有2个点
    
    # 如果数据量不足，返回0
    if long_period < 4:  # 至少需要4个点才能计算有意义的结果
        return 0.0
    
    # 将numpy数组转换为pandas Series
    prices_series = pd.Series(prices)
    
    # 计算短期EMA（只使用后半部分数据）
    short_data = prices_series.iloc[-short_period:]
    short_ema = short_data.ewm(span=short_period, adjust=False).mean().iloc[-1]
    
    # 计算长期EMA（使用全部数据）
    long_ema = prices_series.ewm(span=long_period, adjust=False).mean().iloc[-1]
    
    # 计算价格偏离均线百分比(PPO)
    epsilon = 1e-10  # 防止除零错误
    ppo = (short_ema - long_ema) / (long_ema + epsilon) * 100
    
    # 限制极端值
    max_ppo = 30.0  # 限制最大值，可根据实际情况调整
    return max(-max_ppo, min(max_ppo, ppo))