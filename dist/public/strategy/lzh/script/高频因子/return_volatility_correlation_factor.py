import numpy as np
import pandas as pd

def calculate_RV(np_arr, period ,max_period):
    """
    计算收益-波动率相关性因子 (Return-Volatility Correlation, RVC)
    
    收益-波动率相关性是一种高频交易因子，用于衡量收益率和波动率之间的相关性。
    它可以帮助理解市场风险溢价的动态变化，以及投资者对风险的态度。
    
    计算公式:
    RVC(t,n) = Corr(r_{t-n:t}, RV_{t-n:t})
    
    其中:
    - r_{t-n:t} 是从t-n到t时间段内的收益率序列
    - RV_{t-n:t} 是从t-n到t时间段内的已实现波动率序列
    - Corr() 是相关系数函数
    
    首先计算滚动窗口的已实现波动率:
    RV_i = sqrt(Σ r_j^2)，其中j是窗口内的所有点
    - 波动率计算窗口大小取为数据长度的一半
    
    经济学意义:
    - 负相关: 收益率上升时波动率下降，表示市场风险溢价较低，常见于牛市
    - 正相关: 收益率上升时波动率上升，表示市场风险偏好增加，可能不稳定
    - 接近零: 收益率和波动率几乎无关，可能表示市场处于转换期
    
    参数:
        data: DataFrame，包含价格(LastPrice)数据
        
    返回:
        float: 收益-波动率相关性因子值，无法计算时返回NaN
    """
    Return = np_arr[0][-period:]
    RV = np.sqrt(np.sum(Return**2)/period)
    return RV 