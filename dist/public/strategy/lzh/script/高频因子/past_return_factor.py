def calculate_past_return_factor(np_arr, period, max_period):
    """
    计算历史收益因子 (PastReturn)
    
    历史收益因子衡量了区间内的累积收益率
    公式: PastReturn = 1 - Average[P_i] / P_last
    
    其中:
    - P_i 是所有时刻的价格
    - P_last 是序列中最后一个时刻的价格
    
    参数:
        data: 包含LastPrice列的DataFrame
        
    返回:
        历史收益因子值
    """
    # 获取价格数据
    price_data = np_arr[0][-period:-1]
    # 计算所有价格的平均值
    avg_price = price_data.mean()
    
    # 获取最后时刻的价格
    last_price = np_arr[0][-1]
    
    return (avg_price / (last_price )) - 1