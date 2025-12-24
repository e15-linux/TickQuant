#ifndef _E15_c_ws_client_H
#define _E15_c_ws_client_H

#include "E15_c_object.h"
#include "E15_c_string.h"
#include "E15_c_socket.h"

#ifdef __cplusplus
extern "C" {
#endif

//E15_object_CreateP(E15_websocket_client,E15_socket *)
E15_object_oitf(E15_websocket_client)

typedef struct E15_websocket_client_ * E15_websocket_client;

typedef struct E15_websocket_info
{
	const char * addr;
	int port;
	int is_ssl;
	const char * url;//不包括协议和地址部分
	const char *domain_host; //
    const char * cookie;//需要设置的cookie
    E15_id user_id;
    void * user_obj;
}E15_websocket_info;

typedef struct E15_websocket_data
{
    int type; //0:data    1:ping      2:pong  
    const char * data_ptr;
    long data_len;
    E15_string * data;    
}E15_websocket_data;

typedef struct E15_websocket_callback
{
    int (*on_connect)(E15_websocket_client * itf,E15_websocket_info * info);
    int (*on_disconnect)(E15_websocket_client * itf,E15_websocket_info * info);
    int (*on_data)(E15_websocket_client * itf,E15_websocket_info * info,const E15_websocket_data * data); 
}E15_websocket_callback;

typedef struct E15_websocket_client_
{
	int (*Connect)(E15_websocket_client * ws,E15_websocket_callback * callback,E15_websocket_info * info);
	int (*ConnectUrl)(E15_websocket_client * ws,E15_websocket_callback * callback,const char * url); // url = "ws://addr:port/quering_string" ; "wss://addr:port/quering_string"
	//发送信息
    int (*Ping)(E15_websocket_client * ws,const char * data,long len);
    int (*Pong)(E15_websocket_client * ws,const char * data,long len);
	int (*Data)(E15_websocket_client * ws,const char * data,long len); //0:data    1:ping      2:pong  (二进制)
    int (*Text)(E15_websocket_client * ws,const char * data,long len); //0:data    1:ping      2:pong  (文本)
}E15_websocket_client_;

#ifdef __cplusplus
}
#endif

#endif
