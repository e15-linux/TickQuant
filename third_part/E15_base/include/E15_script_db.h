#ifndef __E15_script_db_H
#define __E15_script_db_H

#ifdef E15_script_db_export
        #ifndef E15_script_db_API
                #ifdef WIN32
                        #define E15_script_db_API __declspec(dllexport)
                #else
                        #define E15_script_db_API __attribute__((visibility("default")))
                #endif
        #endif
#else
        #ifndef E15_script_db_API
                #ifdef WIN32
                        #define E15_script_db_API __declspec(dllimport)
                #else
                        #define E15_script_db_API
                #endif
        #endif
#endif

#include "E15_value.h"
#include "E15_queue.h"

#include "E15_db_client.h"
#include "E15_log.h"

typedef struct E15_Script_db_request
{
    E15_Value *     input_json; //请求的包体
    E15_Value *     input_array; //数组请求
    E15_Value *     input_field; //数组的字段描述
    const char *    Script_params;
}E15_Script_db_request;

typedef struct E15_Script_db_cache
{
    E15_Value  * v1; //常用的变量，方便脚本调用
    E15_Value  * v2; //常用的变量，方便脚本调用
    E15_String * s1; //常用的变量，方便脚本调用 
    E15_String * s2; //常用的变量，方便脚本调用
    E15_StringArray * sa1;
    E15_StringArray * sa2;
}E15_Script_db_cache;

typedef struct E15_ScriptDB_FieldValue_Api
{
    int (*Index)(E15_FieldValue *);
    const char *  (*Name)(E15_FieldValue *);
	long long (*GetInt)(E15_FieldValue *);
	double (*GetDouble)(E15_FieldValue *);
	const char * (*GetString)(E15_FieldValue *) ;
	const char * (*GetBlob)(E15_FieldValue *,int * len) ;
	E15_String * (*GetData)(E15_FieldValue *,E15_String * buf);
	void (*Dump)(E15_FieldValue *,E15_Value * v );
}E15_ScriptDB_FieldValue_Api;

typedef struct E15_ScriptDB_Param_Api
{
    int (*Index)(E15_SqlParam * param);
    const char *  (*Name)(E15_SqlParam * param);

	void (*BindInt8)(E15_SqlParam * param,char p) ;
	void (*BindUint8)(E15_SqlParam * param,unsigned char p) ;

	void (*BindInt16)(E15_SqlParam * param,short p) ;
	void (*BindUint16)(E15_SqlParam * param,unsigned short p) ;

	void (*BindInt32)(E15_SqlParam * param,int p) ;
	void (*BindUint32)(E15_SqlParam * param,unsigned int p) ;

	void (*BindInt64)(E15_SqlParam * param,long long p) ;
	void (*BindUint64)(E15_SqlParam * param,unsigned long long p) ;
	void (*BindDouble)(E15_SqlParam * param,double p);
	void (*BindValue)(E15_SqlParam * param,E15_Value * v ) ;
	void (*BindChars)(E15_SqlParam * param,const char * p) ;//字符串
	void (*BindBlob)(E15_SqlParam * param,const char * blob,int len) ;//二进制
	void (*BindString)(E15_SqlParam * param,const E15_String * s) ;//字符串
}E15_ScriptDB_Param_Api;


typedef struct E15_ScriptDB_Cmd_Api
{
	int (*SetSql)(E15_SqlCmd*,const char* sql_text);
	int (*SetSqlFmt)(E15_SqlCmd*,const char* sql_fmt,...) ;
	E15_SqlParam * (*ParamByIndex)(E15_SqlCmd*,int index);
	E15_SqlParam * (*ParamByName)(E15_SqlCmd*,const char * name) ;

	int (*ReBuildSql)(E15_SqlCmd*); //一般当sqlite数据库文件发生切换等操作后需要重新建立
    int (*Execute)(E15_SqlCmd*,const char * sql,E15_Value * params);
	int (*ExecuteStmt)(E15_SqlCmd*);

	int (*Fetch)(E15_SqlCmd*);

	E15_FieldValue * (*ResultByIndex)(E15_SqlCmd*,int index,E15_Value * v);
	E15_FieldValue * (*ResultByName)(E15_SqlCmd*,const char * name,E15_Value * v);
	int (*GetFields)(E15_SqlCmd*,E15_Value * fields);

	//新增接口 2022-04-09
	E15_Value * (*OutParamByIndex)(E15_SqlCmd*,int index);
	E15_Value * (*OutParamByName)(E15_SqlCmd*,const char * name);
	E15_Value * (*OutParams)(E15_SqlCmd*); //输出参数列表 {k1;v1,k2:v2,...};

	//内部需要重组语句
	int (*ExecuteSqlWithArray)(E15_SqlCmd*,const char * sql,E15_Value * json_values,E15_Value *  json_fields ); //支持批量参数数组执行,提高效率	

	int (*BindParams)(E15_SqlCmd*,E15_Value * json_values,E15_Value * json_fileds); //一次绑定参数,snalyse 默认为 NULL
	int (*FetchDBMSoutput)(E15_SqlCmd*,E15_Value * result,const char * key);

	int (*HasData)(E15_SqlCmd*);
	int (*NextRow)(E15_SqlCmd*);
	int (*FetchRows)(E15_SqlCmd*,E15_Value * rows,int max_cnt);
    const E15_SqlError * (*GetError)(E15_SqlCmd *);
	int (*Reset)(E15_SqlCmd * cmd);
}E15_ScriptDB_Cmd_Api;


