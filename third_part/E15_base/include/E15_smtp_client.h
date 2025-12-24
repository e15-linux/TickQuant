#ifndef __E15_smtp_client_H
#define __E15_smtp_client_H

#include "E15_object.h"
#include "E15_string.h"
#include "E15_socket.h"

class E15_SMTP_Client;

class E15_SMTP_ClientCallback
{
public:
    virtual void OnStatusReport(E15_SMTP_Client * smtp,const char * state_name,const char * msg) = 0;
};

class E15_cxx_object_API E15_SMTP_Client 
{
public:
    E15_SMTP_Client();
    virtual ~E15_SMTP_Client();

	void Init(E15_Socket * sock, E15_SMTP_ClientCallback * callback);
	int Open(const char * user,const char * pwd,const char * addr, int port,int is_ssl );
	void Close();
	int Send(); //调用前，后续所有需要调用的动作都已经完成
    //-------------------------------------------------------
	void SetSender(const char * sender);
	void SetSubject(const char * subject);
	void AddReceiver(const char * receiver,int bcc); //bcc:0 receiver,1,cc,2,bcc
	void AppendBody(const char * body_fmt,...);
	void AppendBodyVag(const char * body_fmt,va_list ap);
	void AddAttachement(const char * file_name);
	//一般比较小的内容需要作为附件发送，可以减少操作过程。
	void AddAttachement(const char * file_name,const char * content,long file_size);//内存内容作为文件附件发送
    void AddAttachement(const char * file_name,const E15_String * data);
	void SetProxy(const char * addr,int port,const char * user,const char * pwd);
private:
    class E15_SMTP_ClientData * data;
};

#endif
