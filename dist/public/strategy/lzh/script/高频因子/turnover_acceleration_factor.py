import numpy as np

def calculate_turnover_acceleration_factor(np_arr, period ,max_period):
    """
    计算成交额加速度因子 (TurnoverAcceleration)
    
    成交额加速度是一种衡量成交额变化速率变化的高频因子，可以帮助交易者识别成交热度趋势的增强或减弱。
    
    数学定义:
    TAcc = 平均([(T_t - T_t-1) - (T_t-1 - T_t-2)] / T_t-2)
    
    其中:
    - T_t 是t时刻的成交额
    
    参数:
        data: 包含Turnover列的DataFrame
        
    返回:
        成交额加速度因子值
    """
    turnover = np_arr[0][-(period+2):]
    first_diff = np.diff(turnover)
    second_diff = np.diff(first_diff)
    t_minus_2 = turnover[:-2]
    non_zero_mask = (t_minus_2 != 0)
    normalized_acceleration = np.zeros_like(second_diff, dtype=float)
    normalized_acceleration[non_zero_mask] = second_diff[non_zero_mask] / t_minus_2[non_zero_mask]
    avg_acceleration = np.mean(normalized_acceleration[-period:])
    return avg_acceleration