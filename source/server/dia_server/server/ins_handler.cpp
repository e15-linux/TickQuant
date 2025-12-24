#include <string.h>

#include "ins_handler.h"
#include "data_server.h"
#include "data_triger.h"
#include "stock_msg.h"


MarketInstrumentsHandler::MarketInstrumentsHandler()
{
	memset((char *)&m_cmd,0,sizeof(m_cmd) );
	m_zip.Method("zstd");
}

MarketInstrumentsHandler::~MarketInstrumentsHandler()
{
}

struct instrument_list_each_param
{
	int market;
	E15_InstrumentCache * cache;
	E15_Value   * ins_list;
};

#include "E15_debug.h"

int instrument_list_each(E15_Key * key,E15_Value *info,E15_String * item)
{
	const char * id = key->GetS();
	if( !id )
		return 0;

	SerializeWithInstrumentID(item,id,0);
	
	info->Dump(item);
	E15_ServiceCmd cmd;
	cmd.cmd = DataServer_Msg_Instrument;

	g_server->SelfCall(0,&cmd,item->c_str(),item->Length()); //拆分后交给主线程进行分配，并过滤重复数据

	return 0;
}

int product_list_each(E15_Key * key,E15_Value *info,E15_String * item)
{
	const char * id = key->GetS();
	if( !id )
		return 0;

	E15_Value * v;
	v = info->ValueS("pi");
	if( !v )
		return 0;

	SerializeWithInstrumentID(item,id,0);
	v->Dump(item);
	E15_ServiceCmd cmd;
	cmd.cmd = DataServer_Msg_Product;

	g_server->SelfCall(0,&cmd,item->c_str(),item->Length()); //拆分后交给主线程进行分配，并过滤重复数据

	v = info->ValueS("ins");
	if( !v )
		return 0;

	v->each( (int (*)(E15_Key *,E15_Value *,void * ))instrument_list_each,item);

	return 0;
}

int do_calc_ins_cnt(E15_Key * key,E15_Value *info,long * cnt)
{
	const char * id = key->GetS();
	if( !id )
		return 0;
	E15_Value * v;
	v = info->ValueS("ins");
	if( !v )
		return 0;

	*cnt += v->Count();
	return 0;
}

long calc_ins_cnt(E15_Value * vt)
{
	long ret = 0;
	vt->each( (int (*)(E15_Key *,E15_Value *,void * ))do_calc_ins_cnt,&ret);
	return ret;
}

long MarketInstrumentsHandler::OnMessage(E15_Msg * msg)
{
	E15_String *json = (E15_String *)msg->params;

	if( json->Length() == 0)
		return 0;

	E15_String s;
	m_zip.Method(msg->submsg);
	
	m_zip.unzip_start(&s);
	m_zip.unzip(json->c_str(),json->Length());
	m_zip.unzip_end();

	m_vt.Import(s.c_str(),s.Length() );
	m_cmd.cmd = DataServer_Msg_InsBegin;	//开始处理数据，有status条合约需要处理

	m_cmd.status = calc_ins_cnt(&m_vt); //是否需要保存到文件中

	g_server->SelfCall(0,&m_cmd,(E15_Object *)0,0); //处理完毕，发送合约信息变更通知

	m_vt.each( (int (*)(E15_Key *,E15_Value *,void * ))product_list_each,&m_item);

	m_cmd.cmd = DataServer_Msg_InsFinish;
	m_cmd.status = msg->submsg; //是否需要保存到文件中
	g_server->SelfCall(0,&m_cmd,(E15_Object *)0,0); //处理完毕，发送合约信息变更通知

	//给自己发消息，请求更新数据和发送列表
	return 0;
}
