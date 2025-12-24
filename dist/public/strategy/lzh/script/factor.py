import numpy as np
import pickle
import json
import os
import sys

# 更改导入方式，确保能正确找到模块
# 添加当前目录
sys.path.append(os.path.dirname(os.path.abspath(__file__)))
# 添加父目录
sys.path.append(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
# 添加高频因子目录（采用绝对路径）
sys.path.append(os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), '高频因子'))

# 导入高频因子计算函数
# 提供详细错误信息

from 高频因子.LGBM import *
def factor_analyse(data_ptr,periods,max_period,model,result):
    feature_columns = {}
    for period in periods:
        feature_columns['price_diff_1'] = price_diff1(data_ptr,period,max_period)
        feature_columns['price_diff_1_ma2'] = price_diff2(data_ptr,period,max_period)
        feature_columns['price_diff_1_ma4'] = price_diff4(data_ptr,period,max_period)
        feature_columns['price_diff_1_ma8'] = price_diff8(data_ptr,period,max_period)
        feature_columns['pressure_factor'] = pressure_factor(data_ptr,period,max_period)
        feature_columns['spread'] = spread(data_ptr,period,max_period)
        feature_columns['spread_ma2'] = spread_2(data_ptr,period,max_period)
        feature_columns['spread_ma4'] = spread_4(data_ptr,period,max_period)
        feature_columns['spread_ma8'] = spread_8(data_ptr,period,max_period)
        feature_columns['value_pressure'] = value_pressure(data_ptr,period,max_period)
        feature_columns['value_pressure_ma2'] = value_pressure_2(data_ptr,period,max_period)
        feature_columns['value_pressure_ma4'] = value_pressure_4(data_ptr,period,max_period)
        feature_columns['value_pressure_ma8'] = value_pressure_8(data_ptr,period,max_period)
        feature_columns['turnover_return'] = turnover_return(data_ptr,period,max_period)
        feature_columns['turnover_return_ma2'] = turnover_return_2(data_ptr,period,max_period)
        feature_columns['turnover_return_ma4'] = turnover_return_4(data_ptr,period,max_period)
        feature_columns['turnover_return_ma8'] = turnover_return_8(data_ptr,period,max_period)
        feature_columns['price_pressure'] = price_pressure(data_ptr,period,max_period)
        feature_columns['price_momentum_1'] = price_momentum_1(data_ptr,period,max_period)
        feature_columns['price_momentum_2'] = price_momentum_2(data_ptr,period,max_period)
        feature_columns['price_momentum_4'] = price_momentum_4(data_ptr,period,max_period)
        feature_columns['price_momentum_8'] = price_momentum_8(data_ptr,period,max_period)
        feature_columns['bid_momentum_2'] = bid_momentum_2(data_ptr,period,max_period)
        feature_columns['bid_momentum_4'] = bid_momentum_4(data_ptr,period,max_period)
        feature_columns['ask_momentum_2'] = ask_momentum_2(data_ptr,period,max_period)
        feature_columns['ask_momentum_4'] = ask_momentum_4(data_ptr,period,max_period)
        feature_columns['price_volatility_10'] = price_vol_10(data_ptr,period,max_period)
        feature_columns['price_volatility_20'] = price_vol_20(data_ptr,period,max_period)
        feature_columns['price_volatility_40'] = price_vol_40(data_ptr,period,max_period)
        feature_columns['volume_ma2'] = volume_ma2(data_ptr,period,max_period)
        feature_columns['volume_ma4'] = volume_ma4(data_ptr,period,max_period)
        feature_columns['volume_ma8'] = volume_ma8(data_ptr,period,max_period)
        feature_columns['volume_imbalance_ma2'] = volume_imbalance_ma2(data_ptr,period,max_period)
        feature_columns['volume_imbalance_ma4'] = volume_imbalance_ma4(data_ptr,period,max_period)
        feature_columns['volume_imbalance_ma8'] = volume_imbalance_ma8(data_ptr,period,max_period)

    feature_columns1 = result['feature_columns']
    X = np.array([feature_columns[col] for col in feature_columns1]).reshape(1, -1)
    probs = model.predict(X, num_iteration=model.best_iteration)
    pred_class = np.argmax(probs[0]) - 5
    return pred_class