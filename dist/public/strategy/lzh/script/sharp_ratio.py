import pandas as pd
import numpy as np
import os

# Parquet文件路径
parquet_file_path = r'E:\ff_new\ff_au\bin\runtime\strategy\1\task\t_task_query_result.parquet'

def calculate_sharpe_ratio(pnl_series, risk_free_rate_period=0.0, annualization_factor=1):
    """
    计算夏普比率
    
    参数:
    pnl_series (pd.Series): 每个周期的盈亏序列
    risk_free_rate_period (float): 每个周期的无风险利率，默认为0
    annualization_factor (float): 年化因子。
    
    返回:
    float: （年化）夏普比率
    """
    if pnl_series.empty or len(pnl_series) < 2:
        print("错误：盈亏序列数据不足（可能因过滤导致数据为空），无法计算夏普比率。")
        return np.nan

    excess_returns = pnl_series - risk_free_rate_period

    mean_excess_return = excess_returns.mean()
    std_dev_excess_return = excess_returns.std()

    if std_dev_excess_return == 0:
        print("警告：盈亏序列的标准差为0。")
        if mean_excess_return > 0:
            print("平均收益为正，理论上夏普比率为正无穷。")
            return np.inf
        elif mean_excess_return < 0:
            print("平均收益为负，理论上夏普比率为负无穷。")
            return -np.inf
        else:
            print("平均收益为零，夏普比率为零或未定义。")
            return 0 
        
    period_sharpe_ratio = mean_excess_return / std_dev_excess_return
    final_sharpe_ratio = period_sharpe_ratio * np.sqrt(annualization_factor)
    
    return final_sharpe_ratio

try:
    # 读取Parquet文件
    if not os.path.exists(parquet_file_path):
        print(f"错误: Parquet文件未找到: {parquet_file_path}")
    else:
        df_original = pd.read_parquet(parquet_file_path)
        print(f"原始数据行数: {len(df_original)}")

        # 检查 'close_price' 列是否存在
        if 'close_price' not in df_original.columns:
            print("错误: Parquet文件中找不到 'close_price' 列，无法进行过滤。")
            df_filtered = df_original.copy() # 如果没有close_price列，则不进行过滤
        else:
            # 剔除 close_price == 0 的记录
            df_filtered = df_original[df_original['close_price'] != 0]
            print(f"剔除 'close_price == 0' 的记录后，剩余行数: {len(df_filtered)} (剔除了 {len(df_original) - len(df_filtered)} 行)")

        if df_filtered.empty:
            print("重要提示：在剔除 'close_price == 0' 的记录后，没有剩余数据。无法继续计算夏普比率。")
        elif 'PnL' not in df_filtered.columns:
            print("错误: 过滤后的数据中找不到 'PnL' 列。")
        else:
            tick_pnl_data = df_filtered['PnL'].dropna() 
            
            print(f"\n从过滤后的 'PnL' 列（假设为每个tick的盈亏）读取了 {len(tick_pnl_data)} 条数据。")

            if tick_pnl_data.empty:
                print("过滤并移除NaN后的PnL数据为空，无法计算Tick级夏普比率。")
            else:
                # --- 计算未年化的Tick级夏普比率 ---
                tick_rf_rate = 0.0 
                tick_sharpe = calculate_sharpe_ratio(tick_pnl_data, 
                                                     risk_free_rate_period=tick_rf_rate, 
                                                     annualization_factor=1) 
                
                if not np.isnan(tick_sharpe):
                    print(f"\n计算得到的未年化 Tick 级夏普比率 (基于过滤后数据): {tick_sharpe:.4f}")
                
                print("\n过滤后的 Tick级 PnL 序列统计信息:")
                print(f"  平均值: {tick_pnl_data.mean():.4f}")
                print(f"  标准差: {tick_pnl_data.std():.4f}")
                print(f"  最小值: {tick_pnl_data.min():.4f}")
                print(f"  最大值: {tick_pnl_data.max():.4f}")
                print(f"  数据点数: {len(tick_pnl_data)}")

            # --- 建议：将过滤后的Tick PnL聚合成日PnL再计算年化夏普比率 ---
            print("\n--- 建议：聚合过滤后的数据到日级别计算年化夏普比率 ---")
            if 'trading_day' in df_filtered.columns and not tick_pnl_data.empty:
                daily_pnl = df_filtered.groupby('trading_day')['PnL'].sum().dropna()
                
                if not daily_pnl.empty:
                    print(f"已将过滤后的 Tick PnL聚合成 {len(daily_pnl)} 天的日PnL数据。")
                    
                    daily_rf_rate = 0.0 
                    trading_days_per_year = 252
                    
                    annualized_daily_sharpe = calculate_sharpe_ratio(daily_pnl, 
                                                                     risk_free_rate_period=daily_rf_rate, 
                                                                     annualization_factor=trading_days_per_year)
                    if not np.isnan(annualized_daily_sharpe):
                        print(f"基于过滤后的日PnL计算得到的年化夏普比率: {annualized_daily_sharpe:.4f}")

                    print("\n过滤后的日PnL 序列统计信息:")
                    print(f"  平均每日PnL: {daily_pnl.mean():.2f}")
                    print(f"  每日PnL标准差: {daily_pnl.std():.2f}")
                    print(f"  总交易天数: {len(daily_pnl)}")
                else:
                    print("聚合过滤后的日PnL数据为空。")
            elif tick_pnl_data.empty:
                 print("过滤后的PnL数据为空，无法按日聚合。")
            else:
                print("过滤后的数据中缺少 'trading_day' 列，无法按日聚合。")

except Exception as e:
    print(f"处理文件或计算夏普比率时发生错误: {e}")