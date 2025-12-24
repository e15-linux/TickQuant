#ifndef __E15_c_sockaddr_H
#define __E15_c_sockaddr_H

#ifdef __cplusplus
extern "C" {
#endif

#include "E15_c_object.h"

//无创建参数
E15_object_oitf(E15_sockaddr);

typedef struct E15_sockaddr_ * E15_sockaddr;

struct sockaddr;


typedef struct E15_ProxyInfo
{
	E15_sockaddr * addr; //代理地址
	const char * user;
	const char * pwd;
}E15_ProxyInfo;

typedef struct E15_sockaddr_
{
	//这个判断存在问题，对于ipv4和ipv6格式如何判断还需要研究
	int (*EqualIp)(const E15_sockaddr * obj,const char * ip);
	void (*Exchange)( E15_sockaddr * a,E15_sockaddr * b);//交换两个对象内容//为了减少一些拷贝而设置该函数

	//地址可以是ipv4,ipv6,unix sock,也可以是域名
	int (*Init)(E15_sockaddr * obj,const char * addr,int port ); //port default 0
	int (*Init2)(E15_sockaddr * obj,struct sockaddr * addr,int addrlen);
	void (*ReInit)(E15_sockaddr * obj);

	const char * (*ip)(const E15_sockaddr * obj);
	int (*port)(const E15_sockaddr * obj);

	struct addrinfo * (*Info)(const E15_sockaddr * obj);
	unsigned long (*sin_addr)(const E15_sockaddr * obj,int host_flag);
	int (*sin_port)(const E15_sockaddr * obj,int host_flag);

	struct addrinfo * (*ipv4)(const E15_sockaddr * obj); //是否支持ipv6
	struct addrinfo * (*ipv6)(const E15_sockaddr * obj); //是否支持ipv4

	void (*DefaultIPv4)(const E15_sockaddr * itf ); //当有多地址协议时，设置默认的Info输出类型,0 ipv4,1,ipv6
	void (*DefaultIPv6)(const E15_sockaddr * itf );
	void (*ChangePort)(const E15_sockaddr * itf,int port );

	void (*SetProxy)(const E15_sockaddr * itf,const char * addr,int port,const char * user,const char * pwd);
	void (*ClearProxy)(const E15_sockaddr * itf);
	const E15_ProxyInfo * (*GetProxy)(const E15_sockaddr * itf) ;
}E15_sockaddr_;

#ifdef __cplusplus
 }
#endif

#endif
