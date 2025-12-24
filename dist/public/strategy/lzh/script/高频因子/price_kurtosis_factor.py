import numpy as np

def calculate_price_kurtosis_factor(np_arr, period, max_period):
    """
    计算价格峰度因子 (Price Kurtosis Factor, PKF)
    
    价格峰度因子是一种高频交易因子，用于衡量收益率分布的"尾部厚度"。
    较高的峰度表示极端收益率出现的概率较大，对尾部风险的评估尤为重要。
    
    计算公式:
    Kurtosis(t,n) = (1/n * Σ(r_t-i - r̄)^4) / (1/n * Σ(r_t-i - r̄)^2)^2 - 3
    
    其中:
    - r_t-i 是收益率
    - r̄ 是平均收益率
    - n 是样本数量
    - -3 是为了使正态分布的峰度为0(这种情况下被称为"超峰度")
    
    经济学意义:
    - 高峰度(>0): 表示收益率分布有"厚尾"，极端收益率出现的概率高于正态分布
    - 低峰度(<0): 表示收益率分布有"瘦尾"，极端收益率出现的概率低于正态分布
    - 峰度=0: 表示收益率分布的尾部厚度与正态分布相同
    
    参数:
        data: DataFrame，包含价格(LastPrice)数据
        
    返回:
        float: 价格峰度因子值，无法计算时返回NaN
    """
    return_list = np_arr[0][-period:]
    mean_return = np.mean(return_list)
    kurtosis = np.mean((return_list - mean_return) ** 4) / (np.mean((return_list - mean_return) ** 2) ** 2) - 3
    
    return kurtosis 