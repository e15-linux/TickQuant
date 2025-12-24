#ifndef __E15_db_client_H
#define __E15_db_client_H


#ifdef E15_db_client_export
        #ifndef E15_db_client_API
                #ifdef WIN32
                        #define E15_db_client_API __declspec(dllexport)
                #else
                        #define E15_db_client_API __attribute__((visibility("default")))
                #endif
        #endif
#else
        #ifndef E15_db_client_API
                #ifdef WIN32
                        #define E15_db_client_API __declspec(dllimport)
                #else
                        #define E15_db_client_API
                #endif
        #endif
#endif

#include <stdarg.h>
#include "E15_string.h"
#include "E15_queue.h"

class E15_Value;
class E15_ValueTable;

enum E15_SqlCmdType
{
	E15_SqlCmd_SELECT,
	E15_SqlCmd_INSERT,
	E15_SqlCmd_REPLACE,
	E15_SqlCmd_UPDATE,
	E15_SqlCmd_MODIFY,
	E15_SqlCmd_DELETE,
	E15_SqlCmd_ALTER,
	E15_SqlCmd_CREAT,
	E15_SqlCmd_TRUNC,
	E15_SqlCmd_DESCRIBE,
	E15_SqlCmd_DROP,
	E15_SqlCmd_SPRC_call,//存储过程,mysql
	E15_SqlCmd_SPRC_begin,//存储过程,oracle
	E15_SqlCmd_SPRC,
	E15_SqlCmd_Other,
};

struct E15_SqlTextParamIn
{
	int			Index;
	E15_String	ParamName;
};

class E15_Value;
class E15_Date;

class E15_db_client_API E15_SqlParam : public E15_Object
{
public:
	E15_SqlParam(){};
	virtual ~E15_SqlParam(){};

	const char * name;
	int 	     index;
public:
	virtual void Bind(char p) = 0;
	virtual void Bind(unsigned char p) = 0;

	virtual void Bind(short p) = 0;
	virtual void Bind(unsigned short p) = 0;

	virtual void Bind(int p) = 0 ;
	virtual void Bind(unsigned int p) = 0 ;

	virtual void Bind(long p) = 0;
	virtual void Bind(unsigned long p) = 0;

	virtual void Bind(long long p) = 0 ;
	virtual void Bind(unsigned long long p) = 0 ;
	virtual void Bind(double p) = 0 ;
	virtual void Bind(E15_Date * d) = 0 ;
	virtual void Bind(E15_Value * v ) = 0;
	virtual void BindString(const char * p,int copy = 0) = 0 ;//字符串
	virtual void BindBlob(const char * blob,int len,int copy = 0) = 0 ;//二进制

	virtual void BindString(const E15_String * s,int copy = 0) = 0 ;//字符串
	virtual void BindVarchar(const char * s,int len,int copy = 0) = 0 ;//字符串

};

class E15_db_client_API E15_FieldValue : public E15_Object
{
public:
	E15_FieldValue(){};
	virtual ~E15_FieldValue(){};

	int index;
	const char * name;

public:
	virtual long long GetInt() = 0 ;
	virtual double GetDouble() = 0 ;
	virtual const char * GetString() = 0 ;
	virtual const char * GetBlob(int & length) = 0 ;
	virtual const char * GetBlob() = 0 ;
	virtual E15_String * GetData(E15_String * buf) = 0 ;
	virtual void Dump(E15_Value * v ) = 0;
};

enum E15_SqlOutParamType
{
	E15_SqlOutParamType_String,	//字符串
	E15_SqlOutParamType_Int,	//整数
	E15_SqlOutParamType_Double,	//浮点
	E15_SqlOutParamType_Date,	//日期
	E15_SqlOutParamType_Blob,	//
	E15_SqlOutParamType_Clob,	//

};

class E15_db_client_API E15_SqlAnalyseParam 
{
public:
	const char * name; 	//参数名字，可能为NULL，表示匿名参数,mysql ? ，按位置使用
	int index;			//c参数在语句中出现的位置，0 base,绝对位置
	int param_index;	//相对位置
	int is_virtual; 	//虚拟参数，#开头的参数，表示动态个数
	E15_SqlOutParamType out_type;		//若为输出参数，代表输出类型
	int out_len;						//若为输出参数，指定输出长度，0表示不指定，内部可能默认只有512长度

	//同名参数多次引用
	virtual int RefCount() = 0;
	virtual E15_SqlAnalyseParam * GetRef(int index) = 0;

//	virtual void AttachObj(void * obj, void (*release_obj)(void * )) = 0;
public:
	E15_SqlAnalyseParam(){};
	virtual ~E15_SqlAnalyseParam(){};
};

struct E15_SqlAnalyseParamArray
{
	/* data */
	E15_SqlAnalyseParam ** params;
	int cnt;
};

struct E15_SqlAnalyseInfo
{
	E15_SqlCmdType cmd_type;
	int dync_array_params; //是否存在动态参数，目前使用#方式
	E15_String * raw_sql;	//原始sql语句
	E15_String * stmt_sql;	//格式化处理后的语句

	E15_SqlAnalyseParamArray in_params;
	E15_SqlAnalyseParamArray out_params;
	int  in_params_total; //输入参数的绝对数量
};

