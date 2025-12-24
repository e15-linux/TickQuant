#ifndef E15_DB_Module_Api_H
#define E15_DB_Module_Api_H

#ifdef E15_db_module_export
        #ifndef E15_db_module_API
                #ifdef WIN32
                        #define E15_db_module_API __declspec(dllexport)
                #else
                        #define E15_db_module_API __attribute__((visibility("default")))
                #endif
        #endif
#else
        #ifndef E15_db_module_API
                #ifdef WIN32
                        #define E15_db_module_API __declspec(dllimport)
                #else
                        #define E15_db_module_API
                #endif
        #endif
#endif

#include "E15_value.h"
#include "E15_queue.h"

class E15_DB_Callback
{
public:
	virtual void OnSessionBegin(void * cbdata,E15_Id * session_id,const E15_Value * field) = 0;
	virtual void OnSessionEnd(void * cbdata,E15_Id * session_id) = 0;
	//返回1，停止加载，返回0，继续加载
	virtual int OnData(void * cbdata,const E15_Value * outparams,const E15_Value * field,E15_Value *& json,int bLast) = 0;
	virtual int OnError(void * cbdata,const E15_Value * info) = 0; //发生错误
	//thd_idx = 0,主控线程，>0 ,具体的线程统计情况，json={status:,req:,succ:,failed:,speed:,errmsg:}
	virtual void OnStaticInfo(void * cbdata,const char * name,const E15_Value * json,int is_timer_report) = 0;
	virtual void ReleaseData(void * cbdata) = 0;
	virtual int OnDataReturn(void * cbdata,int handler_index) {return 0;}; //用来处理是否需要暂停
	virtual void OnExtent(void * cbdata,const E15_Value * json){};
	virtual void OnReqBegin(void * cbdata,int handler_index){};
public:
	E15_DB_Callback(){};
	virtual ~E15_DB_Callback(){};
};

typedef struct E15_DB_Module_Datas
{
	E15_Value * fields;			//输出字段信息，为0表示不关心	
	E15_Value * records;		//当该值为0，表示通过回调来处理返回数据
	E15_Value * params;		//输出参数,存储过程产生的参数
}E15_DB_Module_Datas;

/*
请求的json支持两种模式
1、
[
	{
		{key:value},
		....
		{key:value}
	},
	...
	{
		{key:value},
		....
		{key:value}
	}	
]
---------------------

2、json_field 配合json_input
	json_field = 
	{
		{key:pos},
		....
		{key:pos}
	}

	json_input = 
	[
		[val,...,val],
		....
		[val,...,val]
	]

	当key值比较多且重复使用时，建议采用模式2,把key的设置缓存起来，可以大大提高效率

*/


typedef struct E15_DB_Module_ReqBase
{
	const char * sqltext;		//需要执行的sql语句,当该值为NULL，表示使用templateid，否则执行sqltext	

	unsigned long templateid;			//数据库模板号
	unsigned long sub_id;				//子模板号，方便扩展语句，或者新增语句，避免增加语句的烦恼,//当此值为0，表示只需要templaiteid，否则 templateid + sub_id来确定模板

	E15_Value * json_field;		//独立的字段描述，当此值存在时
	E15_Value * json_input; 	//输入数据(用作参数绑定)，当该请求为异步操作时,该值应该是new出来的，json_input会被底层使用并释放。该值会被置为NULL

	//为了提高效率，使用以下标志来规定json_field,jison_input的生存周期，默认为0
	short json_field_need_del; //异步调用时，当此值为0,json_field生存周期必须在OnSessionEnd之后，此值为1,底层释放，上层不能继续使用
	short json_input_need_del; //异步调用时，当此值为0,json_input生存周期必须在OnSessionEnd之后，此值为1,底层释放，上层不能继续使用
}E15_DB_Module_ReqBase;

typedef struct E15_DB_Module_ReqExt
{
	E15_Id * data_sid;			//当E15_DB_Module_Datas 不为空，且E15_DB_Module_Datas::records 不为空值时，此参数无效；否则，当data_sid不为NULL，表示执行后不自动回调OnData,需要通过fetch()获取数据
	int		force_sync;			//强制同步执行(必须执行完毕，请求才返回，避免多线程脏数据，比如delete ,insert的执行)
	int 	no_commit;			//本次请求是否提交，用来作大数据量拷贝时提高效率
}E15_DB_Module_ReqExt;


typedef struct E15_DB_Module_InitInfo
{
	const char * module_name;
	const char * db_plugin;
	const char * template_ini;
	int max_connect ;
	const char * dbname;
	const char * charset; //连接用的字符集
	

	E15_DB_Module_InitInfo()
	{
		module_name = 0;
		db_plugin = 0;
		template_ini = 0;
		max_connect = 0;
		dbname = 0;
		charset = 0; //连接用的字符集
	};
}E15_DB_Module_InitInfo;

enum E15_DB_ScriptType
{
	E15_DB_ScriptType_None,
	E15_DB_ScriptType_Lua,
	E15_DB_ScriptType_Python,
	E15_DB_ScriptType_JavaScript,
	E15_DB_ScriptType_Max
};

//每个Module对应一个数据库连接池
class E15_db_module_API  E15_DB_Module : public E15_QueueItem
{
public:
	E15_DB_Module(){};
	virtual ~E15_DB_Module(){};

	//数据库插件，注册回调，指定模板，指定最大连接数
	virtual void Init(E15_DB_Callback * cb,E15_DB_Module_InitInfo * dbinfo) = 0;
	virtual void Init(E15_DB_Callback * cb,const char * module_name,const char * db_plugin,const char * template_ini,int max_connect ,const char * dbname) = 0;
	virtual void Start(const char * url,const char * user = 0,const char * pwd = 0,int port = 0) = 0;
	virtual void Stop() = 0;
	//统计运行信息
	virtual void Info(void * cbdata) = 0;
public:
	//ret_data 不为0，输出数据到ret_data->record_out，{status:0,msg:"",rows:[{},{}]},否则，异步回调OnData
	virtual int Request(void * cbdata,E15_DB_Module_ReqBase * req,const E15_Id *req_sid = 0,E15_DB_Module_ReqExt * ext = 0,E15_DB_Module_Datas * ret_data = 0) = 0;

	virtual int BatchExec(void * cbdata,E15_DB_Module_ReqBase * req[],int cnt,const E15_Id *req_sid = 0) = 0;//批量执行，可以保证执行顺序且同时提交。//仅支持异步模式

	virtual int Fetch(const E15_Id * data_session,E15_Value * data,int max_row = 1) = 0;
	virtual void CloseSession(E15_Id * data_session) = 0;//提前结束一个数据查询
	
	virtual void ResumeDataReturn(int handle_index) = 0;
	
	virtual int EnableScript(E15_DB_ScriptType type,const char * init_param) = 0;//
};

extern "C"
{
	E15_db_module_API E15_DB_Module * Create_E15_DB_Module();
};

#endif
