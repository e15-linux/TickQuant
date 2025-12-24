#ifndef _E15_c_smtp_client_H
#define _E15_c_smtp_client_H

#include <stdarg.h>

#include "E15_c_object.h"

#include "E15_c_string.h"
#include "E15_c_value.h"
#include "E15_c_socket.h"

#ifdef __cplusplus
extern "C" {
#endif

E15_object_oitf(E15_smtp_client)

typedef struct E15_smtp_client_ * E15_smtp_client;

typedef void (*smtp_Status_callback)(E15_smtp_client * obj,void * callback_obj,const char * state_name,const char * msg);

typedef struct E15_smtp_client_
{
	void (*BindSocket)(E15_smtp_client * itf,E15_socket * sock);
	void (*Init)(E15_smtp_client * itf,smtp_Status_callback callback,void * callback_obj);
	int (*Open)(E15_smtp_client * itf,const char * user,const char * pwd,const char * addr, int port,int is_ssl );
	void (*Close)(E15_smtp_client * itf);
	int (*Send)(E15_smtp_client * itf);

	void (*SetSender)(E15_smtp_client * itf,const char * sender);
	void (*SetSubject)(E15_smtp_client * itf,const char * subject);
	void (*AddReceiver)(E15_smtp_client * itf,const char * receiver,int bcc); //bcc:0 receiver,1,cc,2,bcc
	void (*AppendBody)(E15_smtp_client * itf,const char * body_fmt,...);
	void (*AppendBodyVag)(E15_smtp_client * itf,const char * body_fmt,va_list ap);
	void (*AddAttachement)(E15_smtp_client * itf,const char * file_name);
	//一般比较小的内容需要作为附件发送，可以减少操作过程。
	void (*AddAttachementMem)(E15_smtp_client * itf,const char * file_name,const char * content,long file_size);//内存内容作为文件附件发送
	void (*SetProxy)(E15_smtp_client * itf,const char * addr,int port,const char * user,const char * pwd);
}E15_smtp_client_;

#ifdef __cplusplus
}
#endif

#endif