class E15_db_client_API E15_SqlAnalyse
{
public:
	E15_SqlAnalyse(){};	
	virtual ~E15_SqlAnalyse(){};

	const E15_SqlAnalyseInfo * info;
public:
	virtual E15_SqlCmdType Analyse(const char *sqlstmt) = 0;
	virtual E15_SqlCmdType AnalyseFmt(const char *sqlstmt,...) = 0;
	virtual E15_SqlCmdType AnalyseVag(const char * sqlstmt_fmt,va_list ap) = 0;
	virtual void RebuildSqlByDynParam(E15_Value * json,E15_String * sql) = 0;

	virtual E15_SqlAnalyseParam * ByIndex(int idx) = 0;
	virtual E15_SqlAnalyseParam * ByName(const char * name) = 0;

};

typedef struct E15_SqlTemplateInfo
{
	E15_SqlAnalyse * analyse;
	unsigned long template_id;
	unsigned long sub_id;	
	
	const char * script_type;   // lua,python,js ...
	const char * script_file;	//脚本语言文件，如果不为空则表示为脚本语言
	const char * script_params; //脚本语言参数
}E15_SqlTemplateInfo;

class E15_SqlTemplate : public E15_QueueItem
{
public:
	E15_SqlTemplate()
	{
		info = 0;
	};
	virtual ~E15_SqlTemplate(){};

public:
	const E15_SqlTemplateInfo * info;
};

struct E15_SqlError
{
	long error_id;
	const char * errmsg;
};

class E15_db_client_API E15_SqlCmd
{
public:
	E15_SqlCmd(){

	};
	virtual ~E15_SqlCmd(){};
public:

	virtual int Reset() = 0 ;
	virtual int SetSql(const char* sql_text) = 0;
	virtual int SetSqlFmt(const char* sql_fmt,...) = 0;
	virtual E15_SqlParam * GetParam(int index) = 0 ;
	virtual E15_SqlParam * GetParam(const char * name) = 0 ;

	virtual int ReBuildSql() = 0; //一般当sqlite数据库文件发生切换等操作后需要重新建立

public:
	virtual int ExecuteSql() = 0 ;
	virtual int Fetch() = 0 ;

	virtual E15_FieldValue * GetResult(int index) = 0 ;
	virtual E15_FieldValue * GetResult(const char * name) = 0 ;
	virtual int GetFiledCount() = 0;

	const E15_SqlError * ErrorInfo;

	//新增接口 2022-04-09
	virtual E15_Value * OutParamByIndex(int index) {return 0;};
	virtual E15_Value * OutParamByName(const char * name) {return 0;};
	virtual E15_Value * OutParams() {return 0;}; //输出参数列表 {k1;v1,k2:v2,...};

	//内部需要重组语句
	virtual int ExecuteSqlWithArray(const char * sql,E15_Value * json_values,E15_Value *  json_fields = 0){return -1;}; //支持批量参数数组执行,提高效率	
	virtual int ExecuteSqlWithArray(E15_SqlAnalyse * analyse,E15_Value * json_values,E15_Value *  json_fields = 0){return -1;}; //支持批量参数数组执行,提高效率	

	virtual int BindParams(E15_Value * json_values,E15_Value * json_fileds,E15_SqlAnalyse * analyse = 0) = 0; //一次绑定参数
	virtual int FetchDBMSoutput(E15_Value * result,const char * key){return 0;};

	virtual int HasData(){return 0;};
	virtual int NextRow(){return 0;};
	virtual int FetchRows(E15_Value * rows,int max_cnt) = 0;
	virtual int GetFields(E15_Value *fields) = 0;
};

class E15_db_client_API E15_DB_Client
{
public:
	E15_DB_Client(){};
	virtual ~E15_DB_Client(){};

public:
	virtual int Open(const char * url,const char * user = 0,const char * pwd = 0,int port = 0) = 0;
	virtual void Close() = 0;

	virtual int ChangeDB(const char * db) = 0;
	virtual E15_SqlCmd * CreateCmd() = 0;

	virtual int SetAutoCommit(int enable = 1) = 0;
	virtual int StartTransition() = 0;
	virtual int Commit() = 0;
	virtual int IsOk() = 0 ;
	virtual void Ping() {};
	virtual void Rollback() {};
	virtual int IsDisconnectError(const E15_SqlError * ErrorInfo){return 0;};
	virtual void SetCharSet(const char * cs = "utf8") {};
	virtual int CheckDisConnect(E15_SqlCmd * cmd) {return 0;};
	virtual void SetAutoConnect(int auto_conn_flag = 0) {};//mysql，默认不会自动重联，在open之前设置

	//新增接口 2022-04-09
	virtual E15_SqlAnalyse * CreateAnalyse() = 0; //不同的库对语句的处理不一样
	virtual int DB_Type() = 0; //数据库类型
	virtual int IsPwdError(const E15_SqlError * ErrorInfo){return 0;}
	virtual int Init(const char * json){return 0;};//为了sqlite初始化单线程，后续也可以丰富初始化操作
public:
	const E15_SqlError * ErrorInfo;	
};

extern "C"
{
	E15_db_client_API	E15_DB_Client * Create_DB_Client();
	E15_db_client_API   E15_SqlAnalyse * Create_DB_Analyse();
};


#endif
