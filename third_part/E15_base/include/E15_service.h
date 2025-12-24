#ifndef __E15_service_H
#define __E15_service_H

#include "E15_object.h"
#include "E15_string.h"

#include "E15_socket.h"
#include "E15_timer.h"

typedef struct E15_ServiceConfig
{
	const char * domain_ip;	//域服务器地址
	unsigned short domain_port;	//域服务器端口

	const char * node_name;		//节点名
	unsigned short local_port;	//指定端口， =0 随机分配

	const char * auth_plugin;	//鉴权插件
	const char * auth_ini;		//鉴权配置
}E15_ServiceConfig;

typedef struct E15_ServiceUserInfo
{
	E15_Id 				user_id;
	unsigned int	   	user_type;
	void 			* 	user_obj; //外部绑定
}E15_ServiceUserInfo;

typedef struct E15_ServiceGwInfo E15_ServiceGwInfo;

typedef struct E15_ServiceNode
{
	E15_Id id;
	const char * name;	
	const char * ip;     //把ip地址信息提交给上层做参考
	int          port;	
	const char * role;
	E15_ServiceGwInfo * gw;
}E15_ServiceNode;

//服务通信总线信息
typedef struct E15_ServiceBus
{
	E15_Id id;
	// union 
	// {
	// 	E15_Id id;
	// 	E15_Id bus_id;
	// 	E15_Id net_id;
	// };
	unsigned int N;
	const char * name;	
	const char * role;
	const char * group;
	int          port;

	const char * ip;     //把ip地址信息提交给上层做参考
	short	     balance;	
	
	char 		is_addr_change;
	char 		byte_order;
}E15_ServiceBus;


typedef struct E15_ServiceBaseInfo
{
	E15_Id  id;//编号,资源编号
	char 	is_master; 		//配对模式中是否主动连接方
	char    is_domain;		//是否与总线控制器连接
	char 	is_online;		//是否在线
	char    domain_client;	//作为Domain Server运行时 是否内部配置的节点
}E15_ServiceBaseInfo;

typedef struct E15_ServiceCmd E15_ServiceCmd;

typedef struct E15_ServiceGwInfo
{
	E15_Id 				gw_id;
	unsigned int	   	gw_type;
	void * gw_data;
	E15_Id * (*receiver)(E15_ServiceCmd * cmd);	
}E15_ServiceGwInfo;

typedef struct E15_ServiceInfo
{
	const E15_ServiceBus * bus;
	const E15_ServiceBaseInfo * base;
	E15_ServiceUserInfo		  * user;
	E15_ServiceGwInfo        * gw;
}E15_ServiceInfo;

#pragma pack(1)

typedef struct E15_ServiceCmd
{
	unsigned int version;
	E15_Id  receiver;
	E15_Id  sender;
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
	E15_ServiceCmd()
	{
		version = 0;
		cmd = 0;
		seq = 0;
		status = 0;
		flags = 0;
	};
}E15_ServiceCmd;

#pragma pack()

class E15_Value;
class E15_cxx_object_API E15_ServiceDomainCallback : public E15_Object
{
public:
	virtual void OnConsortState(const char * master ,const char * slave,int state){};
	virtual void OnAddMateResult(const E15_Id * req_id,void * cbdata,const char * name ,int err,const char * errmsg){};
	virtual void OnDelMateResult(const E15_Id * req_id,void * cbdata,const char * name ,int err,const char * errmsg){};
	virtual void OnAddConsortResult(const E15_Id * req_id,void * cbdata,const char * master ,const char * slave,int err,const char * errmsg){};
	virtual void OnDelConsortResult(const E15_Id * req_id,void * cbdata,const char * master ,const char * slave,int err,const char * errmsg){};
	virtual void OnMateList(const E15_Id * req_id,void * cbdata,E15_Value *& v){};
	virtual void OnConsortList(const E15_Id * req_id,void * cbdata,E15_Value *& v){};
};

class E15_cxx_object_API E15_Service : public E15_Object
{
public:
    E15_Service();
    virtual ~E15_Service();

