if E15_net_ffi_defined  then
	return
end

E15_net_ffi_defined = true;

ffi = require "ffi"
net_tools = ffi.load("E15_ffi_net")

ffi.cdef[[

//------------ smtp ---------------------
typedef struct E15_smtp_client E15_smtp_client;

typedef struct E15_smtp_client_api
{
	int (*Connect)(E15_smtp_client * itf,const char * addr,int port,const char * user,const char * pwd,int is_ssl);
    void (*Close)(E15_smtp_client * itf);

    void (*SetSender)(E15_smtp_client * itf,const char * sender);
    void (*SetSubject)(E15_smtp_client * itf,const char * subject);
    void (*AddReceiver)(E15_smtp_client * itf,const char * receiver,int bcc); //bcc:0 receiver,1,cc,2,bcc
    void (*AppendBody)(E15_smtp_client * itf,const char * body_fmt,...);
    void (*AddAttachement)(E15_smtp_client * itf,const char * file_name);
    //一般比较小的内容需要作为附件发送，可以减少操作过程。
    void (*AddAttachementMem)(E15_smtp_client * itf,const char * file_name,const char * content,long file_size);//内存内容作为文件附件发送
    void (*AddAttachementString)(E15_smtp_client * itf,const char * file_name,E15_string * s);//内存内容作为文件附件发送

	int (*Send)(E15_smtp_client * itf);
}E15_smtp_client_api;

struct E15_smtp_client
{
    E15_smtp_client_api * api;
};
//-----------------------------  http ----------------------------------------

typedef struct E15_http_client  E15_http_client;

typedef struct E15_http_client_api
{
    int (*Get)(E15_http_client * itf,const char * url,const E15_value * headers,const E15_string * data); 
    int (*Post)(E15_http_client * itf,const char * url,const E15_value * headers,const E15_string * data);
    int (*SetMsg)(E15_http_client * itf,int msg_flag,int msg_type,int msg_ext);
}E15_http_client_api;

struct E15_http_client
{
    E15_http_client_api * api;
};


typedef struct E15_http_response
{
	int status;
	E15_value * header;
	E15_string * data;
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
}E15_http_response;

//--------------------------------------------------------
E15_http_client * CreateHttpClient(E15_script_glue * lua);
E15_smtp_client * CreateSMTPClient(E15_script_glue * lua);

void DeleteHttpClient(E15_http_client *);
void DeleteSMTPClient(E15_smtp_client *);

]]

t_http_response_ptr = ffi.typeof("E15_http_response*");
