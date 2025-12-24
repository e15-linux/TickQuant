import numpy as np
import pandas as pd

def calculate_volume_index_factor(np_arr, period ,max_period):
    """
    计算交易量指数 (Volume Index) 因子
    
    交易量指数是衡量市场活跃度和交易强度的重要技术指标。通过比较当前交易量与历史交易量水平的关系，
    揭示潜在的市场动态和趋势变化。
    
    由于交易量数据是累积的，我们使用交易量的变化量进行计算。
    
    计算公式:
    VI(t) = ΔVt / MA(ΔV, n)
    
    其中:
    - ΔVt 是当前时间点的交易量变化
    - MA(ΔV, n) 是历史n期交易量变化的移动平均
    - n 由数据长度决定
    
    参数:
        data: 包含交易量数据的DataFrame
        
    返回:
        float: 交易量指数因子值
    """
    Volume = np_arr[0][-period:]
    volume_index = Volume[-1] / np.mean(Volume[:-1])
    return volume_index 