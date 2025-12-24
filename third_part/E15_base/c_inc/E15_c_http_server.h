#ifndef __E15_c_http_server_H
#define __E15_c_http_server_H

#include <stdarg.h>

#include "E15_c_object.h"
#include "E15_c_string.h"
#include "E15_c_value.h"
#include "E15_c_socket.h"
#include "E15_c_thread.h"
#include "E15_c_service.h"
#include "E15_c_config.h"
#include "E15_c_dispatch.h"

#ifdef __cplusplus
extern "C" {
#endif

E15_object_oitf(E15_http_server)

typedef struct E15_http_server_ * E15_http_server;

typedef struct E15_http_server_userdata
{
    E15_id id;
    E15_id id1;
    E15_id id2;
    void * cbdata;
    void * cbdata2;
    void * cbdata3;
}E15_http_server_userdata;

typedef struct E15_http_connnect_info
{
    const char * remote_addr;
    int          remote_port;
    const char * local_addr;
    int          local_port;
}E15_http_connnect_info;

typedef struct E15_http_request
{
	const char * method;
    const char * url;
    const char * query_string;
    E15_value * query_params; //
    E15_value * form_params; //
	E15_value * headers;
	E15_string * data;
    int is_dir;
}E15_http_request;

#pragma pack(1)
typedef struct E15_http_session_data_base
{
    E15_id sid;
    int is_login_ok;
    union 
    {
        long long    session_int[16];//常用的数据
        E15_id       session_ids[16];
    };
}E15_http_session_data_base;
#pragma pack()

typedef struct E15_http_session_data
{
    E15_http_session_data_base * base;
    E15_string * user_id;
    E15_string * user_name;//为了加快速度，部分常用字段可以存放在这里
    E15_string * user_pwd;
    E15_string * user_mail;
    E15_string * user_department;
    E15_string * user_role_name;
    long long    user_role_int;
    E15_value * session_data; //以key,value存放的数据
}E15_http_session_data;

typedef struct E15_http_server_info
{
    const char * work_root;
    const char * doc_root;
}E15_http_server_info;

typedef struct E15_http_request_item
{
    const E15_id * id;//本次操作的标识    
    const E15_http_connnect_info * connect;
	E15_http_session_data * session_data;   //用于存放或者读取session数据 
    E15_http_request  * request; 
    //以下四个参数，仅仅为了方便现有管理平台的多次交互模式
    E15_lock  * session_lock;   //访问session_data时，需要加锁,确保安全
    E15_http_server_userdata * userdata;
    struct E15_HttpRequestItem *cxx_req_item;
    void (*del_cxx_req)(struct E15_HttpRequestItem *);
    E15_http_server_info * server_info;   
    //
}E15_http_request_item;

typedef struct E15_http_websock_info
{
    const E15_id * id;//本次操作的标识    
    const E15_http_connnect_info * connect;
    E15_http_server_userdata * userdata;
    int is_client;
}E15_http_websock_info;

typedef struct E15_http_server_callback
{
    // <0 拒绝请求，==0,交由底层处理，>0 ,应用层托管，由应用层处理后续所有，直到调用Finish,或者resonse 空
    struct 
    {
        int (*request_start)(E15_http_server * itf,const E15_http_request_item * req); 
        int (*request_end)(E15_http_server * itf,const E15_http_request_item * req);
    }http;
    struct
    {
        int (*on_connect)(E15_http_server * itf,E15_http_request_item* r,E15_http_websock_info * );
        int (*on_disconnect)(E15_http_server * itf,E15_http_request_item* r,E15_http_websock_info * );
        int (*on_data)(E15_http_server * itf,E15_http_request_item* r,E15_http_websock_info * ,E15_string * data);
    }ws; //websock
    struct
    {
        const void * app_data;
        void * (*create)(const void * app_data,int index);
        void (*release)(void * thd_data,const void * app_data,int index);    
    }app;
}E15_http_server_callback;

typedef struct E15_http_response_info
{
    int status;
    E15_value * headers;
    E15_string * data;
}E15_http_response_info;

/*
params = 
    {
        conf:{
            worker:str,         //http的哦嗯作路径，存放不直接对外的文件，包括受保护的js/lua/html资源
            document_root:str,  //web根路径
            domain_name:str,    //域名
            ip:str,             //监听的地址，不配置则为所有IP，
            http_port:int,           //http协议端口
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
typedef struct E15_http_listen_info
{
    int http_port;
    int ssl_port;
}E15_http_listen_info;

typedef struct E15_http_server_
{
    void (*Start)(E15_http_server * itf,E15_value * params,E15_http_server_callback * cb,E15_socket * sock);
    void (*Stop)(E15_http_server * itf);
    
    //发送文件，当download_name = 0时，发送文件内容，否则下载文件
    void (*SendFile)(E15_http_server * itf,const E15_id * id,const char * fn,const char * download_name );
    //一次完成所有数据返回并结束请求
    void (*Response)(E15_http_server * itf,const E15_id * id,E15_http_response_info * info,void (*del_response_info)(void *));

    //动态返回结果，内部以trunked方式返回数据，
    //返回状态码信息，只能调用一次
    void (*Status)(E15_http_server * itf,const E15_id * id,int status);
    //返回头域信息，以header = 0结束头域
    void (*Header)(E15_http_server * itf,const E15_id * id,const char * header,const char * fmt,...);
    void (*HeaderVag)(E15_http_server * itf,const E15_id * id,const char * header,const char * fmt,va_list ap);
    void (*HeaderList)(E15_http_server * itf,const E15_id * id,E15_value ** headers);

    //发送Websocket数据
    void (*Write)(E15_http_server * itf,const E15_id * id,E15_string ** data);
    void (*Printf)(E15_http_server * itf,const E15_id * id,const char * fmt,...);
    void (*PrintfVag)(E15_http_server * itf,const E15_id * id,const char * fmt,va_list ap);

    void (*BindService)(E15_http_server * http_itf,E15_service * service_itf);
    void (*GwStatus)(E15_http_server * http_itf,E15_service_info  * info,int on_off);

    void (*RunScript)(E15_http_server * itf,const E15_id * id,const char * script_file);
    //向指定的http session 送消息
    void (*ScriptMsg)(E15_http_server * itf,const E15_id * id,E15_service_info * info,E15_service_cmd * cmd,E15_string ** data);
    void (*ScriptJson)(E15_http_server * itf,const E15_id * id,E15_service_info * info,E15_service_cmd * cmd,E15_value ** json);

    void (*Close)(E15_http_server * itf,const E15_id * id);

    void (*SessionBegin)(E15_http_server * itf,const E15_id * id);
    const char * (*CurentScriptType)(E15_http_server * itf); //当前支持的脚本类型 lua,py,js ...
    void (*BindDispatch)(E15_http_server * http_itf,E15_dispatch * dp_itf);

    E15_http_listen_info * (*ListenInfo)(E15_http_server * http_itf);
}E15_http_server_;

E15_c_object_API void E15_http_server_ParamsFromIni(E15_value * p,const char * ini);
E15_c_object_API void E15_http_server_ParamsFromIniObj(E15_value * p,E15_config * ini);


#ifdef __cplusplus
}
#endif

#endif
