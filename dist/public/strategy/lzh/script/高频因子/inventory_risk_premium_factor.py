import numpy as np
import pandas as pd
def calculate_inventory_risk_premium_factor(np_arr,period,max_period):
    """
    计算库存风险溢价 (Inventory Risk Premium) 因子
    
    库存风险溢价指标是做市商为承担持有证券或期货合约时风险而要求的额外补偿。
    这一溢价反映了做市商同时持有非期期头寸而面临的价格波动风险的经济成本。
    
    计算公式:
    IRP = 平均值[Sign(OI_i) × (P_{i+1} - P_i)]
    
    其中:
    - Sign(OI_i) 是订单不平衡的符号（方向）
    - P_i 是第i时刻的价格
    - P_{i+1} 是第i+1时刻的价格
    
    参数:
        data: 包含LastPrice和成交数据的DataFrame
        
    返回:
        库存风险溢价指标值
    """
    price_diff = np_arr[0][-period:]
    OI = np_arr[1][-period-1:-1]
    if len(OI) < period:
        price_diff = np_arr[0][-period+1:]
    irp_value = sum(np.sign(OI) * price_diff) / period
    
    return irp_value