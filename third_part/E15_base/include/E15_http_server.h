#ifndef __E15_http_server_H
#define __E15_http_server_H

#include "E15_object.h"
#include "E15_value.h"
#include "E15_string.h"
#include "E15_socket.h"
#include "E15_thread.h"
#include "E15_service.h"
#include "E15_ini.h"

typedef struct E15_HttpServerUserdata
{
    E15_Id id;
    E15_Id id1;
    E15_Id id2;
    void * cbdata;
    void * cbdata2;
    void * cbdata3;
}E15_HttpServerUserdata;

typedef struct E15_HttpConnnectInfo
{
    const char * remote_addr;
    int          remote_port;
    const char * local_addr;
    int          local_port;
}E15_HttpConnnectInfo;

typedef struct E15_HttpRequest
{
	const char * method;
    const char * url;
    const char * query_string;
    E15_Value * query_params; //
    E15_Value * form_params; //
	E15_Value * headers;
	E15_String * data;
    int is_dir;
}E15_HttpRequest;

#pragma pack(1)
typedef struct E15_HttpSessionDataBase
{
    E15_Id sid;
    int is_login_ok;
    union 
    {
        long long    session_int[16];//常用的数据
        E15_Id       session_ids[16];
    };
}E15_HttpSessionDataBase;
#pragma pack()

typedef struct E15_HttpSessionData
{
    E15_HttpSessionDataBase * base;
    E15_String * user_name;//为了加快速度，部分常用字段可以存放在这里
    E15_String * user_pwd;
    E15_String * user_role;
    E15_Value * session_data; //以key,value存放的数据
}E15_HttpSessionData;

class E15_HttpSessionLock
{
public :
    E15_HttpSessionLock(){};
    virtual ~E15_HttpSessionLock(){}

    virtual void Lock() = 0;
    virtual void Unlock() = 0;
};

typedef struct E15_HttpServerInfo
{
    const char * work_root;
    const char * doc_root;
}E15_HttpServerInfo;

typedef struct E15_HttpRequestItem
{
    const E15_Id * id;//本次操作的标识    
    const E15_HttpConnnectInfo * connect;
    E15_HttpSessionData * session_data;

	E15_HttpRequest  * request;
    E15_HttpServerUserdata * userdata;

    E15_HttpSessionLock * session_lock;
    E15_HttpServerInfo * server_info;
}E15_HttpRequestItem;

typedef struct E15_HttpServerAppDataMgr
{
    const void * app_data;
    void * (*Create)(const void * app_data,int thd_index);
    void (*Release)(void * thd_data,const void * app_data,int thd_index);
}E15_HttpServerAppDataMgr;

class E15_HttpServer;

class E15_cxx_object_API E15_HttpCallback : public E15_Object
{
public:
    virtual int on_request_start(E15_HttpServer * itf,const E15_HttpRequestItem * req) = 0; //返回0,交由底层处理，否则由应用层处理后续所有，包括调用Finish
    virtual int on_request_end(E15_HttpServer * itf,const E15_HttpRequestItem * req) = 0;

    virtual int on_ws_connect(E15_HttpServer * itf,E15_HttpRequestItem * ) = 0;
    virtual int on_ws_disconnect(E15_HttpServer * itf,E15_HttpRequestItem * ) = 0;
    virtual int on_ws_data(E15_HttpServer * itf,E15_HttpRequestItem * ,E15_String * data) = 0;

};

class E15_Dispatch;

typedef struct E15_HttpListenInfo
{
    int http_port;
    int ssl_port;
}E15_HttpListenInfo;

class E15_cxx_object_API E15_HttpServer 
{
public:
    E15_HttpServer();
    virtual ~E15_HttpServer();

public:
    /*
    params = 
        {
            conf:{
                worker:str,         //http的哦嗯作路径，存放不直接对外的文件，包括受保护的js/lua/html资源
                document_root:str,  //web根路径
                domain_name:str,    //域名
                ip:str,             //监听的地址，不配置则为所有IP，
                http_port:int,      //http协议端口
                ssl_port:int,       //https协议端口
                ssl_certificate:str,//ssl证书
                chunk_mode:1 or 0   //是否支持chunk模式，（不配置情况下为支持，为了兼容部分不支持chunk模式的客户端）
                service_handler:str //E15_Service相关状态事件执行脚本
            },
            path:{
                k：v      //特殊路径替换规则
                ...
            },
            dir_enable:{
                dir:flag  1 or 0  //允许文件列表的目录，默认不允许
            }
        }
    */
    void Start(E15_HttpCallback * cb,E15_Value * params,E15_HttpServerAppDataMgr * dmg,E15_Socket * sock);
    void Stop();
    
    void SendFile(const E15_Id * id,const char * fn,const char * download_name = 0);

    void Response(const E15_Id * id,int status,E15_String * data,E15_Value * headers = 0);
    //一次完成所有数据返回并结束请求
    //以trunked方式返回数据，
    //返回状态码和头域信息，只能调用一次
    void Status(const E15_Id * id,int status);
    void Header(const E15_Id * id,const char * header,const char * fmt,...);
    void HeaderList(const E15_Id * id,E15_Value * headers);
    //返回数据,当data = 0时，结束请求。
    //发送Websocket数据
    void Write(const E15_Id * id,E15_String *& data);
    void Write(const E15_Id * id,const char * data,int len);
    void Printf(const E15_Id * id,const char * fmt,...);
    void PrintfVag(const E15_Id * id,const char * fmt,va_list ap);

    void BindService(E15_Service * service_itf);
    void GwStatus(E15_ServiceInfo  * info,int on_off);

    void RunScript(const E15_Id * id,const char * fn);
    void ScriptMsg(const E15_Id * id,E15_ServiceInfo * info,E15_ServiceCmd * cmd,E15_String *& data);
    void ScriptJson(const E15_Id * id,E15_ServiceInfo * info,E15_ServiceCmd * cmd,E15_Value *& json);

    void Close(const E15_Id * id);
    const char * ScriptType();

    void BindDispatch(E15_Dispatch * dp_itf);

    E15_HttpListenInfo * ListenInfo();
private:
    class E15_HttpServerData * data;
};

E15_cxx_object_API void E15_HttpServer_ParamsFromIni(E15_Value * p,const char * ini);
E15_cxx_object_API void E15_HttpServer_ParamsFromIni(E15_Value * p,E15_Ini * ini);

#endif