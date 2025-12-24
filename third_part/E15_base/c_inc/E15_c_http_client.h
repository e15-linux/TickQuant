#ifndef _E15_c_http_client_H
#define _E15_c_http_client_H

#include "E15_c_object.h"

#include "E15_c_string.h"
#include "E15_c_value.h"
#include "E15_c_socket.h"

#ifdef __cplusplus
extern "C" {
#endif

//E15_object_CreateP(E15_http_client,E15_socket *)
E15_object_oitf(E15_http_client)

typedef struct E15_http_client_ * E15_http_client;

typedef struct E15_http_client_callback
{
	const char * url;
	int status;
//header 和 data是为了使用者不再进行拷贝而设定为 **指针，当使用者需要在E15_http_client_on_responed函数外使用时
// myheader = header;header = NULL;
// mydata = data;data = NULL;
// 此时，使用者需要自己释放myheader，mydata对象
	E15_value * header;
	E15_string * data;
	E15_id * session_id;//本次操作的标识
	union 
	{
		struct 
		{
			char is_gzip;
			char is_chunked;
			char is_finish; //如果是chunked，则需要注明是否最后一个分片
			char reserve;
		};
		int flags;
	};	
}E15_http_client_callback;


//header 和 data是为了使用者不再进行拷贝而设定为 **指针，当使用者需要在E15_http_client_on_responed函数外使用时
// myheader = *header;*header = NULL;
// mydata = data;data = NULL;
// 此时，使用者需要自己释放myheader，mydata对象
typedef void (*E15_http_client_responed)(E15_http_client * obj,E15_http_client_callback *cb);

typedef struct E15_http_client_
{
	void (*SetHost)(E15_http_client * itf,const char * host); //设置头域中host的值
	int (*Connect)(E15_http_client * itf,const char * addr, int port );
	int (*IsConnect)(E15_http_client * itf);
	void (*Close)(E15_http_client * itf);

	void (*SetReqId)(E15_http_client * itf,E15_id * id); //设置本次请求的session id
	int (*Request)(E15_http_client * itf,
		const char * method,/* GET/POST/DELETE....*/
		const char * url,
		const E15_value * headers,
		const E15_string * data,
		E15_http_client_responed f);

    void (*SetOnDisConnect)(E15_http_client * itf,void (*OnDisConnect)(E15_http_client * obj));

	int (*ConnectSSL)(E15_http_client * itf,const char * addr, int port);
	void (*SetProxy)(E15_http_client * itf,const char * addr,int port,const char * user,const char * pwd);
	void (*ChunkedCallback)(E15_http_client * itf,E15_http_client_responed f);//设置是否启用sse回调（）
}E15_http_client_;


#ifdef __cplusplus
}
#endif

#endif
