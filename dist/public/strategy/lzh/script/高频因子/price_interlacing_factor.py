import numpy as np

def calculate_price_interlacing_factor(np_arr, period, max_period):
    """
    计算价格插值因子 (Price Interlacing Factor, PIF)
    
    价格插值因子是一种高频交易因子，用于衡量价格相对于中间价的交叉频率。
    它统计了价格从中间价上方交叉到下方（或反之）的次数，并进行归一化处理。
    
    计算公式:
    Interlacing(t,n) = (∑_{i=2}^{n} I(sign(P_{t-i} - M_{t-i}) != sign(P_{t-i+1} - M_{t-i+1}))) / (n-1)
    
    其中:
    - P_t 是某时刻的价格
    - M_t 是中间价，计算为 (AskPrice_t + BidPrice_t)/2
    - I() 是指示函数，当条件为真时返回1，否则返回0
    - sign() 返回值的符号(正值返回+1，负值返回-1，零返回0)
    
    经济学意义:
    - 较高的值表示价格频繁穿越中间价，可能处于高波动或无方向性市场
    - 较低的值表示价格相对于中间价保持在单一方向，可能处于趋势性市场
    - 可用于识别市场的微观结构变化和流动性特征
    
    参数:
        data: DataFrame，包含价格(LastPrice)和报价(AskPrice, BidPrice)数据
        
    返回:
        float: 价格插值因子值，无法计算时返回NaN
    """
    diff_n= np_arr[0][-period:]
    diff_n_1= np_arr[1][-period:]
    signs = np.sign(diff_n)
    signs_1 = np.sign(diff_n_1)
    sign_changes = signs != signs_1
    interlacing_factor = np.sum(sign_changes) / len(sign_changes)
    
    
    return interlacing_factor 