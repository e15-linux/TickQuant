import numpy as np

def calculate_vwap_deviation_factor(np_arr, period ,max_period):
    """
    计算交易量加权平均价格偏差 (VWAP Deviation) 因子
    
    交易量加权平均价格偏差衡量当前价格相对于交易量加权平均价格(VWAP)的偏离程度。
    这个因子可以帮助识别价格的短期超买超卖状态，并预测可能的价格回归机会。
    
    计算公式:
    VWAPD = (LastPrice - VWAP) / VWAP
    VWAP = Σ(P_i × V_i) / Σ V_i
    
    其中:
    - P_i 是第i个时间点的价格
    - V_i 是第i个时间点的实际交易量
    
    参数:
        data: 包含LastPrice和Volume列的DataFrame
        
    返回:
        VWAP偏差因子值
    """
    bid = np_arr[0][-period:]
    ask = np_arr[1][-period:]
    bid_volume = np_arr[2][-period:]
    ask_volume = np_arr[3][-period:]
    vwap = (np.sum(bid * ask_volume) + np.sum(ask * bid_volume)) / np.sum(bid_volume + ask_volume)
    return (vwap - np_arr[4][-1]) *1000000/ np_arr[4][-1]