#include <string.h>
#include "E15_server.h"

#include "ue_data.h"
#include "instrument_mgr.h"

#include "instrument.h"
#include "stock_msg.h"


UE_Datas::UE_Datas()
{
    memset(&dbreq,0,sizeof(dbreq));
}

UE_Datas::~UE_Datas()
{
}

int del_subscribe_item(const char * ins_id,unsigned long ukey,E15_ServerInfo * info,E15_InstrumentCache * cache)
{
    E15_QIF_Instrument * data;

	data = cache->PeekInstrument(ins_id);
	if( !data )
		return 0;
	if( !data->data )
		return 0;

	((InstrumentInfo *)data->data)->m_subscribe_hash->Remove2(info->id.h,info->id.l);

	return 0;
}


void UE_Datas::Clear(E15_InstrumentCache * cache)
{
    subscribe_list.each((int (*)(const char * ,unsigned long ,void * ,void * ))del_subscribe_item,cache);   
}