#ifndef __strategy_script_H
#define __strategy_script_H

#include "E15_value.h"
#include "E15_queue.h"

#include "E15_log.h"

#include "strategy_api.h"

class E15_StrategySignal;

class DiaTypeMap;

typedef struct E15_stratgy_info
{
    StrategyScriptApi * api;
    DiaTypeMap * dia_map;
    E15_String * name;
    E15_String * desc;
    E15_Value * levels;//级别
    int         level_cnt; //
    long        trade_obj_cnt;
}E15_stratgy_info;


typedef struct E15_strategy_cache
{
    E15_Value  * v1; //常用的变量，方便脚本调用
    E15_Value  * v2; //常用的变量，方便脚本调用
    E15_String * s1; //常用的变量，方便脚本调用 
    E15_String * s2; //常用的变量，方便脚本调用
    E15_StringArray * sa1;
    E15_StringArray * sa2;
}E15_strategy_cache;

typedef struct E15_strategy_run_data
{
    StrategyScriptApi api;
    E15_strategy_cache  *cache;
    E15_Queue     *     resource;//用来管理脚本创建的对象
    E15_Log       * log;
    int is_exit;
}E15_strategy_run_data;

E15_strategy_run_data * Create_E15_strategy_run_data();
void Delete_E15_strategy_run_data(E15_strategy_run_data * api );
void Reset_E15_strategy_run_data(E15_strategy_run_data * api );

#endif