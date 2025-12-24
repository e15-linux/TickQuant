from ffi_helper import ffi

ffi.cdef("""

typedef struct E15_id
{
	union
	{
		struct
		{
			unsigned int h;//对象的id(高位)
			unsigned int l;//对象的id(低位)
		};
		long long id;
		void * ptr;
	};
} E15_id;
         
         
typedef struct E15_http_session_base
{
	E15_id sid;
    int is_login_ok;
    union 
    {
        long long    session_int[16];//常用的数据
        E15_id       session_ids[16];
    };
}E15_http_session_base;

""",packed=True)

ffi.cdef("""
         
typedef struct E15_value_ *  E15_value;
typedef struct E15_string_ *   E15_string;
typedef struct E15_string_array_ *   E15_string_array;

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
}E15_http_request;

typedef struct E15_http_session
{
    E15_http_session_base * base;
    E15_string * user_id;
    E15_string * user_name;//为了加快速度，部分常用字段可以存放在这里
    E15_string * user_pwd;
    E15_string * user_mail;
    E15_string * user_department;
    E15_string * user_role_name;
    long long    user_role_int;
    E15_value * v; //以key,value存放的数据
}E15_http_session;

typedef struct E15_lua_msg_queue E15_lua_msg_queue;
typedef struct E15_http_item E15_http_item;

typedef struct E15_http_api
{
    int (*Status)(E15_http_item * http_item,int status);
    int (*Header)(E15_http_item * http_item,const char * header,const char * fmt,...);
    int (*HeaderVag)(E15_http_item * http_item,const char * header,const char * fmt,void * ap);
    int (*Write) (E15_http_item * item,const char * ptr,long len);
    int (*Printf)(E15_http_item * item,const char * fmt,...);
    int (*PrintfVag)(E15_http_item * item,const char * fmt,void * ap);
    int (*PrintJson)(E15_http_item * item,E15_value * json,int debug);
    int (*Finish)(E15_http_item * item);
    int (*SendFile)(E15_http_item * item,const char * fn,const char * download);
    int (*SendContent)(E15_http_item * item,const char * fn,E15_value * dyna_data);
    int (*WriteJson)(E15_http_item * item,void * pre,long pre_len,E15_value * json);
    int (*WriteCmdData)(E15_http_item * item,void * pre,long pre_len,const char * data,long data_len);
    int (*WS_Notify)(E15_http_item * item,E15_id * id,void * pre,long pre_len,E15_value * json);
    int (*SessionBegin)(E15_http_item * item);
    int (*DecodeHeader)(E15_value * data,E15_string * s);
    int (*WriteS) (E15_http_item * item,E15_string * s);
    void (*SetZip)(E15_http_item * item,int zip);
    void (*Flush)(E15_http_item * item);
}E15_http_api;

typedef struct E15_http_runtime_data
{
    E15_http_item         *item;
    E15_id id;
    const E15_http_connnect_info * connect;
    E15_http_request        * request;
    E15_http_session        * session;   //用于存放或者读取session数据 
    E15_http_api          * api;
}E15_http_runtime_data;

""")