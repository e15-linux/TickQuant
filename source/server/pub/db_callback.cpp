#include "E15_debug.h"
#include "instrument_mgr.h"
#include "db_callback.h"

#include "E15_http_embed.h"

extern unsigned int g_dia_day;

DBCallbackResponse::DBCallbackResponse()
{
	http = 0;
	cmd.zipType = 2;
}

DBCallbackResponse::~DBCallbackResponse()
{

}

void DBCallbackResponse::Reset()
{
	http = 0;
}

void DBCallbackHelper::OnSessionBegin(void * cbdata,E15_Id * session_id,const E15_Value * field)
{

}

void DBCallbackHelper::OnSessionEnd(void * cbdata,E15_Id * session_id)
{
}

int DBCallbackHelper::OnData(void * cbdata,const E15_Value * outparams,const E15_Value * field,E15_Value *& json,int bLast)
{
	if( !json )
		return 0;
	if( !field )
		return 0;
	if( !cbdata )
		return 0;

	DBCallbackResponse * rsp = (DBCallbackResponse*)cbdata;

	rsp->cmd.seq = g_dia_day;
	rsp->cmd.isLast = bLast;

	if( rsp->http )
	{
		rsp->http->SelfData(&rsp->cmd,json);
		return 0;
	}

	SerializeWithInstrumentID(&rsp->s,rsp->ins_id,0);
	zip_buffer.Reset();
	json->Dump(&zip_buffer);

	int len = rsp->s.Length();
	zip.zip_start(&rsp->s);
	zip.zip(zip_buffer.c_str(),zip_buffer.Length());
	zip.zip_end();

	E15_Debug::Printf(0,"DBCallbackHelper::OnData(%d) do notify %ld,%d bLast=%d\n",rsp->cmd.cmd,rsp->s.Length(),len,bLast);
	server->Notify(&rsp->req_user, &rsp->cmd, rsp->s.c_str(),rsp->s.Length() );
	return 0;
}

int DBCallbackHelper::OnError(void * cbdata,const E15_Value * json)
{
	json->Print();
	return 0;
}

void DBCallbackHelper::OnStaticInfo(void * cbdata,const char * name,const E15_Value * json,int is_timer_report)
{
}

void DBCallbackHelper::ReleaseData(void * cbdata)
{
	delete (E15_Object*)cbdata;
}

DBCallbackHelper::DBCallbackHelper()
{
	zip.Method(2);
}

DBCallbackHelper::~DBCallbackHelper()
{
}
