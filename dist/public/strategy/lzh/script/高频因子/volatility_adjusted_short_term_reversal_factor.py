import numpy as np

def calculate_volatility_adjusted_short_term_reversal_factor(np_arr, period ,max_period):
    """
    计算波动率调整短期反转因子 (Volatility-Adjusted Short-Term Reversal)
    
    波动率调整短期反转因子通过将历史收益率除以其波动率进行标准化，
    用于预测未来价格的短期反转趋势，同时考虑市场波动率的影响。
    
    计算公式:
    VASTR(t,n) = -rt-n,t-1 / σt-n,t-1
    
    其中:
    - rt-n,t-1 是从t-n到t-1时刻的累积收益率
    - σt-n,t-1 是同期的收益率波动率(标准差)
    
    参数:
        data: 包含价格数据的DataFrame，需要包含LastPrice列
        
    返回:
        float: 波动率调整短期反转因子值
    """
    # 计算收益率 (使用对数收益率)
    Return = np_arr[0][-period:]
    vol = np.std(Return)
    price = np_arr[1][-period:]
    T_return = (price[-1]-price[0])*1000000/price[0]
    
    return T_return / vol 