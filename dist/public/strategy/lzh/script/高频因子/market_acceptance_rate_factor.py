import numpy as np
import pandas as pd

def calculate_market_acceptance_rate_factor(np_arr,period,max_period):
    """
    计算市场接受率因子 (Market Acceptance Rate, MAR)
    
    市场接受率是一种高频交易因子，用于衡量市场对交易量的吸收能力和资金流动的有效性。
    该指标通过比较当前成交量与持仓量变化的关系，反映市场的深度和活力。
    
    计算公式:
    MAR(t, n) = V_t / MA(OI_change, n)_t
    
    其中:
    - V_t 是t时刻的成交量
    - OI_change 是持仓量变化，通常计算为 OI_t - OI_{t-1}
    - MA(OI_change, n)_t 是过去n个时间单位内持仓量变化的移动平均
    
    经济学意义:
    - 值较高: 表示市场能够高效吸收大量交易而不会产生显著的持仓量变化
    - 值较低: 表示交易相对于持仓量变化较小，市场吸收能力有限
    - 变化趋势: 指标上升表示市场流动性改善，下降表示流动性降低
    
    参数:
        data: DataFrame，包含成交量(Volume)和持仓量(OpenInterest)数据
        window_size: 移动平均的窗口大小，默认为数据长度的一半
        
    返回:
        float: 市场接受率因子值，无法计算时返回NaN
    """
    volume = np_arr[1][-1]
    ma_OI=np.mean(np_arr[0][-period:])
    if ma_OI == 0:
        return 0
    return volume/ma_OI