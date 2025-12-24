#include <stdio.h>
#include <unistd.h>
#include <stdlib.h>
#include <time.h>
#include <string.h>

#include "E15_debug.h"
#include "E15_file.h"

#include "strategy_server.h"

#include "instrument_mgr.h"
#include "stock_msg.h"

#include "E15_system.h"

#include "E15_ini.h"

#include "stock_modules.h"
#include "callback_obj.h"


struct Admin_BuildPosListParams
{
	unsigned int node_N;
	E15_Value * json;
};

int BuildPosListInfo(E15_StrategyTradeItem * pos,Admin_BuildPosListParams * p)
{
	E15_Value * v = p->json->InsertAt(-1);
	v->InsertS("ins")->SetData(pos->ins->nick_id);
	v->InsertS("dir")->SetData(pos->req2->Direct);
	v->InsertS("v")->SetData(pos->req2->volume);
	v->InsertS("o")->SetData(pos->req2->strategy_price);

	E15_Value * uuid = v->InsertS("uuid");
	unsigned int src = pos->req2->uuid.src;
	pos->req2->uuid.src = p->node_N;
	FormatTradeUUID2V(&pos->req2->uuid,uuid );
	pos->req2->uuid.src = src;

	E15_Value * resid = v->InsertS("resid");
	resid->AppendLong(pos->id.h);
	resid->AppendLong(pos->id.l);

	return 0;
}

void E15_StrategyServer::Admin_BuildPosList(E15_Value * json)
{
	if( !m_modules->plugin )
		return;
	Admin_BuildPosListParams bp;
	bp.json = json;
	bp.node_N = node_N;
	json->Reset();

	m_modules->plugin->ListPos((int (*)(E15_StrategyTradeItem *,void *))BuildPosListInfo, &bp);
}

void E15_StrategyServer::Admin_ClosePos(E15_Id * rid,E15_String * json)
{
	if( !json )
		return ;
	const char * id = 0;
	TradeUUID2 *uuid = 0;
	int data_len = Decode_InstrumentPreData(json->c_str(),json->Length(),&id,(const char **)&uuid);
	if( data_len != sizeof(TradeUUID2))
		return;

	E15_QIF_Instrument * ins = m_modules->cache->PeekInstrument(id);
	if( !ins )
		return ;

	E15_Debug::Printf(0, "管理终端手动平仓 %s %u,%u,%u,%u,%u,%u,%d,%u,%u\n",id,uuid->src,uuid->strategy,uuid->date,uuid->time,uuid->level,uuid->seq,uuid->Direct,uuid->overweight,uuid->subpolicy);
	E15_Debug::Log   (0, "管理终端手动平仓 %s %u,%u,%u,%u,%u,%u,%d,%u,%u\n",id,uuid->src,uuid->strategy,uuid->date,uuid->time,uuid->level,uuid->seq,uuid->Direct,uuid->overweight,uuid->subpolicy);

	m_modules->plugin->ClosePos(ins->user_obj->bundle.strategy, rid, uuid);

}

void E15_StrategyServer::Admin_ReOrder(E15_Id * rid,E15_String * json)
{
	if( !json )
		return ;
	const char * id = 0;
	TradeUUID2 *uuid = 0;
	int data_len = Decode_InstrumentPreData(json->c_str(),json->Length(),&id,(const char **)&uuid);
	if( data_len != sizeof(TradeUUID2))
		return;

	E15_QIF_Instrument * ins = m_modules->cache->PeekInstrument(id);
	if( !ins )
		return ;

	E15_Debug::PrintfNT(0, "管理终端请求补仓 [%08x:%08x] %s \n",rid->h,rid->l, id );
	E15_Debug::Log     (0, "管理终端请求补仓 [%08x:%08x] %s \n",rid->h,rid->l, id );

	m_modules->plugin->ReOrder(ins->user_obj->bundle.strategy, rid, uuid);
}

void E15_StrategyServer::Admin_ReOrderByType(int type,E15_String * json)
{
	const char * filter = 0;
	if( json )
		filter = json->c_str();
	m_modules->plugin->ReOrderByType(type, filter);
}
