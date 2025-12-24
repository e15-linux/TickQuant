import numpy as np
import pandas as pd

def calculate_open_interest_ratio_factor(np_arr, period, max_period):
    """
    计算持仓兴趣比例 (Open Interest Ratio) 因子
    
    持仓兴趣比例是衡量期货市场中持仓量变化相对于历史水平的重要指标，
    它提供了市场参与度和资金流向的关键洞察。
    
    计算公式:
    OIR(t,n) = OI / MA(OI,n)
    
    其中:
    - OI 是当前时间点的持仓量
    - MA(OI,n) 是历史n期持仓量的移动平均
    - n 由数据长度决定
    
    参数:
        data: 包含持仓量数据的DataFrame
        
    返回:
        float: 持仓兴趣比例因子值
    """
    OI = np.mean(np_arr[0][-period:-1])
    OI_v = np_arr[0][-1]
    return OI_v / OI 