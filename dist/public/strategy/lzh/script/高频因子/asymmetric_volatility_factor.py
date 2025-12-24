import numpy as np
import pandas as pd
def calculate_asymmetric_volatility_factor(np_arr,period,max_period):
    """
    计算不对称波动率因子 (Asymmetric Volatility Factor, AVF)
    
    不对称波动率因子是一种高频交易因子，用于衡量市场上涨期间与下跌期间波动性的差异。
    这个因子基于市场中一个重要的现象：市场下跌时的波动率通常高于市场上涨时的波动率，
    这种现象被称为"波动率不对称性"或"杠杆效应"。
    
    计算公式:
    AVF(t,n) = σ(r⁺_{t:t+n}) / σ(r⁻_{t:t+n})
    
    其中:
    - σ(r⁺_{t:t+n}) 是正收益率的标准差（上涨期间的波动率）
    - σ(r⁻_{t:t+n}) 是负收益率的标准差（下跌期间的波动率）
    
    经济学意义:
    - AVF > 1: 表示上涨期间的波动率高于下跌期间，可能反映市场乐观情绪或看涨动能
    - AVF < 1: 表示下跌期间的波动率高于上涨期间，符合经典的杠杆效应，反映市场恐慌或风险规避
    - AVF ≈ 1: 表示上涨和下跌期间的波动率相似，市场可能处于相对平衡状态
    
    参数:
        data: DataFrame，包含价格(LastPrice)数据
        
    返回:
        float: 不对称波动率因子值，无法计算时返回NaN
    """
    postive_returns = np_arr[0][-period:]
    negative_returns = np_arr[1][-period:]

    pos_valid = postive_returns[postive_returns > 0]
    neg_valid = abs(negative_returns[negative_returns < 0])
    pos_vol = 0
    neg_vol = 0
    if len(pos_valid) >= 2 and len(neg_valid) >= 2:
        pos_vol = np.std(pos_valid)
        neg_vol = np.std(neg_valid)
        if neg_vol > 0:
            avf = pos_vol / neg_vol
            return min(avf,10)
        else:
            return 10
    elif len(pos_valid) < 2 and len(neg_valid) >= 2:
        return 0.01
    elif len(pos_valid) >= 2 and len(neg_valid) < 2:
        return 10
    else:
        return 1