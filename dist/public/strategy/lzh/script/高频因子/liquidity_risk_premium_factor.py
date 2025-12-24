import numpy as np
import pandas as pd

def calculate_liquidity_risk_premium_factor(np_arr,period,max_period):
    """
    计算流动性风险溢价 (Liquidity Risk Premium, LRP)
    
    流动性风险溢价是一种衡量交易者因市场中参与者愿意为流动性风险而支付的额外补偿的高频因子。
    该因子通过测量价差(流动性度量)与未来短期收益率(流动性风险溢价)之间的关系来评估。
    
    计算公式:
    LRP(t, n) = Corr(Spread_{t-n}, r_{t-n+1})
    
    其中:
    - Spread_{t-n} 是t-n时间点的价差序列
    - r_{t-n+1} 是t-n+1时间点的收益率序列
    - Corr() 是计算两个序列之间的相关系数的函数
    
    经济学意义:
    - 正相关: 表示流动性风险较高时，未来收益率期望较高，反映了投资者要求额外补偿
    - 负相关: 表示流动性与未来收益呈反向关系，可能反映特殊市场结构
    - 接近零: 表示流动性风险与未来收益关系不明显
    
    参数:
        data: 包含价格和成交量数据的DataFrame，需要包含LastPrice和Volume列
        
    返回:
        float: 流动性风险溢价因子值，无法计算时返回NaN
    """
    returns = np_arr[0][-period:]  # 收益率
    spread = np_arr[1][-period:]
    return np.corrcoef(spread, returns)[0, 1]