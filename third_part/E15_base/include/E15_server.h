#ifndef __E15_server_H
#define __E15_server_H

#include "E15_object.h"
#include "E15_string.h"

#include "E15_socket.h"
#include "E15_timer.h"

typedef struct E15_ServerConfig
{
	const char * domain_ip;	//域服务器地址
	unsigned short domain_port;	//域服务器端口

	const char * node_name;		//节点名
	unsigned short local_port;	//指定端口， =0 随机分配

	const char * auth_plugin;	//鉴权插件
	const char * auth_ini;		//鉴权配置
}E15_ServerConfig;

typedef struct E15_ServerInfo
{
	E15_Id id;

	unsigned int N;
	const char * name;
	const char * role;

	char 		is_addr_change;
	const char * ip;     //把ip地址信息提交给上层做参考
	int          port;

	E15_Id 				user_id;
	unsigned int	   	user_type;
	void 			* 	user_obj; //外部绑定
	char byte_order;
}E15_ServerInfo;

typedef struct E15_ServerNode
{
	unsigned int N;
	const char * name;
	const char * role;
	const char * group;
	int port ;	
}E15_ServerNode;

#pragma pack(1)

typedef struct E15_ServerRoute
{
	unsigned short index; //路径编号
	E15_Id   * net_list;
}E15_ServerRoute;

typedef struct E15_ServerCmd
{
	unsigned char type;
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
	E15_ServerCmd()
	{
		type = 0;
		version = 0;
		cmd = 0;
		seq = 0;
		status = 0;
		flags = 0;
	};
}E15_ServerCmd;

#pragma pack()

class E15_Value;

class E15_cxx_object_API E15_Server : public E15_Object
{
public:
    E15_Server();
    virtual ~E15_Server();

    int Start(E15_Socket * sock,const char * inifile);
    void Stop();

    void Close(E15_Id *id);

    //id.l ==0 ,表示广播， id.h & 0x1 ,广播给客户端，id.h & 0x2 广播给server
    int Request(E15_Id * id,E15_ServerRoute * rt,E15_ServerCmd * cmd,const E15_String * json);
    int Notify(E15_Id * id,E15_ServerRoute * rt,E15_ServerCmd * cmd,const E15_String * json,int safe_flag = 0);
    void Response(E15_Id * id,E15_ServerRoute * rt,E15_ServerCmd * cmd,const E15_String * json);

    int Request(E15_Id * id,E15_ServerRoute * rt,E15_ServerCmd * cmd,const char * data,int len);
    int Notify(E15_Id * id,E15_ServerRoute * rt,E15_ServerCmd * cmd,const char * data,int len,int safe_flag = 0);
    void Response(E15_Id * id,E15_ServerRoute * rt,E15_ServerCmd * cmd,const char * data,int len);

    int Request(E15_Id * id,E15_ServerRoute * rt,E15_ServerCmd * cmd,const E15_Value * json);
    int Notify(E15_Id * id,E15_ServerRoute * rt,E15_ServerCmd * cmd,const E15_Value * json,int safe_flag = 0);
    void Response(E15_Id * id,E15_ServerRoute * rt,E15_ServerCmd * cmd,const E15_Value * json);

    const E15_ServerNode * SelfInfo();

    //作为客户端直接连接服务器
    int Login(E15_ServerInfo * info,const char * pwd,const char * json = 0);
    void Logout(E15_Id *userid);

    void SelfCall(E15_Id * id,E15_ServerCmd * cmd,const char * data,int len);
    void SelfCall(E15_Id * id,E15_ServerCmd * cmd,E15_Object * obj,int del = 0);

    void SetTimer(E15_Id * id,unsigned long repeatCount,unsigned long ms,E15_Id * timerid,E15_ServerCmd * cmd,const char * data,int len);
    void SetTimer(E15_Id * id,unsigned long repeatCount,unsigned long ms,E15_Id * timerid,E15_ServerCmd * cmd,const E15_String * json);
    void ResetTimer(E15_Id * timerid,unsigned long ms);
    void ClearTimer(E15_Id * timerid);

public:
	/*
	OnOpen return
	< 0 ;//不需要的连接
	= 0 ;//连接成功，不需要返回json数据
	> 0 ;//json数据已经更改，需要返回给远端
	*/

	virtual int OnOpen(E15_ServerInfo * info,E15_String *& json) = 0;
	virtual int OnClose(E15_ServerInfo * info) = 0;
	virtual void OnRequest(E15_ServerInfo * info,E15_ServerRoute * rt,E15_ServerCmd * cmd,E15_String *& data) = 0;
	virtual void OnResponse(E15_ServerInfo * info,E15_ServerRoute * rt,E15_ServerCmd * cmd,E15_String *& data) = 0;

	virtual void OnNotify(E15_ServerInfo * info,E15_ServerRoute * rt,E15_ServerCmd * cmd,E15_String *& data);

	virtual int OnLoginFailed(E15_ServerInfo * info,int status,const char * errmsg);
	virtual void OnRegister(E15_ServerNode * self_info);

	virtual void OnSelfCall(E15_ServerInfo * info,E15_ServerCmd * cmd,E15_Object *  obj);
	virtual void OnTimer(E15_ServerInfo * info,E15_TimerInfo*ti,E15_ServerCmd * cmd,E15_String *& data);
	virtual void OnStart(E15_ServerNode * self_info);

public:
	int Start(E15_Socket * sock,E15_ServerConfig * config);
};


#endif
