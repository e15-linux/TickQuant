import numpy as np
import pandas as pd

def calculate_order_imbalance_oscillator_factor(np_arr, period, max_period):
    """
    计算订单失衡振荡器 (Order Imbalance Oscillator, OIO)
    
    订单失衡振荡器是一种高频因子，用于测量市场中买卖压力的变化和波动。
    它通过买卖盘口数据计算订单失衡，并衡量这种失衡相对于其历史水平的变化程度。
    
    计算公式:
    OIO(t, n) = (OI_t - EMA(OI, n)) / StdDev(OI, n)
    
    其中:
    - OI_t 是当前的订单失衡: (BidVolume - AskVolume) / (BidVolume + AskVolume)
    - EMA(OI, n) 是过去n个周期的订单失衡指数移动平均
    - StdDev(OI, n) 是过去n个周期的订单失衡标准差
    
    经济学意义:
    - 正值: 当前买盘压力相对历史均值偏高，可能预示价格上涨
    - 负值: 当前卖盘压力相对历史均值偏高，可能预示价格下跌
    - 数值大小: 表示当前失衡程度偏离历史正常水平的幅度
    
    参数:
        np_arr: 包含买卖盘数据的数组列表
        period: 计算周期
        max_period: 最大周期
        
    返回:
        float: 订单失衡振荡器因子值
    """
    # 获取买卖盘数据
    bid_volume = np_arr[0][-period:]  # 买盘量
    ask_volume = np_arr[1][-period:]  # 卖盘量
    
    # 计算订单失衡序列
    total_volume = bid_volume + ask_volume
    
    # 防止除以零
    valid_idx = total_volume > 0
    if not np.any(valid_idx):
        return 0
    
    # 初始化订单失衡数组
    order_imbalance = np.zeros(len(bid_volume))
    
    # 只在总量>0的位置计算订单失衡
    order_imbalance[valid_idx] = (bid_volume[valid_idx] - ask_volume[valid_idx]) / total_volume[valid_idx]
    
    # 计算订单失衡的EMA（使用简单的加权平均作为近似）
    weights = np.exp(np.linspace(-1, 0, len(order_imbalance)))
    weights = weights / sum(weights)  # 归一化权重
    ema = np.sum(order_imbalance * weights)
    
    # 计算订单失衡的标准差
    std_dev = np.std(order_imbalance)
    if std_dev == 0:
        return 0  # 避免除以零
    
    # 计算当前订单失衡（最后一个点）
    current_oi = order_imbalance[-1]
    
    # 计算订单失衡振荡器
    oio = (current_oi - ema) / std_dev
    
    # 限制极端值
    return max(-5, min(5, oio))