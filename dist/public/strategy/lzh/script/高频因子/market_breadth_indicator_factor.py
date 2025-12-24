import numpy as np
import pandas as pd

def calculate_market_breadth_indicator_factor(np_arr, period, max_period):
    """
    计算市场广度指标因子 (Market Breadth Indicator, MBI)
    
    对于单一期货品种，我们通过分析不同时间窗口内的价格波动方向，
    来评估当前市场趋势的一致性和强度。
    
    计算公式:
    MBI(t, n) = (上涨tick数 - 下跌tick数) / 总tick数
    
    经济学意义:
    - 接近+1: 表示市场强烈看涨，几乎所有tick都是上涨的
    - 接近-1: 表示市场强烈看跌，几乎所有tick都是下跌的
    - 接近0: 表示市场中性，上涨和下跌的tick数量大致相等
    
    参数:
        np_arr: 包含价格变动方向数据的数组列表
        period: 计算周期
        max_period: 最大周期
        
    返回:
        float: 市场广度指标因子值
    """
    # 获取价格变动方向数据
    # np_arr[0]应该包含价格变动方向: 1(上涨), -1(下跌), 0(不变)
    price_directions = np_arr[0][-period:]
    
    # 计算上涨和下跌的tick数量
    up_ticks = np.sum(price_directions > 0)
    down_ticks = np.sum(price_directions < 0)
    
    # 计算总的有效tick数(排除不变的tick)
    total_effective_ticks = up_ticks + down_ticks
    
    # 避免除以零
    if total_effective_ticks == 0:
        return 0
    
    # 计算市场广度指标
    mbi = (up_ticks - down_ticks) / total_effective_ticks
    
    return mbi