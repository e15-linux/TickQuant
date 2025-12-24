#ifndef __E15_script_glue_H
#define __E15_script_glue_H

#ifdef E15_script_glue_export
        #ifndef E15_script_glue_API
                #ifdef WIN32
                        #define E15_script_glue_API __declspec(dllexport)
                #else
                        #define E15_script_glue_API __attribute__((visibility("default")))
                #endif
        #endif
#else
        #ifndef E15_script_glue_API
                #ifdef WIN32
                        #define E15_script_glue_API __declspec(dllimport)
                #else
                        #define E15_script_glue_API
                #endif
        #endif
#endif

typedef struct E15_script_share
{
    struct E15_dispatch_  ** dp;              //主处理线程(在不需要service的应用程序中)
    struct E15_socket_    ** sock;              //通常情况下，
    struct E15_service_   ** service;
    void * data;
}E15_script_share;

typedef struct E15_script_cache E15_script_cache;
typedef struct E15_script_glue  E15_script_glue;
typedef struct E15_script_runtime_data E15_script_runtime_data;
typedef struct E15_script_gw_list E15_script_gw_list;
typedef struct E15_script_glue_api E15_script_glue_api;

typedef struct E15_script_callback
{
    int     (*WaitMsg)(E15_script_glue * glue);
}E15_script_callback;

typedef struct E15_script_api
{
    struct E15_sys_api * sys;
    struct E15_c_Api  *c;
    struct E15_cxx_Api *cxx;
}E15_script_api;

struct E15_script_glue
{
    E15_script_cache        * cache;            //提供给脚本的缓存数据对象，方便脚本快速使用
    E15_script_runtime_data * runtime_data;  //脚本数据
    E15_script_share * share;
    struct E15_dispatch_ ** dp;         //当前脚本所处线程对象
    E15_script_gw_list *gw_list;        //微服务网关列表
    E15_script_glue_api * api;
    E15_script_api   * e15Api;
};

#pragma pack(1)
typedef struct E15_script_id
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
}E15_script_id;

#pragma pack()

typedef struct E15_script_gw_info
{
    int on_off;
    E15_script_id id;
    const struct E15_service_bus  * bus;
    const struct E15_service_gw_info * gw_info;
    unsigned long long seq;    
}E15_script_gw_info;

struct E15_script_gw_list
{
    E15_script_gw_info info[1024];
    struct E15_value_*   *hash; //方便按名字查找
};

struct E15_script_cache
{
    struct E15_service_cmd *cmd;
    long        cmd_seq;
    long        request_cnt;
    long        cache_index;

    struct E15_value_* * resp;
    struct E15_value_* * req;
    struct E15_value_* * msg;

    struct E15_string_* * s;
};

typedef struct E15_script_msg_json
{
    struct E15_string_ ** data;          //附件
    const char * data_ptr;
    long   data_len;
    struct E15_value_* * v;
}E15_script_msg_json;

typedef struct E15_script_service_info
{
    const struct E15_service_bus * bus;
    const struct E15_service_gw_info * gw;
    struct E15_id * id;       
}E15_script_service_info;

typedef struct E15_script_msg
{
    int msg_type;   //0: timer,1 msg ,4,gw_status,5,web sock notify
    int msg_ext; //0,other,1:request,2:response,3:notify
    union
    {
        struct E15_script_service_info * service;//消息源基本信息
        struct script_app_msg_data * app_msg;
        void * ptr;//其他参数
    };
    union
    {
        struct E15_service_cmd        *cmd;    //消息
        struct E15_ServiceCmd         *cmdcxx;
    };
    E15_script_msg_json *      json;   //消息体
    long long ret;
    void (*del_ptr)(void * );
}E15_script_msg;

typedef int (*E15_script_ffi_func)(E15_script_glue * itf,int param_start);

typedef struct E15_script_call_ret
{
    int type; //0:void,1: long long,2:double,3:ptr
    union 
    {
        void * ptr;
        const char * str;
        long long llVal;
        int iVal;
        long lVal;
        double dblVal;
    }val;
}E15_script_call_ret;

typedef struct E15_script_thd_data E15_script_thd_data;

typedef struct E15_script_thread_api
{
    E15_script_thd_data * (*OnThreadInit)(int thd_index);
    void (*OnThreadExit)(int thd_index,E15_script_thd_data *);
    void (*PrepareCall)(E15_script_thd_data *);
    void (*PostCall)(E15_script_thd_data *);
}E15_script_thread_api;

typedef struct E15_script_api_base
{
    const char * Type;
    void (*Init)( E15_script_share * share);
    void (*UnInit)();
    
    E15_script_glue * (*Create)(const char * pre_load);//pre_load,用来加载相关基础库
    void (*Delete)(E15_script_glue *glue);
    void (*Reset)(E15_script_glue * glue);
    int (*Run)(E15_script_glue * glue,const char * fn,E15_script_runtime_data * app_data,struct E15_dispatch_* * dp);
    void (*Reload)(E15_script_glue * glue,const char * fn);
    void (*SetMainDir)(const char * fmt,...); //用于设置环境变量等情况，便于脚本中的include等操作

    //增加线程相关调用（）
    E15_script_thread_api * thd_api;
}E15_script_api_base;

typedef struct E15_script_api_ext
{
    //注册变量，获取注册变量
    void (*RegisterPtr)(E15_script_glue * glue,const char * name,void * data);
    void * (*FindPtr)(E15_script_glue * glue,const char * name);
}E15_script_api_ext;

