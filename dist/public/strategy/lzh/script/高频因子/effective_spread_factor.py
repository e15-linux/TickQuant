def calculate_effective_spread_factor(np_arr,period,max_period):
    """
    计算有效价差因子 (Effective Spread)
    
    有效价差衡量实际交易价格与交易时刻的中间价格之间的偏离程度。它反映了交易者实际支付的流动性成本，考虑了价格冲击。
    
    计算公式:
    ES = 2 × |LastPrice - MidPrice|
    
    其中:
    - LastPrice 是实际成交价格
    - MidPrice 是成交时刻的中间价格，即 (AskPrice1 + BidPrice1)/2
    - 乘以2是为了得到往返交易(round-trip)的全部成本
    
    参数:
        data: 包含LastPrice、BidPrice1和AskPrice1列的DataFrame
        
    返回:
        有效价差因子值
    """
    # 计算中间价格
    spread = (np_arr[1][-period:] - np_arr[0][-period:]) / np_arr[0][-period:]
    
    return spread.mean()*1000000