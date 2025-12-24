import numpy as np

def calculate_quoted_spread_factor(np_arr, period, max_period):
    """
    计算报价价差因子 (QuotedSpread)
    
    报价价差因子衡量了标准化后的平均最优报价价差
    公式: QuotedSpread = 平均值[(AskPrice1 - BidPrice1) / MidPrice]
    
    其中:
    - AskPrice1 是卖出价（Ask价格）
    - BidPrice1 是买入价（Bid价格）
    - MidPrice 是中间价，用于标准化价差，计算为(AskPrice1 + BidPrice1)/2
    
    参数:
        data: 包含BidPrice1和AskPrice1列的DataFrame
        
    返回:
        报价价差因子值
    """
    # 计算中间价格
    spread = np_arr[0][-period:]
    return spread.mean()