    int Start(E15_Socket * sock,const char * inifile,E15_ServiceDomainCallback * cb = 0);
	int Start(E15_Socket * sock,E15_ServiceConfig * config,E15_ServiceDomainCallback * = 0);
    void Stop();

    void Close(const E15_Id *id);

    //id.l ==0 ,表示广播， id.h & 0x1 ,广播给客户端，id.h & 0x2 广播给server
    int Request(const E15_Id * id,E15_ServiceCmd * cmd,const E15_String * json);
    int Notify(const E15_Id * id,E15_ServiceCmd * cmd,const E15_String * json,int safe_flag = 0);
    void Response(const E15_Id * id,E15_ServiceCmd * cmd,const E15_String * json);

    int Request(const E15_Id * id,E15_ServiceCmd * cmd,const char * data,int len);
    int Notify(const E15_Id * id,E15_ServiceCmd * cmd,const char * data,int len,int safe_flag = 0);
    void Response(const E15_Id * id,E15_ServiceCmd * cmd,const char * data,int len);

    int Request(const E15_Id * id,E15_ServiceCmd * cmd,const E15_Value * json);
    int Notify(const E15_Id * id,E15_ServiceCmd * cmd,const E15_Value * json,int safe_flag = 0);
    void Response(const E15_Id * id,E15_ServiceCmd * cmd,const E15_Value * json);

    const E15_ServiceBus * SelfInfo();

    //作为客户端直接连接服务器
    int Login(E15_ServiceNode * info,E15_ServiceUserInfo * user_bind,const char * pwd,const char * json = 0);
    void Logout(const E15_Id *userid);

    void SelfCall(const E15_Id * id,E15_ServiceCmd * cmd,const char * data,int len);
    void SelfCall(const E15_Id * id,E15_ServiceCmd * cmd,E15_Object * obj,int del = 0);

    void SetTimer(const E15_Id * id,unsigned long repeatCount,unsigned long ms,E15_Id * timerid,E15_ServiceCmd * cmd,const char * data,int len);
    void SetTimer(const E15_Id * id,unsigned long repeatCount,unsigned long ms,E15_Id * timerid,E15_ServiceCmd * cmd,const E15_String * json);
    void ResetTimer(const E15_Id * timerid,unsigned long ms);
    void ClearTimer(const E15_Id * timerid);

	int AddMate(E15_Value *& v,const E15_Id * req_id,void * cbdata = 0);
	int DelMate(E15_Value *& v,const E15_Id * req_id,void * cbdata = 0);

	int AddConsort(E15_Value *& v,const E15_Id * req_id,void * cbdata = 0);
	int DelConsort(E15_Value *& v,const E15_Id * req_id,void * cbdata = 0);

	int InfoMate(E15_Value *& v,const E15_Id * req_id,void * cbdata = 0);
	int InfoConsort(E15_Value *& v,const E15_Id * req_id,void * cbdata = 0);

public:
	/*
	OnOpen return
	< 0 ;//不需要的连接
	= 0 ;//连接成功，不需要返回json数据
	> 0 ;//json数据已经更改，需要返回给远端
	*/

	virtual int OnOpen(E15_ServiceInfo * info,E15_String *& json) = 0;
	virtual int OnClose(E15_ServiceInfo * info) = 0;
	virtual void OnRequest(E15_ServiceInfo * info,E15_ServiceCmd * cmd,E15_String *& data) = 0;
	virtual void OnResponse(E15_ServiceInfo * info,E15_ServiceCmd * cmd,E15_String *& data) = 0;

	virtual void OnNotify(E15_ServiceInfo * info,E15_ServiceCmd * cmd,E15_String *& data);

	virtual int OnLoginFailed(E15_ServiceInfo * info,int status,const char * errmsg);
	virtual void OnRegister(E15_ServiceBus * self_info,E15_ServiceInfo * domain_info);

	virtual void OnSelfCall(E15_ServiceInfo * info,E15_ServiceCmd * cmd,E15_Object *  obj);
	virtual void OnTimer(E15_ServiceInfo * info,E15_TimerInfo*ti,E15_ServiceCmd * cmd,E15_String *& data);
	virtual void OnStart(E15_ServiceBus * self_info);

public:
	E15_ServiceDomainCallback * domain_cb;
};


#endif
