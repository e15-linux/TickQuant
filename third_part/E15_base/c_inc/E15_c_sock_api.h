#ifndef __E15_c_sock_api_H
#define __E15_c_sock_api_H

#include "E15_c_string.h"
#include "E15_c_sockaddr.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct E15_socket_api_ E15_socket_api_;
E15_c_object_API extern const E15_socket_api_ *  E15_sock_api;

struct E15_socket_api_
{
	void (*Init)();
	int (*Error)();
	void (*SetError)(int err);

	int (*OpenUdp)(const char * addr,int port ,int bindflag);
	int (*OpenTcp)(const char * addr,int port ,int bindflag);
	int (*Connect)(const char * addr,int port);

	int (*OpenUdp2)(E15_sockaddr * addr,int bindflag);
	int (*OpenTcp2)(E15_sockaddr * addr,int bindflag);
	int (*Connect2)(E15_sockaddr * addr,int sock);

	int (*Listen)(int sock,int backlog);
	int (*Accept)(int sock,E15_sockaddr * addr);

	void (*Close)(int sock);

	int (*Wait)(int sock,int timeout_ms,int read_write_flag);

	int (*Write)(int sock,const char * data,int len);
	int (*Send)(int sock,E15_sockaddr * recvaddr,const char * data,int len);

	int (*Read)(int sock,char  * buffer,int len);
	int (*RecvFrom)(int sock,E15_string * buffer,E15_sockaddr * addr);

	void (*Reuse)(int sock,int flag);
	void (*BroadCast)(int sock,int flag);
	void (*NoDelay)(int sock,int flag);
	void (*AllError)(int sock,int flag);
	void (*Block)(int sock,int flag);

	int (*GetRoutingInf)(E15_sockaddr * remote,E15_sockaddr * local);

	int (*GetLocalAddr)(int sock,E15_sockaddr * addr);
	int (*GetRemoteAddr)(int sock,E15_sockaddr * addr);
	int (*OpenTcp3)(struct addrinfo * info,int bindflag);
	void (*KeepAlive)(int sock,int flag);
	void (*DontFrag)(int sock,int flag);
	void *(*New_SSL_Ctx)(const char *pem,const char * domain,int server);
	void (*Del_SSL_Ctx)(void * ssl_ctx);
	//int (*callback)(int sock,int status,void * params) //status:0 连接前，1连接成功，-1:连接失败
	int (*AsynConnect)(const char * addr,int port,int (*callback)(int sock,int status,void * params),void *params );
	int (*CheckAsynConnect)(int sockfd);
};

#ifdef __cplusplus
 };
#endif

#endif
