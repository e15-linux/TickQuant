import numpy as np

def calculate_volume_all_factor(np_arr, period ,max_period):
    """
    计算总成交量因子 (VolumeAll)
    
    总成交量因子代表整个数据集的总成交量。
    
    由于输入的是累积成交量，总成交量等于最后一个时间点的累积成交量减去第一个时间点的累积成交量，
    或者计算每个时间点实际成交量（相邻累积成交量的差值）的总和。
    
    参数:
        data: 包含Volume列(累积成交量)的DataFrame
        
    返回:
        总成交量因子值
    """
    # 计算每个时间点的实际成交量（相邻累积成交量的差值）
    volume_deltas = np_arr[0][-period:]
    total_volume = np.sum(volume_deltas)
    
    return total_volume