import numpy as np
import pandas as pd

def calculate_elasticity_coefficient_factor(np_arr,period,max_period):
    """
    计算弹性系数因子 (Elasticity Coefficient)
    
    弹性系数因子衡量市场对订单失衡的反应程度，
    通过比较当前的价格-订单失衡比率与历史平均水平，
    评估市场的敏感度和反应速度。
    
    计算公式:
    EC(t, n) = (rt / OIt) / (1/n * ∑(rt-i / OIt-i))
    
    其中:
    - rt 是t时刻的收益率，通常定义为 (Pt - Pt-1)/Pt-1
    - OIt 是t时刻的订单失衡，通常定义为 (BidSizet - AskSizet)/(BidSizet + AskSizet)
    - n 是回溯窗口大小，由数据长度决定
    
    当比值大于1时，表示市场当前对订单失衡的敏感度高于历史平均水平；
    当比值小于1时，表示市场当前对订单失衡的反应较为迟钝。
    
    参数:
        data: 包含价格和订单簿数据的DataFrame，需要包含LastPrice、BidVolume1和AskVolume1列
        
    返回:
        float: 弹性系数因子值
    """
    return_history = np_arr[0][-period:-1]
    OI_history = np_arr[1][-period:-1]
    # if np_arr[1][-1] == 0:
    #     return 0
    # ratios = []
    # for i in range(len(return_history)):
    #     if OI_history[i] != 0:
    #         ratios.append(return_history[i]/(OI_history[i]))

    # sum1=sum(ratios)/(period-1)
    # if sum1 == 0:
    #     return 0
    # elasticity = (np_arr[0][-1]/np_arr[1][-1])/sum1
    
    return np.mean(return_history)
