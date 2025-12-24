#ifndef __E15_c_udcp_H
#define __E15_c_udcp_H

#include "E15_c_object.h"

#include "E15_c_string.h"
#include "E15_c_socket.h"
#include "E15_c_timer.h"

#ifdef __cplusplus
extern "C" {
#endif

// E15_object_CreateP(E15_udcp,E15_udcp_callback * p);
E15_object_oitf(E15_udcp);

//可靠UDP
typedef struct E15_udcp_ * E15_udcp;

typedef struct E15_udcp_info
{
	E15_udcp * pair;
	E15_id * id; //连接的ID标示，在udcp内唯一

	const char * addr;//该id对应连接的对端地址
	int port;//该id对应连接的对端端口
	char	byte_order;
	unsigned char 	master; //系统提示该id对应连接是属于主动发起（master & 0x7f == 1),还是被动接受(master & 0x7f == 0)
					//master & 0x80 != 0时，OnDisConnect表示是用户主动发起的关闭

	int   	user_type;	//用户对该id对应连接的分类标志，用户使用
	E15_id  user_id;
	void * 	user_data;//用户对该id对应连接进行数据关联，在回调时可快速匹配相应数据

	void * pair_owner; //提高效率，只需要执行一次
}E15_udcp_info;

typedef struct E15_udcp_data
{
	E15_string * data;
	unsigned int delay;
	char 		safe_flag;
	int from_group;
}E15_udcp_data;

typedef struct E15_udcp_callback
{
	void (*OnConnectOk)(E15_udcp_info * cbdata); //连接成功，master_flag = 0表示是被动连接，其余为主动连接
	//返回值 < 0 ，不再重连，= 0,立即重连， > 0 指定的时间后重连
	int (*OnConnectFailed)(E15_udcp_info * cbdata);//连接失败，可为0
	int (*OnDisConnect)(E15_udcp_info * cbdata); //已经建立的连接断开

	void (*OnData)(E15_udcp_info * cbdata,E15_udcp_data * datainfo);//得到远端数据
	void (*OnPost)(E15_udcp_info * cbdata,E15_udcp_data * datainfo);//得到远端数据Post方式数据，可为0
	void (*OnSendQeueuStatus)(E15_udcp_info * cbdata,int flag);//flag == 0, free,others busy
	void (*OnSendError)(E15_udcp_info * cbdata,E15_udcp_data * datainfo);//发送数据失败，超时未完成,可为0
}E15_udcp_callback;

typedef struct E15_udcp_
{
	//指定连接参数种类，一共有4种,各自的队列和定时器有差异
/*
	schema =
	0  : 优质网络，对应低延迟，高吞吐，快速检测网络状态 （适应通信数据大的内网）
	1  : 优质网络，对应低延迟，低吞吐，快速检测网络状态 （适应于通信数据少的内网）,可以少消耗缓存
	2  : 低速不稳定网络，对应高延迟，低吞吐，低速检测网络状态 （移动网络)，该情况下，网络ip地址端口都可能发生变化，需要检测应对
*/
	void (*Init)(const E15_udcp * itf,E15_socket * sock,int schema);

	//clientonly，仅仅作为主动端，不接受连接请求
	int (*Start)(const E15_udcp * itf,int clientonly,const char * local_addr,int local_port,int *real_port_use);
	void (*Stop)(E15_udcp * itf);

	//可考虑在这里作数据绑定
	int (*Connect)(const E15_udcp * itf,const char * remote_addr,int remote_port,E15_id * udcp_id,E15_id * user_id,void * binddata);
	int (*DisConnect)(const E15_udcp * itf ,const E15_id * id);

	void (*Post)(const E15_udcp * itf,const  E15_id * id,const char * data,int len);
	int (*Send)(const E15_udcp * itf,const  E15_id * id,const char * data,int len,int safe_flag); //safe_flag，（在传输、投递给上层的各个环节是否可丢弃） ,非0不可丢弃，

	void (*PostString)(const E15_udcp * itf,const  E15_id * id,E15_string ** data); //data将被内部使用，外部不能再使用该data
	int (*SendString)(const E15_udcp * itf,const  E15_id * id,E15_string ** data,int safe_flag);//data将被内部使用，外部不能再使用该data,//safe_flag，（在传输、投递给上层的各个环节是否可丢弃）非0不可丢弃

	//更改连接的目的地址
	int (*ChangeDestAddr)(const E15_udcp * itf,E15_id * connect_id,const char * addr,int port);

	//for C++ interface
	//流控
	void (*PauseRecv)(const E15_udcp * itf,const  E15_id * id);
	void (*ResumeRecv)(const E15_udcp * itf,const  E15_id * id);
}E15_udcp_;

#ifdef __cplusplus
}
#endif

#endif
