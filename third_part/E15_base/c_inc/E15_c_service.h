#ifndef __E15_c_service_H
#define __E15_c_service_H

#include "E15_c_object.h"
#include "E15_c_string.h"

#include "E15_c_socket.h"
#include "E15_c_timer.h"

#ifdef __cplusplus
extern "C" {
#endif

//不需要创建参数
E15_object_oitf(E15_service)

typedef struct E15_service_ * E15_service;

typedef struct E15_service_config
{
	const char * domain_ip;	//域服务器地址
	unsigned short domain_port;	//域服务器端口

	const char * node_name;		//节点名 或者 domain域名
	unsigned short local_port;	//指定端口， =0 随机分配

	const char * auth_plugin;
	const char * auth_ini;

	const char * domain_db; //作为domain模式运行，
	const char * auth_section;
}E15_service_config;

typedef struct E15_service_userinfo
{
	E15_id 				user_id;
	unsigned int	   	user_type;
	void 			* 	user_obj; //外部绑定
}E15_service_userinfo;

typedef struct E15_service_gw_info E15_service_gw_info;

typedef struct E15_service_node
{
	union 
	{
		E15_id id;
		E15_id bus_id;
		E15_id net_id;
	};
	const char * name;
	const char * ip;     //把ip地址信息提交给上层做参考
	int          port;
	const char * role;
	E15_service_gw_info * gw;
}E15_service_node;

//服务通信总线信息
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

typedef struct E15_service_baseinfo
{
	E15_id  id;//编号,资源编号
	char 	is_master; 		//配对模式中是否主动连接方
	char    is_domain;		//是否与总线控制器连接
	char 	is_online;		//是否在线
	char    domain_client;	//作为DomainServer运行时，看看是否内部配置的domain节点
}E15_service_baseinfo;

typedef struct E15_service_cmd E15_service_cmd;
//与其他网关互通
struct E15_service_gw_info
{
	E15_id 				gw_id;
	unsigned int	   	gw_type;
	void 		* 		gw_data;
	E15_id * (*receiver)(E15_service_cmd * cmd);
};

typedef struct E15_service_info
{
	const E15_service_bus * bus;	//通信总线信息
	const E15_service_baseinfo * base;
	E15_service_userinfo * user;
	E15_service_gw_info  * gw;
}E15_service_info;

#pragma pack(1)

struct E15_service_cmd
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
			/* data */
			unsigned char isLast;	//最后一条
			unsigned char zipType;	//数据是否压缩，0,非压缩，其他，压缩（压缩算法编号）
			unsigned char encryptType;//是否加密，0，明文，非0，加密算法,1:des,2,aes,3,md5....
			unsigned char ttl;		//生存周期，转发次数
		};
		unsigned int flags;
	};
};

#pragma pack()

typedef struct E15_domain_callback
{
	void (*ConsortState)(E15_service * server,const char * master ,const char * slave,int state);	//异步通知
	void (*AddMateResult)(E15_service * server,const char * name ,int err,const char * errmsg,const E15_id * rid,void * cbdata);
	void (*DelMateResult)(E15_service * server,const char * name ,int err,const char * errmsg,const E15_id * rid,void * cbdata);
	void (*AddConsortResult)(E15_service * server,const char * master ,const char * slave,int err,const char * errmsg,const E15_id * rid,void * cbdata);
	void (*DelConsortResult)(E15_service * server,const char * master ,const char * slave,int err,const char * errmsg,const E15_id * rid,void * cbdata);
	void (*MateList)(E15_service * server,E15_value ** v,const E15_id * rid,void * cbdata);
	void (*ConsortList)(E15_service * server,E15_value ** v,const E15_id * rid,void * cbdata);
}E15_domain_callback;

