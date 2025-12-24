import numpy as np
import pandas as pd
def calculate_lob_imbalance_factor(np_arr,period,max_period):
    """
    计算报价不平衡因子 (LobImbalance)
    
    报价不平衡因子衡量了最优报价处挂单量的不平衡性
    公式: LobImbalance = (BidVolume1 - AskVolume1) / (BidVolume1 + AskVolume1)
    
    正值表示买方压力大于卖方，可能预示价格上涨
    负值表示卖方压力大于买方，可能预示价格下跌
    
    参数:
        data: 包含BidVolume1和AskVolume1列的DataFrame
        
    返回:
        报价不平衡因子值
    """
    # 计算每个时刻的不平衡值
    Bv = np_arr[0][-period:]  # 收益率
    Bva = np_arr[1][-period:]
    valid_indices = Bv != 0
    if not np.any(valid_indices):
        return 0
    valid_Bv = Bv[valid_indices]
    valid_Bva = Bva[valid_indices]
    
    return np.mean(valid_Bva/valid_Bv)