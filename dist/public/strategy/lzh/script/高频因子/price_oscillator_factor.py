import numpy as np

def calculate_price_oscillator_factor(np_arr, period, max_period):
    """
    计算价格震荡指标因子 (Price Oscillator)
    
    价格震荡指标是一种衡量短期与长期移动平均线差异的指标，用于判断价格趋势的强度和方向。
    
    计算公式:
    PO = [MA_short - MA_long] / MA_long × 100
    
    其中:
    - MA_short 是短期移动平均线（使用后半部分数据）
    - MA_long 是长期移动平均线（使用全部数据）
    
    参数:
        data: 包含LastPrice列的DataFrame
        
    返回:
        价格震荡指标因子值
    """
    # 设置短期和长期周期
    long_period = period
    short_period = long_period // 3
    
    # 获取价格数据
    price_data = np_arr[0][-period:]
    
    # 计算短期移动平均(MA_short) - 只使用后半部分数据
    short_data = price_data[-short_period:]
    short_ma = short_data.mean()
    
    # 计算长期移动平均(MA_long) - 使用全部数据
    long_ma = price_data.mean()
    
    po = ((long_ma - short_ma) / long_ma) * 10000
    
    return po