import numpy as np

def calculate_price_impact_factor(np_arr, period, max_period):
    """
    计算价格冲击因子 (Price Impact)
    
    价格冲击是指执行一定数量的交易(买入或卖出)导致的价格变动幅度。
    
    计算公式:
    PI = ΔP / ΔV
    
    其中:
    - PI 是价格冲击
    - ΔP 是价格变动
    - ΔV 是交易量变化
    
    参数:
        data: 包含LastPrice和Volume列的DataFrame
        
    返回:
        价格冲击因子值
    """
    price_changes = np_arr[0][-period:]
    volume_changes = np_arr[1][-period:]
    price_impact = np.where(volume_changes != 0, price_changes / volume_changes, 0)
    avg_price_impact = -np.mean(price_impact)
    return avg_price_impact