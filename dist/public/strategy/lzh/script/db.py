import sqlite3
import pandas as pd
import os

# 数据库文件路径
db_path = r'E:\ff_new\ff_au\bin\runtime\strategy\1\task\working.db'

def inspect_db(database_path):
    """
    检查SQLite数据库的基本信息，包括表名、表结构和示例数据。
    """
    print(f"开始检查数据库: {database_path}\n")

    # 1. 检查文件是否存在
    if not os.path.exists(database_path):
        print(f"错误: 数据库文件未找到于路径 -> {database_path}")
        return

    try:
        # 2. 连接数据库
        conn = sqlite3.connect(database_path)
        cursor = conn.cursor()
        print("数据库连接成功。\n")

        # 3. 列出所有表名
        cursor.execute("SELECT name FROM sqlite_master WHERE type='table';")
        tables = cursor.fetchall()
        
        if not tables:
            print("数据库中没有找到任何表。")
            conn.close() # 确保关闭连接
            return

        print(f"数据库中的表 ({len(tables)}):")
        table_names = [table[0] for table in tables]
        for name in table_names:
            print(f"- {name}")
        print("-" * 40)

        # 4. & 5. 打印每个表的结构和前5行数据
        for table_name in table_names:
            print(f"\n正在检查表: '{table_name}'")
            print("=" * 40)
            
            # 获取表结构 (列信息)
            try:
                cursor.execute(f"PRAGMA table_info('{table_name}');")
                columns_info = cursor.fetchall()
                if columns_info:
                    print("表结构 (列名, 数据类型, 是否允许NULL, 默认值, 主键部分):")
                    df_schema = pd.DataFrame(columns_info, columns=['cid', 'name', 'type', 'notnull', 'dflt_value', 'pk'])
                    print(df_schema[['name', 'type', 'notnull', 'dflt_value', 'pk']])
                else:
                    print("无法获取表结构信息。")
            except sqlite3.Error as e:
                print(f"获取表 '{table_name}' 结构时出错: {e}")
                continue 

            # 获取前5行数据
            try:
                print(f"\n'{table_name}' 表的前5行数据 (如果存在):")
                df_head = pd.read_sql_query(f"SELECT * FROM '{table_name}' LIMIT 5;", conn)
                if not df_head.empty:
                    print(df_head)
                else:
                    print(f"表 '{table_name}' 中没有数据，或者前5行为空。")
            except pd.io.sql.DatabaseError as e: 
                 print(f"读取表 '{table_name}' 数据时出错: {e}")
            except sqlite3.Error as e:
                print(f"读取表 '{table_name}' 数据时出错: {e}")
            
            print("-" * 40)
    
    except sqlite3.Error as e:
        print(f"连接或操作数据库时发生SQLite错误: {e}")
    except Exception as e:
        print(f"发生预料之外的错误: {e}")
    finally:
        if 'conn' in locals() and conn:
            conn.close()
            print("\n数据库连接已关闭。")

def execute_specific_query(database_path):
    """
    在指定的数据库中执行特定的 PnL 查询并打印结果。
    """
    print(f"\n开始执行特定查询于数据库: {database_path}")
    print("=" * 50)

    if not os.path.exists(database_path):
        print(f"错误: 数据库文件未找到于路径 -> {database_path}")
        return

    sql_query = """
    SELECT 
        trading_day,
        strategy_price,
        close_price,
        Direction,
        multiple, 
        (close_price - strategy_price) * multiple * Direction / 10000 AS PnL
    FROM 
        t_task
    LIMIT 500; -- 修改行数限制为 500
    """
    # 如果需要过滤 close_price != 0:
    # sql_query = """
    # SELECT 
    #     trading_day,
    #     strategy_price,
    #     close_price,
    #     Direction,
    #     multiple, 
    #     (close_price - strategy_price) * multiple * Direction / 10000 AS PnL
    # FROM 
    #     t_task
    # WHERE 
    #     close_price != 0
    # LIMIT 500; -- 修改行数限制为 500
    # """

    try:
        conn = sqlite3.connect(database_path)
        print("数据库连接成功 (特定查询)。\n")
        
        print(f"执行查询:\n{sql_query}\n")
        df_query_result = pd.read_sql_query(sql_query, conn)
        
        if not df_query_result.empty:
            print("特定查询结果:")
            print(df_query_result)
        else:
            print("特定查询没有返回结果（可能表为空或查询条件无匹配项）。")

    except sqlite3.Error as e:
        print(f"执行特定查询时发生SQLite错误: {e}")
        if "no such column: multiple" in str(e).lower():
            print("错误提示：查询中使用了 'multiple' 列，但该列可能在 't_task' 表中不存在。")
    except Exception as e:
        print(f"执行特定查询时发生错误: {e}")
    finally:
        if 'conn' in locals() and conn:
            conn.close()
            print("\n数据库连接已关闭 (特定查询)。")


if __name__ == '__main__':
    # 首先，执行通用的数据库检查
    inspect_db(db_path)
    
    # 然后，执行你指定的特定查询
    execute_specific_query(db_path)