typedef struct E15_script_api_call
{
    //出参
    long long (*GetInt)(E15_script_glue *,int );
    double (*GetDbl)(E15_script_glue *,int );
    const char * (*GetStr)(E15_script_glue *,int );
    void * (*GetPtr)(E15_script_glue *,int );
    //入参
    void (*PushInt)(E15_script_glue * glue,long long iVal);
    void (*PushDbl)(E15_script_glue * glue,double val);
    void (*PushStr)(E15_script_glue * glue,const char * str);
    void (*PushPtr)(E15_script_glue * glue,void * ptr);

    //运行
    int (*Resume)(E15_script_glue * glue ,int flag );
    int (*Yield)(E15_script_glue * glue); //由于跨语言执行的问题，暂时不支持
    void (*BeginSyncCall)(E15_script_glue * glue);
    int (*CallScript)(E15_script_glue * glue,E15_script_call_ret *ret,const char * func_name,const char * fmt,...);

}E15_script_api_call;

typedef struct E15_script_api_msg
{
    int (*WaitMsg)(E15_script_glue * glue);
    E15_script_msg * (*GetMsg)(E15_script_glue * glue);
    //脚本与C之间消息通信
    //消息创建和赋值
    E15_script_msg * (*CreateMsg)();
    void (*DeleteMsg)(E15_script_msg *);
    void (*SetData)(E15_script_msg *msg,struct E15_string_ * ** data,int decode); //decode 是否转换为json
    void (*SetValue)(E15_script_msg *msg,struct E15_value_* ** v);

    //消息发送
    int (*PushMsg)(E15_script_glue * glue,E15_script_msg ** msg);
    int (*PostMsg)(E15_script_glue * glue,E15_script_msg ** msg); //当处于应用级同步等待时可丢弃
    void (*RegisterHandler)(E15_script_glue * glue,int (*handler)(E15_script_glue * glue,E15_script_msg * msg));
}E15_script_api_msg;

typedef struct E15_script_api_service
{
    //服务状态
    void (*OnServiceStart)(E15_script_glue * glue,struct E15_service_ **service,const char * script_file,E15_script_runtime_data * app_data,struct E15_dispatch_* * dp);
    void (*GwStatus)(E15_script_glue * glue,E15_script_gw_info * info,const char * script_file,E15_script_runtime_data * app_data,struct E15_dispatch_* * dp);

    //与内部其他节点消息通信
    void (*RequestMsg)(E15_script_glue * glue,struct E15_id * id, struct E15_service_cmd * cmd, const char * data, int len);
    void (*ResponseMsg)(E15_script_glue * glue,struct  E15_id * id, struct E15_service_cmd * cmd, const char * data, int len);
    void (*NotifyMsg)(E15_script_glue * glue,struct  E15_id * id, struct E15_service_cmd * cmd, const char * data, int len);
    //定时器，最终会产生一个消息回调
    void (*SetTimer)(E15_script_glue * glue,struct  E15_id * id,unsigned long repeatCount,unsigned long ms,struct E15_id * timerid,struct E15_service_cmd * cmd, const struct E15_string_* * json);
    void (*ClearTimer)(E15_script_glue * glue,const struct E15_id * timer_id);
    //给自己发送一个消息
    void (*SelfCall)(E15_script_glue * glue,struct E15_id * id,struct E15_service_cmd * cmd,const char * data,int len );

    void (*Dispatch)(E15_script_glue * glue,long msg,long submsg,void * v);//v is a E15_object *
    void (*Push)(E15_script_glue * glue,const struct E15_id * sender,const struct E15_id * receiver,unsigned long msgid,long submsg,const char * data,int len );
    //连接到内部节点
    int (*Login)(E15_script_glue * glue,struct E15_value_* * gw);

    //增加s系列函数，方便脚本代码编写
    struct
    {
        void (*RequestMsg)(E15_script_glue * glue,struct E15_id * id, struct E15_service_cmd * cmd, struct E15_string_* * s);
        void (*ResponseMsg)(E15_script_glue * glue,struct  E15_id * id, struct E15_service_cmd * cmd, struct E15_string_* * s);
        void (*NotifyMsg)(E15_script_glue * glue,struct  E15_id * id, struct E15_service_cmd * cmd, struct E15_string_* * s);
        void (*SelfCall)(E15_script_glue * glue,struct E15_id * id,struct E15_service_cmd * cmd,struct E15_string_* * s );
        void (*Push)(E15_script_glue * glue,const struct E15_id * sender,const struct E15_id * receiver,unsigned long msgid,long submsg,struct E15_string_* * s );
    }s;
}E15_script_api_service;


typedef struct E15_script_timer_callback E15_script_timer_callback;

typedef struct E15_script_api_timer
{
    void (*SetTimer)(E15_script_glue * glue,unsigned long repeatCount,unsigned long ms,E15_script_timer_callback * cb);
    void (*ClearTimer)(E15_script_glue * glue,const struct E15_id * timer_id);
}E15_script_api_timer;

struct E15_script_glue_api
{
    E15_script_api_base *base;
    E15_script_api_ext *ext;
    E15_script_api_call *call;
    E15_script_api_msg *msg;
    E15_script_api_service *service;
    E15_script_api_timer * timer;
    E15_script_api   * e15Api;
};

#ifdef __cplusplus
extern "C" {
#endif
        E15_script_glue_API E15_script_glue_api * get_E15_script_glue_api();
#ifdef __cplusplus
};
#endif

#endif