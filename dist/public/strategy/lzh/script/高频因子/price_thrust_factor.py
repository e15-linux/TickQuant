import numpy as np
import pandas as pd

def calculate_price_thrust_factor(np_arr, period, max_period):
    """
    计算价格推动力因子 (Price Thrust)
    
    价格推动力因子是一种衡量市场方向性强度的高频交易因子，它通过测量价格上涨部分在总体价格变动中的
    比重来评估市场的买入势能或上涨动力。
    
    计算公式:
    PT(t, n) = ∑(r_{t-i+1} × I(r_{t-i+1} > 0)) / ∑(|r_{t-i+1}|)
    
    其中:
    - r_{t-i+1} 是t-i+1时刻的收益率
    - I(r_{t-i+1} > 0) 是指示函数，当收益率为正时为1，否则为0
    - n 是回溯窗口大小，由数据长度决定
    
    这个公式计算了过去n个时间单位内正收益率的总和相对于所有收益率绝对值总和的比率。
    
    结果解读:
    - 当PT > 0.5时，表示上涨动力占主导
    - 当PT < 0.5时，表示下跌力量占主导
    - 当PT = 0.5时，表示上涨和下跌力量平衡
    
    参数:
        data: 包含价格数据的DataFrame，需要包含LastPrice列
        
    返回:
        float: 价格推动力因子值，范围为[0,1]
    """

    return_list = np_arr[0][-period:]
    positive_returns_sum = return_list[return_list > 0].sum()
    absolute_returns_sum = abs(return_list).sum()
    price_thrust = positive_returns_sum / absolute_returns_sum
    
    return price_thrust 