#ifndef __E15_http_embed_H
#define __E15_http_embed_H

#include "E15_http_server.h"
#include "E15_service.h"

class E15_Dispatch;

class E15_cxx_object_API E15_HttpEmbed
{
public:
    E15_HttpEmbed(){};
    virtual ~E15_HttpEmbed(){};

public:
    virtual void Start(E15_Socket * sock,const char * http_ini_file) = 0;
    virtual void Stop()  = 0;

    virtual void OnServiceStart(E15_Service * service,E15_ServiceBus * bus) = 0;
    virtual void OnDomain(E15_ServiceBus * bus,E15_ServiceInfo * domain_info)  = 0;
    virtual int OnOpen(E15_ServiceInfo * info,E15_String * data)  = 0;
    virtual int OnClose(E15_ServiceInfo * info)  = 0;

	virtual void OnResponse(E15_ServiceInfo * info,E15_ServiceCmd * cmd,E15_String *& data)  = 0;
	virtual void OnNotify(E15_ServiceInfo * info,E15_ServiceCmd * cmd,E15_String *& data)  = 0;

    virtual void SelfData(E15_ServiceCmd * cmd,E15_String *& data) = 0;
    virtual void SelfData(E15_ServiceCmd * cmd,E15_Value *& json_info) = 0;

    virtual void BindDispatch(E15_Dispatch * dp) = 0;
    virtual E15_HttpListenInfo * ListenInfo() = 0;
};

extern "C"
{
    E15_cxx_object_API E15_HttpEmbed * E15_HttpEmbed_Create();
}

#endif