import pandas as pd
import numpy as np

def calculate_Information_Asymmetry_Factor(np_arr,period,max_period):
    """
    计算信息不对称指标(Information Asymmetry Indicator, IAI)
    
    信息不对称指标是一种衡量市场参与者与回归量分布不对称状况的量化指标。
    它试图揭示某些市场参与者因拥有更多或更优质信息而获得交易优势的程度。
    
    计算公式:
    IA(t,n) = (1/n) * Σ|OI_t-i × r_t+1-i|
    
    其中:
    - OI_t-i 是t-i时刻的订单失衡（买单量减去卖单量）
    - r_t+1+i 是t+1+i时刻的价格收益率
    - n 是回溯窗口大小
    
    参数:
        data: 包含BidVolume(买单量)、AskVolume(卖单量)和LastPrice(最新价)列的DataFrame
        
    返回:
        信息不对称指标(IA)值
    """
    return_history = np_arr[0][-period:]
    OI_history = np_arr[1][-period-1:-1]
    if len(OI_history) != len(return_history):
        return_history = np_arr[0][-period+1:]
    ia_factor = sum(abs(OI_history * return_history))/1000/period
    return ia_factor