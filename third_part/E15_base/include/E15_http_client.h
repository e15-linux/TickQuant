#ifndef __E15_http_client_H
#define __E15_http_client_H

#include "E15_object.h"
#include "E15_string.h"
#include "E15_value.h"
#include "E15_socket.h"

typedef union HttpResponsedFlag
{
	struct 
	{
		char is_gzip;
		char is_chunked;
		char is_finish; //如果是chunked，则需要注明是否最后一个分片
		char reserve;
	};
	int flags;
}HttpResponsedFlag;

class E15_cxx_object_API E15_HttpClient : public E15_Object
{
public:
    E15_HttpClient();
    virtual ~E15_HttpClient();

    void Init(E15_Socket * sockmgr);

    virtual void OnDisConnect();
    virtual void OnResponed(const char * url,int status,E15_Value *& header,E15_String *& data,E15_Id * session_id) ;
	virtual int OnChunked(const char * url,int status,E15_Value *& header,E15_String *& data,E15_Id * session_id); //分片返回的情况

    void SetReqId(E15_Id * id); //设置本次请求的session id
	void SetHost(const char * host); //设置头域中host的值

	int Connect(const char * addr, int port);
	int ConnectSSL(const char * addr, int port);
	int IsConnect();
	void Close();

	int Request(
		const char * method,/* GET/POST/DELETE....*/
		const char * url,
		const E15_Value * headers,
		const E15_String * data);

	void SetProxy(const char * addr,int port,const char * user,const char * pwd);
	void SetChunkedMode(int mode); //0 disable,1, enabled
};


#endif
