import numpy as np

def calculate_mid_price_deviation_factor(np_arr, period, max_period):

    # 获取最新的成交价、买价和卖价
    last_price = np_arr[0][-period:]
    mid_price = np_arr[1][-period:]
    
    deviation = (mid_price - last_price) / last_price * 10000
    
    return np.mean(deviation)