typedef struct E15_service_callback
{
	/*
	OnOpen return
	< 0 ;//不需要的连接
	= 0 ;//连接成功，不需要返回json数据
	> 0 ;//json数据已经更改，需要返回给远端
	*/
	int (*OnOpen)(E15_service * server,E15_service_info * info,E15_string ** json);
	int (*OnClose)(E15_service *server,E15_service_info * info);

	void (*OnRequest) (E15_service *server,E15_service_info * info,E15_service_cmd * cmd,E15_string ** data);
	void (*OnResponse)(E15_service *server,E15_service_info * info,E15_service_cmd * cmd,E15_string ** data);
	void (*OnNotify)  (E15_service *server,E15_service_info * info,E15_service_cmd * cmd,E15_string ** data);
	int (*OnLoginFailed)(E15_service * server,E15_service_info * info,int status,const char * errmsg);
	void (*OnRegister)(E15_service * server,E15_service_bus * self,E15_service_info * domain); //连接上了服务器
	void (*OnSelfCall)(E15_service *server,E15_service_info * info,E15_service_cmd * cmd,E15_string ** data);
	void (*OnTimer)(E15_service * itf,E15_service_info * info,E15_timer_callback * tcb,E15_service_cmd * cmd,E15_string ** json); //定时器触发
	void (*OnSelfCallObj)(E15_service *server,E15_service_info * info,E15_service_cmd * cmd,void * obj);
	void (*OnStart)(E15_service * server,E15_service_bus * self);
	//当作为Domain运行时，可收到连接上下线消息以及查询
	E15_domain_callback * domain_callback;
}E15_service_callback;

typedef struct E15_service_
{
    int (*Start)(E15_service * itf,E15_socket * sock,const char * inifile,E15_service_callback * cb);
	int (*Start2)(E15_service * itf,E15_socket * sock,E15_service_config * config,E15_service_callback * cb);

    void (*Stop)(E15_service * itf);
    void (*Close)(E15_service * itf,E15_id *id);

    //拷贝模式
    int (*Request)(E15_service * itf,E15_id * id,E15_service_cmd * cmd,const char * json,int len);
    int (*Notify)(E15_service * itf,E15_id * id,E15_service_cmd * cmd,const char * json,int len,int safe_flag);
    int (*Response)(E15_service * itf,E15_id * id,E15_service_cmd * cmd,const char * json,int len);

    //指针模式，上层不能再使用
    int (*RequestString)(E15_service * itf,E15_id * id,E15_service_cmd * cmd,E15_string ** json);
    int (*NotifyString)(E15_service * itf,E15_id * id,E15_service_cmd * cmd,E15_string ** json,int safe_flag);
    int (*ResponseString)(E15_service * itf,E15_id * id,E15_service_cmd * cmd,E15_string ** json);

    //作为Client 模式
    int (*Login)(E15_service * itf,E15_service_node * info,E15_service_userinfo * user_bind,const char * pwd,const char * json);
    void (*Logout)(E15_service * itf,E15_id *id);

    const E15_service_bus * (*SelfInfo)(E15_service * itf);
    void (*SelfCall)(E15_service * itf,E15_id * id,E15_service_cmd * cmd,const char * json,int len);
    void (*SetTimer)(E15_service * itf,E15_id * id,unsigned long repeatCount,unsigned long ms,E15_id * timerid,E15_service_cmd * cmd,const char * json,int json_len);
    void (*ResetTimer)(E15_service * itf,const E15_id * id,unsigned long ms);
    void (*ClearTimer)(E15_service * itf,const E15_id * timerid);
    void (*SelfCallString)(E15_service * itf,E15_id * id,E15_service_cmd * cmd,E15_string ** json);
    void (*SelfCallObj)(E15_service * itf,E15_id * id,E15_service_cmd * cmd,void * obj,void (*del)(void *));

	//
	int (*AddMate)(E15_service * itf,E15_value ** v,const E15_id * rid,void * cbdata);
	int (*DelMate)(E15_service * itf,E15_value ** v,const E15_id * rid,void * cbdata);

	int (*AddConsort)(E15_service * itf,E15_value ** v,const E15_id * rid,void * cbdata);
	int (*DelConsort)(E15_service * itf,E15_value ** v,const E15_id * rid,void * cbdata);

	int (*InfoMate)(E15_service * itf,E15_value ** v,const E15_id * rid,void * cbdata);
	int (*InfoConsort)(E15_service * itf,E15_value ** v,const E15_id * rid,void * cbdata);
}E15_service_;


#ifdef __cplusplus
}
#endif

#endif
