import numpy as np

def TrendRatio(np_arr, period,max_period):
    """
    计算趋势比率指标 - 只计算最新的一个值
    
    参数:
    np_arr (numpy.ndarray): 输入价格序列，应该至少包含period个数据点
    period (int): 用于计算的窗口大小
    
    返回:
    float: 趋势比率指标值
    """

    ma_p = np.mean(np_arr[4][-period:])
    ratio = ma_p/np_arr[4][-period:][-1]


    return ratio