#ifndef __E15_ws_client_H
#define __E15_ws_client_H

#include "E15_object.h"
#include "E15_string.h"
#include "E15_socket.h"

typedef struct E15_WebsocketInfo
{
	const char * addr;
	int port;
	int is_ssl;
	const char * url;//不包括协议和地址部分
	const char *domain_host; //
    const char * cookie;//需要设置的cookie
    E15_Id user_id;
    void * user_obj;
}E15_WebsocketInfo;

typedef struct E15_WebsocketData
{
    int type; //0:data    1:ping      2:pong  
    const char * data_ptr;
    long data_len;
}E15_WebsocketData;

class E15_WebSocketClient;

class E15_cxx_object_API E15_WebsocketCallback : public E15_Object
{
public:
    virtual int on_connect(E15_WebSocketClient * itf,E15_WebsocketInfo * ) = 0;
    virtual int on_disconnect(E15_WebSocketClient * itf,E15_WebsocketInfo * ) = 0;
    virtual int on_data(E15_WebSocketClient * itf,E15_WebsocketInfo * ,E15_WebsocketData * data) = 0;
};


class E15_WS_Data;

class E15_cxx_object_API E15_WebSocketClient : public E15_Object
{
public:
    E15_WebSocketClient();
    virtual ~E15_WebSocketClient();
public:
    int Init(E15_Socket * sock);
	int Connect(E15_WebsocketCallback * callback,E15_WebsocketInfo * info);
	int ConnectUrl(E15_WebsocketCallback * callback,const char * url); // url = "ws://addr:port/quering_string" ; "wss://addr:port/quering_string"
	//发送信息
    int Ping(const char * data,long len);
    int Pong(const char * data,long len);
	int Data(const char * data,long len); //0:data    1:ping      2:pong  
    int Text(const char * data,long len); //0:data    1:ping      2:pong  
private:
    E15_WS_Data * data;    
};


#endif