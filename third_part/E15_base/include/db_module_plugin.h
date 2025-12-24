#ifndef __DB_Module_plugin_H
#define __DB_Module_plugin_H

#include "E15_value.h"
#include "E15_db_client.h"

#ifdef E15_db_module_plugin_export
        #ifndef E15_db_module_plugin_API
                #ifdef WIN32
                        #define E15_db_module_plugin_API __declspec(dllexport)
                #else
                        #define E15_db_module_plugin_API __attribute__((visibility("default")))
                #endif
        #endif
#else
        #ifndef E15_db_module_plugin_API
                #ifdef WIN32
                        #define E15_db_module_plugin_API __declspec(dllimport)
                #else
                        #define E15_db_module_plugin_API
                #endif
        #endif
#endif

/*
        DB Module插件接口，用于封装数据库的执行，目前分为内置的 db插件，以及 lua脚本的接口插件
        每个数据库线程都会创建一个数据处理插件对象，

 */

class E15_SqlTextTemplate;

typedef struct DBModuleScriptInfo
{
        const char * plugin_type;               //null:default,"lua","python","js"
        const char * import_dir;                  //扩展加载路径
        struct E15_script_glue_api * glue;      //脚本语言API接口
        int type;
}DBModuleScriptInfo;

class  E15_DBModulePlugin
{
public:
    E15_DBModulePlugin(){};
    virtual ~E15_DBModulePlugin(){};
public:
    //初始化，传递了默认的数据库连接和数据库执行对象，初始化参数，init_info （对于LUA，传递的是ffi路径） module:数据库模块名，index 线程序号
    virtual void Init(E15_DB_Client * db,E15_SqlCmd * cmd ,const char * module_name,int index,DBModuleScriptInfo * script) = 0;
    virtual void Reset() = 0;

    //单一数据执行请求，input为请求的参数体，input_array：当存在时，表示一个批量的数据执行请求，st：木板或者sql语句，或者脚本文件路径
    virtual int Run(E15_Value* input, E15_Value * input_array,E15_Value * input_field,const  E15_SqlTemplateInfo * st) = 0;
    //是否有返回结果集数据
    virtual int HasData() = 0;
    //获取结果集数据的字段描述，返回值为字段数量，
    virtual int GetField(E15_Value * fields) = 0;
    //获取存储过程出参
    virtual E15_Value * GetOutParams() = 0;
    //获取结果集
    //result:[[cols]],输出参数
    //cnt表示最大记录数
    virtual int FetchRows(E15_Value * result ,int cnt) = 0;
    //获取错误信息
    virtual int GetError(E15_String * errmsg) = 0;
    //获取扩展信息
    virtual E15_Value * GetExtent() {return 0;}; //获取扩展信息
    //获取存储过程语句的输出信息
    virtual int FetchDBMSoutput(E15_Value * result,const char * key){return 0;};//把DBMSoutput放入 key中
};

typedef struct DBModulePlugin_Api
{
    int (*script_info_by_name)(const char * name);
    E15_DBModulePlugin * (*CreatePlugin)(const char * name,E15_DB_Client * p_db,E15_SqlCmd * p_cmd); // "lua","python","js"
    const E15_SqlTemplateInfo * (*peek_template)(unsigned long id,unsigned long sub_id);
}DBModulePlugin_Api;

class DBTemplateMgr;
class ScriptPluginMgr;

typedef struct DB_Module_Mgr_Object
{
    DBTemplateMgr * template_mgr;
    ScriptPluginMgr * plugin_mgr;
}DB_Module_Mgr_Object;

extern "C"
{
    E15_db_module_plugin_API E15_DBModulePlugin * Create_E15_DBModulePlugin();
    E15_db_module_plugin_API void Set_DBModulePlugin_Api(DB_Module_Mgr_Object * api); //为了脚本中能主动调用模板
};

#endif