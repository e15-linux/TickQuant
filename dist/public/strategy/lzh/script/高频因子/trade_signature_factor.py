import numpy as np
def calculate_trade_signature_factor(np_arr, period ,max_period):
    """
    计算交易签名因子 (Trade Signature, TS)
    
    交易签名是一种高频交易因子，用于衡量市场价格连续变动的方向相关性，
    反映了交易模式的特征和价格走势的连续性。它可以帮助识别市场中的交易模式和行为特征。
    
    计算公式:
    TS(t,n) = Σ Sign(P_i - P_{i-1}) * Sign(P_{i+1} - P_i) / Σ|Sign(P_i - P_{i-1})|
    
    其中:
    - P_i 是时刻i的价格
    - Sign() 是符号函数，返回+1（正）、0（零）或-1（负）
    
    经济学意义:
    - 正值表示市场存在价格反转倾向，即上涨后趋于下跌，下跌后趋于上涨
    - 负值表示市场存在价格延续倾向，即上涨后趋于继续上涨，下跌后趋于继续下跌
    - 绝对值大小反映了这种倾向的强度
    - 可用于设计交易策略和预测短期价格走势
    
    参数:
        data: DataFrame，包含价格(LastPrice)数据
        
    返回:
        float: 交易签名因子值，无法计算时返回NaN
    """
    sign_list = np_arr[0][-period:]
    k=0
    for i in range(period-2):
        k += sign_list[i] * sign_list[i+1]
    trade_signature = k / (period-1)
    return trade_signature