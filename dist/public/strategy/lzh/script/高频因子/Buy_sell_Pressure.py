import pandas as pd
import numpy as np

def calculate_buy_sell_pressure_indicator(np_arr,period,max_period):
    """
    计算买卖压力指标(Buy-Sell Pressure Indicator, BSP)
    
    买卖压力指标是衡量市场买卖双方力量对比的一个重要技术指标，它通过分析交量与价格变动的关系，揭
    示市场偏倚的供需失衡状况。这个指标对于判断市场趋势的强弱和可能的转折点具有重要价值。
    
    基本概念:
    买卖压力指标的核心思想是：将成交量根据价格变动方向进行加权，来区分买方驱动的成交量和卖方驱动的
    成交量，从而量化市场中买卖双方的相对力量。
    
    计算公式:
    BSP(t,n) = Σ[Vi × Sign(Pi - Pi-1)] / Σ[Vi]
    
    其中:
    - Vi 是时刻i的成交量
    - Pi 是时刻i的价格
    - Sign(Pi - Pi-1) 是价格变动的符号(+1表示上涨，-1表示下跌)
    
    参数:
        data: 包含LastPrice和Volume列的DataFrame
        
    返回:
        买卖压力指标(BSP)值
    """
    sign = np_arr[0][-period:]
    volume = np_arr[1][-period:]
    if np.sum(volume) == 0:
        return 0
    bsp = -1 * np.sum(sign * volume) / np.sum(volume)
    return bsp
