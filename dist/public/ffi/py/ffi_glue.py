from ffi_helper import *
if 'glue' in locals():
    pass
else:
    ffi.cdef("""

    typedef struct E15_script_glue E15_script_glue;

    typedef struct E15_script_runtime_data E15_script_runtime_data;
    typedef struct E15_script_share E15_script_share;

    typedef struct E15_service_cmd
    {
        unsigned int version;
        E15_id  receiver;
        E15_id  sender;
        unsigned int cmd;
        unsigned int seq;
        int status;
        union
        {
            struct
            {
                unsigned char isLast;	//最后一条
                unsigned char zipType;	//数据是否压缩，0,非压缩，其他，压缩（压缩算法编号）
                unsigned char encryptType;//是否加密，0，明文，非0，加密算法,1:des,2,aes,3,md5....
                unsigned char ttl;		//生存周期，转发次数
            };
            unsigned int flags;
        };
    } E15_service_cmd;
            
    """,packed=True)

    ffi.cdef("""

    typedef struct E15_service_bus
    {
        union 
        {
            E15_id id;
            E15_id bus_id;
            E15_id net_id;
        };
        unsigned int N;
        const char * name;
        const char * role;
        const char * group;
        int          port;

        const char * ip;     //把ip地址信息提交给上层做参考
        short	     balance;	
        char 		is_addr_change;
        char 		byte_order;
    }E15_service_bus;

    typedef struct E15_script_gw_info
    {
        int on_off;
        E15_id id;
        const struct E15_service_bus  * bus;
        const struct E15_service_gw_info * gw_info;
        unsigned long long seq;    
    }E15_script_gw_info;

    typedef struct E15_script_gw_list
    {
        E15_script_gw_info info[1024];
        E15_value   *hash; //方便按名字查找
    }E15_script_gw_list;

    typedef struct E15_script_msg_json
    {
        E15_string* data;          //附件
        const char * data_ptr;
        long   data_len;
        E15_value * v;
    }E15_script_msg_json;

    typedef struct E15_service_gw_info
    {
        E15_id 			gw_id;
        unsigned int	   	gw_type;
        void * gw_data;
    }E15_service_gw_info;

    typedef struct E15_script_service_info
    {
        const struct E15_service_bus * bus;
        struct E15_service_gw_info * gw;
        struct E15_id * id;    
    }E15_script_service_info;

    typedef struct E15_script_msg
    {
        int msg_type;   //0: timer,1 msg ,4,gw_status,5,web sock notify
        int msg_ext; //0,other,1:request,2:response,3:notify
        union
        {
            E15_script_service_info * service;//消息源基本信息
            struct Strategy_Msg * app_msg;
            void * ptr;//其他参数
        };
        union
        {
            struct E15_service_cmd        *cmd;    //消息
            struct E15_ServiceCmd         *cmdcxx;
        };
        E15_script_msg_json *      json;   //消息体
        long long ret;
    }E15_script_msg;

    typedef struct E15_script_api_base
    {
        const char * Type;
        void (*Init)( E15_script_share * share);
        void (*UnInit)( );
        E15_script_glue * (*Create)(const char * pre_load);
        void (*Delete)(E15_script_glue *glue);
        void (*Reset)(E15_script_glue * glue);
        int (*Run)(E15_script_glue * glue,const char * fn,E15_script_runtime_data * app_data,E15_dispatch * dp);
        void (*Reload)(E15_script_glue * glue,const char * fn);
    }E15_script_api_base;
             
typedef struct E15_script_timer_callback
{
    int msg_type;
    int msg_ext;
    struct E15_id timerid;
	struct E15_id receiver;
	struct E15_id sender;
}E15_script_timer_callback;

typedef struct E15_script_api_timer
{
    void (*SetTimer)(E15_script_glue * glue,unsigned long repeatCount,unsigned long ms,E15_script_timer_callback * cb);
    void (*ClearTimer)(E15_script_glue * glue,const struct E15_id * timer_id);
}E15_script_api_timer;

    typedef struct E15_script_api_ext
    {
        //注册变量，获取注册变量
        void (*RegisterPtr)(E15_script_glue * glue,const char * name,void * data);
        void * (*FindPtr)(E15_script_glue * glue,const char * name);
    }E15_script_api_ext;

    typedef int (*E15_script_ffi_func)(E15_script_glue * itf,int param_start);

    typedef struct E15_script_api_call
    {
        //出参
        long long (*GetInt)(E15_script_glue *,int );
        double (*GetDbl)(E15_script_glue *,int );
        const char * (*GetStr)(E15_script_glue *,int );
        void * (*GetPtr)(E15_script_glue *,int );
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
        //方便python脚本接口
        void (*RegisterHandler)(E15_script_glue * glue,int (*handler)(E15_script_glue * glue,E15_script_msg * msg));
    }E15_script_api_msg;

    typedef struct E15_script_api_service
    {
        //服务状态
        void (*OnServiceStart)(E15_script_glue * glue,struct E15_service_ **service,const char * script_file,E15_script_runtime_data * app_data,E15_dispatch * dp);
        void (*GwStatus)(E15_script_glue * glue,E15_script_gw_info * info,const char * script_file,E15_script_runtime_data * app_data,struct E15_dispatch * dp);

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
        int (*Login)(E15_script_glue * glue,void * gw);

        //增加s系列函数，方便脚本代码编写
        //增加s系列函数，方便脚本代码编写
        struct
        {
            //s = struct E15_string_* *
            void (*RequestMsg)(E15_script_glue * glue,struct E15_id * id, struct E15_service_cmd * cmd, void * s);
            void (*ResponseMsg)(E15_script_glue * glue,struct  E15_id * id, struct E15_service_cmd * cmd, void * s);
            void (*NotifyMsg)(E15_script_glue * glue,struct  E15_id * id, struct E15_service_cmd * cmd, void * s);
            void (*SelfCall)(E15_script_glue * glue,struct E15_id * id,struct E15_service_cmd * cmd,void * s );
            void (*Push)(E15_script_glue * glue,const struct E15_id * sender,const struct E15_id * receiver,unsigned long msgid,long submsg,void * s );
        }s;
    }E15_script_api_service;

    typedef struct E15_object_api
    {
        struct E15_sys_api * sys;
        struct E15_c_Api  *c;
        struct E15_cxx_Api *cxx;
    }E15_object_api;
             
    typedef struct E15_script_glue_api
    {
        E15_script_api_base *base;
        E15_script_api_ext *ext;
        E15_script_api_call *call;
        E15_script_api_msg *msg;
        E15_script_api_service *service;
        E15_script_api_timer * timer;
        E15_object_api   * e15Api;
    }E15_script_glue_api;

    typedef struct E15_script_cache
    {
        E15_service_cmd *cmd;
        long        cmd_seq;
        long        request_cnt;
        long        cache_index;

        E15_value * resp;
        E15_value * req;
        E15_value * msg;

        E15_string * s;
    }E15_script_cache;

    typedef struct E15_PtrRef
    {
        void * ptr;
        void** ref;
    }E15_PtrRef;

    typedef struct E15_sys_api
    {
        void * (*Alloc)( int size); 
        void (*Free)(void * ptr);

        E15_PtrRef * (*AllocPtrRef)();//分配一个指针,并返回引用地址()
        void  (*FreePtrRef)(E15_PtrRef *ref_ptr);

        void * (*AllocArray)(int cnt,int size);
        void (*FreeArray)(void * ptr,int cnt);

        void (*Printf)(int level,const char * fmt,...);
        void (*Log)(int level,const char * fmt,...);
        void (*Strcpy)(void * dest,void * src);
        void (*Strncpy)(void * dest,void * src,long len);
        void (*Memcpy)(void * dest,void * src,long len);
    }E15_sys_api;

    struct E15_script_glue
    {
        E15_script_cache * cache;
        union
        {
            E15_script_runtime_data * app;
            struct E15_http_runtime_data * http;
            struct E15_db_data * db;
            struct E15_strategy_info * strategy;
        }data;
        
        E15_script_share * share;
        E15_dispatch * dp;//线程对象
        E15_script_gw_list *gw_list;
        E15_script_glue_api * api;
        struct E15_object_api * e15;
    };

    E15_script_glue_api * get_E15_script_glue_api();
    """)

    import os
    import threading
    E15_GlueData = threading.local()
    E15_GlueData.glue = ffi.NULL
    E15_GlueData.e15Api = ffi.NULL
    E15_GlueData.glueApi = ffi.NULL
    E15_GlueData.dbffi = ffi.NULL
    E15_GlueData.dbapi = ffi.NULL

    glue_debug = os.environ.get('GLUE_DEBUG_MODE')
    if glue_debug == "on" :
        glue_ffi = ffi.dlopen("E15_glue.python.dll")
        E15_GlueData.glueApi = glue_ffi.get_E15_script_glue_api()
        E15_GlueData.e15Api = E15_GlueData.glueApi.e15Api

