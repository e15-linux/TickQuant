import numpy as np

def calculate_weighted_short_term_reversal_factor(np_arr, period ,max_period):
    """
    计算加权短期反转因子 (Weighted Short-Term Reversal)
    
    加权短期反转因子通过对历史收益率进行加权求和，预测未来价格的短期反转趋势。
    该因子使用二次递减权重，给予更近期的收益率更高的权重。
    
    计算公式:
    WSTR(t, n) = -∑(wi × rt-i)，从i=1到n
    
    其中:
    - rt-i 是t-i时刻的收益率
    - wi 是权重，使用二次递减权重：wi = (n-i+1)² / ∑((n-j+1)²)
    - 负号表示期望与历史收益率相反的方向
    
    参数:
        data: 包含价格数据的DataFrame，需要包含LastPrice列
        
    返回:
        float: 加权短期反转因子值
    """
    returns = np_arr[0][-period:]
    weights = np.array([(period-i)*(period-i) for i in range(period)])
    weights_sum = np.sum(weights)
    normalized_weights = weights / weights_sum
    weighted_sum = -np.sum(normalized_weights * returns)
    return weighted_sum 