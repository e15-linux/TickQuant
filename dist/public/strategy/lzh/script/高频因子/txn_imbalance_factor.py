import numpy as np
def calculate_txn_imbalance_factor(np_arr, period ,max_period):
    """
    计算成交不平衡因子 (TxnImbalance)
    
    成交不平衡因子衡量了成交量与成交方向的乘积之和与总成交量的比值，
    反映了市场买卖力量的不平衡程度。
    
    公式: TxnImbalance = ∑(Vₜ · Dir_t) / ∑Vₜ
    
    其中:
    - Vₜ 是每个时间点的实际成交量（通过相邻累积成交量差值计算）
    - Dir_t 是成交方向（买入为+1，卖出为-1）
    
    参数:
        data: 包含Volume(累积成交量)和LastPrice列的DataFrame
        
    返回:
        成交不平衡因子值
    """
    # 计算价格变动
    price_sign = np_arr[0][-period:]
    volume = np_arr[1][-period:]
    directional_volume = np.sum(price_sign * volume)
    total_volume = np.sum(volume)
    if total_volume == 0:
        return 0
    imbalance = directional_volume / total_volume
    
    return imbalance