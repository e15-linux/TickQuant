import numpy as np

def calculate_price_discovery_contribution_factor(np_arr, period, max_period):
    """
    计算价格发现贡献因子 (Price Discovery Contribution Factor, PDCF)
    
    该因子衡量当前市场对价格形成过程的贡献程度，
    通过分析价格变动与订单流变动的关系来评估价格发现效率。
    
    计算公式(简化版):
    PDCF(t,n) = Corr(ΔP_{t-i}, OI_{t-i-1}) 
    
    其中:
    - ΔP_{t-i} 是t-i时刻的价格变动
    - OI_{t-i-1} 是t-i-1时刻的订单失衡
    
    经济学意义:
    - 较高的正值表示订单失衡对未来价格变动有较强的预测能力，市场价格发现效率高
    - 接近零的值表示订单信息与价格变动关系弱，市场价格发现效率低
    - 负值表示可能存在市场异常，如逆向选择或信息泄漏
    
    参数:
        np_arr: 包含价格变动和订单失衡数据的数组列表
        period: 计算周期
        max_period: 最大周期
        
    返回:
        float: 价格发现贡献因子值
    """
    
    # 获取价格变动和订单失衡数据
    price_changes = np_arr[0][-period:]  # 价格变动
    order_imbalance = np_arr[1][-period-1:-1]  # 滞后一期的订单失衡
    
    # 检查数据长度
    if len(price_changes) != len(order_imbalance):
        # 数据不匹配，调整长度
        min_len = min(len(price_changes), len(order_imbalance))
        price_changes = price_changes[-min_len+1:]
        order_imbalance = order_imbalance[:-1]
    
    
    # 计算相关系数
    try:
        correlation = np.corrcoef(price_changes, order_imbalance)[0, 1]
        
        # 如果计算结果为NaN，返回0
        if np.isnan(correlation):
            return 0.0
            
        return correlation
    except:
        return 0.0