typedef struct E15_ScriptDB_DBApi
{
    int (*Type)(E15_DB_Client *); //数据库类型
	int (*Open)(E15_DB_Client *,const char * url,const char * user ,const char * pwd ,int port );
	void (*Close)(E15_DB_Client *);
    const E15_SqlError * (*GetError)(E15_DB_Client *);

	int (*ChangeDB)(E15_DB_Client *,const char * db) ;
	E15_SqlCmd * (*CreateCmd)(E15_DB_Client *);
	void (*DeleteCmd)(E15_SqlCmd *);
	int (*SetAutoCommit)(E15_DB_Client *,int enable ) ;
	int (*StartTransition)(E15_DB_Client *) ;
	int (*Commit)(E15_DB_Client *) ;
    void (*Rollback)(E15_DB_Client *);

	int (*IsOk)(E15_DB_Client *) ;
	void (*Ping)(E15_DB_Client *);
	
	void (*SetCharSet)(E15_DB_Client *,const char * cs ) ; //cs = "utf8", "gbk"
	void (*SetAutoConnect)(E15_DB_Client *,int auto_conn_flag );//mysql，默认不会自动重联，在open之前设置

	int (*IsPwdError)(E15_DB_Client *,const E15_SqlError * err);
	int (*IsDisconnectError)(E15_DB_Client *,const E15_SqlError * ErrorInfo);
    int (*Init)(E15_DB_Client *,const char * json);//为了sqlite初始化单线程，后续也可以丰富初始化操作
	int (*CheckDynParam)(E15_Value * p,E15_String * s);
}E15_ScriptDB_DBApi;

typedef struct E15_Script_db_runtime E15_Script_db_runtime;

typedef struct E15_ScriptDB_Plugin E15_ScriptDB_Plugin;

typedef struct E15_ScriptDB_BaseApi
{
    E15_Script_db_runtime * (*InitRuntime)(); //独立运行时
    E15_DB_Client * (*CreateDB)(const char * db_dll);
    void (*DeleteDB)(E15_DB_Client * db);
    void (*Log)(E15_Script_db_runtime *r,const char *fmt,...);
	
}E15_ScriptDB_BaseApi;

typedef struct E15_ScriptDB_PluginApi 
{
	E15_ScriptDB_Plugin * (*CreatePlugin)(E15_DB_Client * db);
	void (*DeletePlugin)(E15_ScriptDB_Plugin *plugin);
    void (*Reset)(E15_ScriptDB_Plugin * plugin) ;

	const E15_SqlTemplateInfo * (*PeekTemplate)(unsigned long template_id,unsigned long sub_id);
    int (*Run)(E15_ScriptDB_Plugin * plugin,E15_SqlTemplateInfo * st,E15_Value* input, E15_Value * input_array,E15_Value * input_field) ;
    int (*HasData)(E15_ScriptDB_Plugin * plugin);
    int (*GetField)(E15_ScriptDB_Plugin * plugin,E15_Value * fields);
    E15_Value * (*GetOutParams)(E15_ScriptDB_Plugin * plugin);
    int (*FetchRows)(E15_ScriptDB_Plugin * plugin,E15_Value * result ,int cnt) ;
    int (*GetError)(E15_ScriptDB_Plugin * plugin,E15_String * errmsg);
    E15_Value * (*GetExtent)(E15_ScriptDB_Plugin * plugin);
}E15_ScriptDB_PluginApi;

typedef struct E15_ScriptDB_Api
{
    E15_ScriptDB_BaseApi *  base;
    E15_ScriptDB_DBApi *    db;
    E15_ScriptDB_Cmd_Api *  cmd;
    E15_ScriptDB_Param_Api  * param;
    E15_ScriptDB_FieldValue_Api * filed;
	E15_ScriptDB_PluginApi * plugin;
}E15_ScriptDB_Api;

struct E15_Script_db_runtime
{
    E15_ScriptDB_Api * api;
    E15_DB_Client * db;
    E15_SqlCmd    * cmd;
    E15_Script_db_request request;
    E15_Script_db_cache   cache;
    E15_Log       * log;
	struct E15_db_share_data  * share; //线程共享的日志文件

    unsigned long long req_index;
    const char * Script_file;
};

#ifdef __cplusplus
extern "C" {
#endif
        E15_script_db_API E15_ScriptDB_Api * get_E15_Script_db_api();
#ifdef __cplusplus
};
#endif

#endif