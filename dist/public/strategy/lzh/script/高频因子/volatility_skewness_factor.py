import numpy as np

def calculate_volatility_skewness_factor(np_arr, period ,max_period):
    """
    计算波动率偏度因子 (Volatility Skewness, VSK)
    
    波动率偏度度量了收益率分布的不对称性，用于衡量股价波动的不对称性。
    正偏度表示分布有向右的长尾（更多异常大的正收益）
    负偏度表示分布有向左的长尾（更多异常大的负收益）
    
    计算公式:
    VSK = (1/n) * Σ[(r - r̄)³/σ³]
    
    其中:
    - r 是收益率
    - r̄ 是收益率的平均值
    - σ 是收益率的标准差
    - n 是样本数量
    
    参数:
        data: 包含LastPrice列的DataFrame
        
    返回:
        波动率偏度因子值
    """
    returns = np_arr[0][-period:]
    mean_return = np.mean(returns)
    std_dev = np.std(returns)
    standardized_returns = (returns - mean_return) / std_dev
    cubed_deviations = standardized_returns ** 3
    skewness = np.mean(cubed_deviations)
    return skewness