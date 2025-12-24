import sqlite3
import pandas as pd
import os

# 数据库文件路径
db_path = r'E:\ff_new\ff_au\bin\runtime\strategy\1\task\working.db'

# SQL查询语句
sql_query = """
SELECT 
    trading_day,
    strategy_price,
    close_price,
    Direction,
    (close_price - strategy_price) * multiple * Direction / 10000 AS PnL
FROM 
    t_task
WHERE
    close_price != 0;
"""

# 获取数据库文件所在的目录
output_directory = os.path.dirname(db_path)
# 定义输出Parquet文件的名称
output_parquet_file = os.path.join(output_directory, 't_task_query_result.parquet')

try:
    # 连接数据库
    conn = sqlite3.connect(db_path)
    
    # 使用pandas执行查询
    df = pd.read_sql_query(sql_query, conn)
    
    # 打印结果的前几行，确认数据正确
    print("查询结果 (前100行，如果不足100行则显示全部):")
    print(df.head(100))
    
    # 将DataFrame保存为Parquet文件
    df.to_parquet(output_parquet_file, index=False)
    print(f"\n查询结果已成功保存为Parquet文件: {output_parquet_file}")

except sqlite3.Error as e:
    print(f"SQLite错误: {e}")
    # 检查 t_task 表中是否真的有 multiple 列
    if "no such column: multiple" in str(e).lower():
        print("错误提示：你的查询中使用了 'multiple' 列，但该列可能在 't_task' 表中不存在。")
        print("请确认 't_task' 表的结构，或者从其他地方获取合约乘数并整合到DataFrame中再保存。")
except Exception as e:
    print(f"发生错误: {e}")
finally:
    # 关闭数据库连接
    if 'conn' in locals() and conn:
        conn.close()