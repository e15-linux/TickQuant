import numpy as np
import pandas as pd

def calculate_price_volume_correlation_factor(np_arr, period, max_period):
    """
    计算价格-成交量相关性因子 (Price-Volume Correlation, PVC)
    
    价格-成交量相关性是一种高频交易因子，用于衡量价格和成交量之间的相关性。
    它可以帮助理解市场参与者对价格变动的反应，以及价格运动的质量。
    
    计算公式:
    PVC(t,n) = Corr(P_{t-n:t}, V_{t-n:t})
    
    其中:
    - P_{t-n:t} 是从t-n到t时间段内的价格序列
    - V_{t-n:t} 是从t-n到t时间段内的成交量序列
    - Corr() 是相关系数函数
    
    经济学意义:
    - 正相关: 价格上涨伴随成交量增加，或价格下跌伴随成交量减少，表示趋势较强
    - 负相关: 价格上涨伴随成交量减少，或价格下跌伴随成交量增加，可能表示市场力量减弱
    - 接近零: 价格和成交量几乎无关，可能表示市场处于均衡或缺乏方向性
    
    参数:
        data: DataFrame，包含价格(LastPrice)和成交量(Volume)数据
        
    返回:
        float: 价格-成交量相关性因子值，无法计算时返回NaN
    """
    prices = np_arr[0][-period:]
    volumes = np_arr[1][-period:]
    price_mean = np.mean(prices)
    volume_mean = np.mean(volumes)
    price_dev = prices - price_mean
    volume_dev = volumes - volume_mean
    covariance = np.sum(price_dev * volume_dev)
    price_std = np.sqrt(np.sum(price_dev**2))
    volume_std = np.sqrt(np.sum(volume_dev**2))
    correlation = covariance / (price_std * volume_std)
    return correlation 