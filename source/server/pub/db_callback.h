#ifndef __DB_Callback_H
#define __DB_Callback_H

#include "E15_db_module_api.h"
#include "E15_service.h"
#include "E15_value.h"
#include "E15_queue.h"
#include "E15_zip.h"

class E15_HttpEmbed;

class DBCallbackHelper : public E15_DB_Callback
{
public:
	virtual void OnSessionBegin(void * cbdata,E15_Id * session_id,const E15_Value * field);
	virtual void OnSessionEnd(void * cbdata,E15_Id * session_id);
	virtual int OnData(void * cbdata,const E15_Value * outparams,const E15_Value * field,E15_Value *& json,int bLast);
	virtual int OnError(void * cbdata,const E15_Value * info);
	virtual void OnStaticInfo(void * cbdata,const char * name,const E15_Value * json,int is_timer_report);
	virtual void ReleaseData(void * cbdata);
public:
	DBCallbackHelper();
	virtual ~DBCallbackHelper();

	E15_Service * server;
	E15_Zip   zip;
	E15_String zip_buffer;
};

class E15_DB_Item;

class DBCallbackResponse : public E15_QueueItem
{
public:
	E15_Id req_user;
	E15_ServiceCmd cmd;
	const char *ins_id;

	//数据缓存
	E15_String s;
	E15_Value json_input;

	E15_HttpEmbed * http;

public:
	DBCallbackResponse();
	~DBCallbackResponse();

	virtual void Reset();
};

#endif
