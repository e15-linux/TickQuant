#ifndef __E15_client_H
#define __E15_client_H

#include "E15_object.h"
#include "E15_socket.h"
#include "E15_timer.h"

/*
	微服务对象接口：已弃用，请使用E15_Service代替
	E15_Client 作为服务节点的客户端角色，主动向服务结点发起连接并收发消息
*/

typedef struct E15_ClientInfo
{
	E15_Id        id;//登录请求后，返回对应的节点ID，可作为后续接口的标识
	const char * name;	//登录用户名
	const char * pwd;	//登录密码

	//以下数据，用于回调接口的参数携带，便于程序高效关联数据
	const char * role;		//登录角色（本地使用，与连接无关，）
	E15_Id        user_id;	//本连接的请求者标识符
	void        * user_obj; //用户绑定的对象
	E15_ClientInfo()
	{
		name = "";
		pwd = "";
		role = "";
		user_obj = 0;
	}
}E15_ClientInfo;

#pragma pack(1)

//通信的消息头

typedef struct E15_ClientMsg
{
/*  type
//中文Bit7       |    bit6            |  bit5	       |  bit4	bit3	bit2	bit1	bit0 |
//响应的标志     |   异步通知标志     | 系统接口标志    |   当bit5=1时：系统接口编号 0x1f     |
0: 请求          |   0：普通请求      | 0:业务接口      |   当bit5=0时：用户接口类型          |
1：响应"	         |   1：异步事件      | 1:系统接口      |
*/
	unsigned char type;//用户可以使用BIT5=0,时通过bit0～4获得5个bit的分类
	unsigned int version;//接口版本号
	E15_Id  receiver; //消息接收者id,用于关联内部对象或者session
	E15_Id  sender;	  //发送者ID，用于关联内部对象或者session
	unsigned int cmd;	//消息号，含义内部协商
	unsigned int seq;	//消息序号，含义内部协商
	int status;			//消息状态，含义内部协商
	union
	{
		struct
		{
			/* data */
			unsigned char isLast;	//最后一条
			unsigned char zipType;	//数据是否压缩，0,非压缩，其他，压缩（压缩算法编号），1：zip，2：zstd
			unsigned char encryptType;//是否加密，0，明文，非0，加密算法,1:des,2,aes,3,md5....
			unsigned char ttl;		//生存周期，转发次数
		};
		unsigned int flags;
	};
	E15_ClientMsg()
	{
		type = 0;
		version = 0;
		cmd = 0;
		seq = 0;
		status = 0;
		flags = 0;
	};	
}E15_ClientMsg;
#pragma pack()


class E15_cxx_object_API E15_Client : public E15_Object
{
public:
    E15_Client();
    virtual ~E15_Client();

	//启动，为了应用程序可以共享统一的网络对象，需要传入socket对象
    void Start(E15_Socket * sock);
    void Stop();//主动停止
	//发起连接，json为连接成功后对方立即收到的数据，addr：port=服务器地址
    int Login(E15_ClientInfo * info,const char * json,const char * addr,int port);
    void Logout(E15_Id *userid);

    int Request(E15_Id * id,E15_ClientMsg * cmd,const char * json,int json_len);
    int Notify(E15_Id * id,E15_ClientMsg * cmd,const char * json,int json_len,int safe_flag = 0);
    void Response(E15_Id * id,E15_ClientMsg * cmd,const char * json,int json_len);

    void SelfCall(E15_Id * id,E15_ClientMsg * cmd,const char * json,int json_len);
    void SetTimer(E15_Id * id,unsigned long repeatCount,unsigned long ms,E15_Id * timerid,E15_ClientMsg * cmd,const char * json,int json_len);
    void ClearTimer(E15_Id * timerid);
    void ResetTimer(E15_Id * timerid,long ms);
    void SelfCall(E15_Id * id,E15_ClientMsg * cmd,E15_Object * obj,int del = 0);
public:
	virtual void OnLoginOk(E15_ClientInfo * user,E15_String *& json) = 0;
	virtual void OnRequest(E15_ClientInfo * user,E15_ClientMsg * cmd,E15_String *& json) = 0;
	virtual void OnResponse(E15_ClientInfo * user,E15_ClientMsg * cmd,E15_String *& json) = 0;

	virtual void OnNotify(E15_ClientInfo * user,E15_ClientMsg * cmd,E15_String *& json);
	virtual int OnLoginFailed(E15_ClientInfo * user,int status,const char * errmsg);
	virtual int OnLogout(E15_ClientInfo * user);

	virtual void OnTimer(E15_ClientInfo * user,E15_TimerInfo * ti,E15_ClientMsg * cmd,E15_String *& json);
	virtual void OnSelfCall(E15_ClientInfo * user,E15_ClientMsg * cmd,E15_Object * obj);
};


#endif
