import numpy as np

def calculate_turnover_change_factor(np_arr, period ,max_period):
    """
    计算成交额变化率因子 (TurnoverChange)
    
    成交额变化率因子衡量了相邻tick之间的成交额变化率。
    
    计算方法:
    1. 计算相邻tick之间的成交额差值
    2. 对所有差值求平均，得到平均成交额变化
    
    参数:
        data: 包含Turnover列的DataFrame
        
    返回:
        成交额变化率因子值
    """
    # 计算相邻tick之间的成交额差值
    turnover = np_arr[0][-period:]
    
    turnover_diff = np.diff(turnover)
    # 计算平均变化率
    avg_turnover_change = np.sum(turnover_diff) / (period-1)
    
    return avg_turnover_change