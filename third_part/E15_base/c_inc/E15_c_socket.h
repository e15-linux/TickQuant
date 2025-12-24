#ifndef __E15_c_socket2_H
#define __E15_c_socket2_H

#include <stdarg.h>

#include "E15_c_object.h"

#include "E15_c_sockaddr.h"
#include "E15_c_string.h"

#ifdef __cplusplus
extern "C" {
#endif

//{ UDP 处理部分
//无创建参数
E15_object_oitf(E15_socket);
typedef struct E15_socket_ * E15_socket;

typedef enum E15_socket_type
{
	E15_socket_unknown = 0,
	E15_socket_tcp_client,
	E15_socket_tcp_server,
	E15_socket_udp,
}E15_socket_type;

typedef struct E15_socket_identify
{
	E15_id			id;
	int				fd;
	int 			local_port;
}E15_socket_identify;

typedef struct E15_socket_baseinfo
{
	E15_socket_type type;
	E15_socket_identify *identify;
	union 
	{
		struct
		{
			union
			{
				char initiator;//主动发起连接
				char master;
			};
			char user_close;
			char disable_callback;
			char reserved;
		};	
		int flag_data;
	}flags;
	long long bytes_total;  //发送字节数(含队列待发送)
	long long bytes_send;	//已发送字节数(通过网络已提交)
	long long bytes_recv;	//已接收字节数
	long long send_wait;	//发送排队大小
	int err_code;			//发生错误时的 error id
}E15_socket_baseinfo;

typedef struct E15_socket_info E15_socket_info;

typedef struct E15_socket_userdata
{
	E15_id 		 user_id;
	void 		 *user_obj;
	void (*del_userobj)(void *);
	void (*copy_info)(void *obj,E15_socket_info * );
}E15_socket_userdata;

struct E15_socket_info
{
	union 
	{
		struct
		{
			E15_id			id;
			int				fd;
			union
			{
				int 		local_port;
				int 		port;
			};
		};
		E15_socket_identify identify;
	};
	E15_sockaddr * remote;
	E15_sockaddr * local;

	const E15_socket_baseinfo *base;
	union 
	{
		E15_socket_userdata user;
		struct 
		{
			E15_id 		 user_id;
			void 		 *user_obj;
			void (*del_userobj)(void *);
			void (*copy_info)(void *obj,E15_socket_info * );		
		};
	};
};

typedef struct E15_socket_callback
{
	int (*OnDataOk)(E15_socket *obj,E15_socket_info * info,E15_string ** data);
	void (*OnConnectOk)(E15_socket *obj,E15_socket_info * info,int type);
	//注意：对于某些严重错误（如：地址错误，bind本地地址错误等情况，系统不再重连）
	int (*OnConnectFaild)(E15_socket *obj,E15_socket_info * info,int err) ; //返回值< 0 不再重连，== 0 立即重连， > 0, 过指定的时间 ms重连
	//主动连接或者被动连接,type = 1,可重连,0被动连接，不可重连
	int (*OnDisConnect)(E15_socket *obj,E15_socket_info * info,int type); //返回值< 0 不再重连，== 0 立即重连， > 0, 过指定的时间 ms重连
	//发送队列中的数据已经完成，没有待发送数据了
	void (*OnSendQueueEmpty)(E15_socket *obj,E15_socket_info * info);

	void (*OnSendQueueFull)(E15_socket *obj,E15_socket_info * info,int flag); //发送队列满，提示上层，停止发送
}E15_socket_callback;

typedef struct E15_listen_callback
{
	//当有客户端连接时
	void (*OnListenResult)(E15_socket *obj,E15_socket_info * info,int success);
	E15_socket_callback * (*OnAccept)(E15_socket *obj,E15_socket_info * server,E15_socket_info * client);//返回NULL表示不接受该连接，否则为该新连接的处理函数
	//当某个连接被关闭时
	int (*OnChildClose)(E15_socket *obj,E15_socket_info * info,E15_socket_info * client) ;
}E15_listen_callback;

typedef struct E15_socket_
{
	//打开一个 udp 端口，类型根据info->type来确定
	void (*Start)(E15_socket * obj);
	void (*Stop)(E15_socket * obj);

	int (*Open)(E15_socket * obj,E15_socket_info *info,E15_socket_callback * callback);
	int (*Listen)(E15_socket * obj,E15_socket_info *info,E15_listen_callback * callback);
	int (*Connect)(E15_socket * obj,E15_socket_info *info,E15_socket_callback *callback);
	void (*Close)(E15_socket * obj,E15_id * id,int no_disconnect_callback);

	//格式化发送数据用的函数，返回值 <= 0 失败,>0 成功
	int (*Printf)(E15_socket * obj,E15_id * id,const char * fmt,...);
	int (*vPrintf)(E15_socket * obj,E15_id * id,const char * fmt,va_list ap);

	//发送数据用的函数，返回值 <= 0 失败,>0 成功
	int (*SendData)(E15_socket * obj,E15_id * id,const char * data,int len);
	int (*SendString)(E15_socket * obj,E15_id * id,E15_string **data);

	int (*ConnectSSL)(E15_socket * obj,E15_socket_info *info,E15_socket_callback *callback,const char * domain);
	int (*ListenSSL)(E15_socket * obj,E15_socket_info *info,E15_listen_callback * callback,void * ssl_ctx);

	void (*SendQueueInfo)(E15_socket * obj);
}E15_socket_;

#ifdef __cplusplus
 }
#endif

#endif
