import numpy as np

def calculate_iTurnover_derviation_factor(np_arr, period, max_period):

    last_price = np_arr[0][-period:]
    last_turnover = np_arr[1][-period:]
    last_tick_volume = np_arr[2][-period:]
    result_array = np.zeros_like(last_price, dtype=float)
    non_zero_volume = last_tick_volume != 0
    
    if np.any(non_zero_volume):
        # 计算这些点的每笔交易均价
        pp = np.zeros_like(last_price, dtype=float)
        pp[non_zero_volume] = last_turnover[non_zero_volume] / last_tick_volume[non_zero_volume]
        # 计算偏差
        derviation = pp - last_price
        
        # 计算相对偏差，只对成交量不为0的点
        result_array[non_zero_volume] = derviation[non_zero_volume] / last_price[non_zero_volume]
    # 计算平均值，包括所有点（包含0值）
    TD = np.mean(result_array)*1000000
    
    return TD