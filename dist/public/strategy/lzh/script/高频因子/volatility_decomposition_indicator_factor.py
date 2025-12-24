import numpy as np

def calculate_volatility_decomposition_indicator_factor(np_arr, period ,max_period):
    """
    计算波动率分解指标 (Volatility Decomposition Indicator)
    
    波动率分解指标(VDI)是衡量波动率分散程度的高频因子，通常领先于价格变动，具有预测性信息。
    该指标通过测量实际波动率与其移动平均之间的偏离程度来评估市场波动的稳定性和可预测性。
    
    计算公式:
    VDI(t, n) = (1/n) * Σ(i=0 to n-1) |RV_t-i - MA(RV, n)_t-i| / MA(RV, n)_t-i
    
    其中:
    - RV_t-i 是t-i时刻的实现波动率
    - MA(RV, n)_t-i 是t-i时刻的n周期实现波动率移动平均
    - n是回测窗口大小，设置为数据长度的一半
    
    参数:
        data: 包含价格数据的DataFrame，需要包含LastPrice列
        
    返回:
        float: 波动率分解指标因子值，无法计算时返回NaN
    """
    returns = np_arr[0][-period:]
    rolling_window = min(5, (period // 10) + 1)

    realized_vol = np.zeros(period - rolling_window + 1)
    for i in range(period - rolling_window + 1):
        window_returns = returns[i:i+rolling_window]
        realized_vol[i] = np.sqrt(np.mean(window_returns ** 2))
    ma_window = min(10, len(realized_vol) // 2) 
    ma_realized_vol = np.zeros(len(realized_vol) - ma_window + 1)
    for i in range(len(realized_vol) - ma_window + 1):
        ma_realized_vol[i] = np.mean(realized_vol[i:i+ma_window])
    ma_realized_vol = np.where(ma_realized_vol == 0, np.finfo(float).eps, ma_realized_vol)
    rel_deviation = np.zeros_like(ma_realized_vol)
    for i in range(len(ma_realized_vol)):
        rel_deviation[i] = np.abs(realized_vol[i+ma_window-1] - ma_realized_vol[i]) / ma_realized_vol[i]
    # 计算VDI
    vdi = np.mean(rel_deviation)
    
    return vdi