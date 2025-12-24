import numpy as np
import pandas as pd

def calculate_trend_inflection_indicator_factor(np_arr, period ,max_period):
    """
    计算趋势扭转指标因子 (Trend Inflection Indicator, TII)
    
    趋势扭转指标是一种高频交易因子，用于识别市场趋势的潜在拐点。
    它通过结合当前收益率、平均收益率的方向以及收益率相对于平均绝对收益率的比例来预测趋势变化。
    
    计算公式:
    TII(t,n) = r_t/MA(|r|,n) × Sign(r_t) × Sign(MA(r,n)_t)
    
    其中:
    - r_t 是当前时刻的收益率
    - MA(|r|,n) 是收益率绝对值的移动平均
    - MA(r,n)_t 是收益率的移动平均
    - Sign() 是符号函数，返回+1（正）、0（零）或-1（负）
    
    经济学意义:
    - 正值表示趋势可能继续，且当前收益率相对于历史波动较大
    - 负值表示趋势可能反转，且当前收益率相对于历史波动较大
    - 绝对值越大表示信号越强
    - 当r_t和MA(r,n)_t符号相同时为正，不同时为负
    
    参数:
        data: DataFrame，包含价格(LastPrice)数据
        
    返回:
        float: 趋势扭转指标因子值，无法计算时返回NaN
    """
    returns = np_arr[0][-period:]
    current_return = returns[-1]
    ma_returns = np.mean(returns)
    ma_abs_returns = np.mean(np.abs(returns))
    sign_current = np.sign(current_return)
    sign_ma = np.sign(ma_returns)
    tii = (current_return / ma_abs_returns) * sign_current * sign_ma
    return tii