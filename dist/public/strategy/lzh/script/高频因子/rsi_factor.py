import numpy as np
def calculate_rsi_factor(np_arr, period ,max_period):
    """
    计算相对强弱指标因子 (RSI)
    
    RSI是一种动量指标，衡量价格变动的速度和变化，用于判断市场是否超买或超卖。
    
    计算步骤:
    1. 计算价格变动: ΔPt = Pt - Pt-1
    2. 区分上涨和下跌:
       - 上涨(U): 当ΔPt > 0时，Ut = ΔPt，否则Ut = 0
       - 下跌(D): 当ΔPt < 0时，Dt = |ΔPt|，否则Dt = 0
    3. 计算平均上涨和下跌幅度(使用指数移动平均EMA)
    4. 计算相对强度(RS): RS = 平均上涨 ÷ 平均下跌
    5. 计算RSI: RSI = 100 - (100 ÷ (1 + RS))
    
    参数:
        data: 包含LastPrice列的DataFrame，或者包含BidPrice1和AskPrice1列用于计算中间价
        lookback_ticks: RSI计算周期，默认为14
        
    返回:
        最后时刻的RSI值
    """
    p_spread = np_arr[0][-period:]
    gains = np.where(p_spread > 0, p_spread, 0)
    losses = np.where(p_spread < 0, -p_spread, 0)
    avg_gain = np.mean(gains)
    avg_loss = np.mean(losses)
    rs = avg_gain / avg_loss
    if avg_loss == 0:
        return 99
    rsi = 100 - (100 / (1 + rs))
    return rsi