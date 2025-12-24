import numpy as np

def calculate_volume_spread_correlation_factor(np_arr, period ,max_period):
    """
    计算交易量-价差相关性因子 (Volume-Spread Correlation, VSC)
    
    交易量-价差相关性是一种高频交易因子，用于衡量交易量和买卖价差之间的相关性。
    它可以帮助理解市场流动性的动态变化，以及市场深度和交易成本的关系。
    
    计算公式:
    VSC(t,n) = Corr(V_{t-n:t}, Spread_{t-n:t})
    
    其中:
    - V_{t-n:t} 是从t-n到t时间段内的交易量序列
    - Spread_{t-n:t} 是从t-n到t时间段内的买卖价差序列
    - Corr() 是相关系数函数
    
    经济学意义:
    - 负相关: 交易量增加时价差减少，表示流动性提供者活跃，市场深度增加
    - 正相关: 交易量增加时价差增加，可能表示信息不对称或市场压力增加
    - 接近零: 交易量和价差几乎无关，可能表示市场结构稳定
    
    参数:
        data: DataFrame，包含成交量(Volume)、买一价(BidPrice1)和卖一价(AskPrice1)数据
        
    返回:
        float: 交易量-价差相关性因子值，无法计算时返回NaN
    """
    volumes = np_arr[0][-period:]
    spreads = np_arr[1][-period:]
    vol_mean = np.mean(volumes)
    spread_mean = np.mean(spreads)
    vol_dev = volumes - vol_mean
    spread_dev = spreads - spread_mean
    covariance = np.sum(vol_dev * spread_dev)
    vol_std = np.sqrt(np.sum(vol_dev**2))
    spread_std = np.sqrt(np.sum(spread_dev**2))
    denominator = vol_std * spread_std
    if denominator == 0:
        return 0.0
    correlation = covariance / denominator
    return correlation 