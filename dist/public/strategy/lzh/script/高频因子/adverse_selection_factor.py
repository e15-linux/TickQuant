import pandas as pd
import numpy as np

def calculate_adverse_selection_factor(np_arr,period,max_period):
    """
    计算逆向选择指标 (Adverse Selection) 因子
    
    逆向选择指标衡量市场场内信息不对称程度和交易对手风险。
    
    计算公式:
    AS = 2 × Sign(Qt) × (Pt - Mt)
    
    其中:
    - Sign(Qt) 是交易方向的符号 (+1表示买入，-1表示卖出)
    - Pt 是成交价格 (LastPrice)
    - Mt 是中间价 ((BidPrice1 + AskPrice1)/2)
    
    参数:
        data: 包含价格数据的DataFrame
        
    返回:
        Series，包含逆向选择指标值

    np_arr[0] = nPrice - (Bid+Ask)/2
    np_arr[1] = Trade_Sign

    """

    as_factor = 2 * np_arr[0][-period:] * np_arr[1][-period:]    
    # 计算均值
    as_mean = as_factor.mean()

    return as_mean