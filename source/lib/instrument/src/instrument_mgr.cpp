#include <string.h>
#include <stdio.h>

#include "E15_system.h"
#include "E15_tree.h"
#include "E15_map.h"
#include "E15_debug.h"

#include "instrument_mgr.h"
#include "E15_InstrumentObj.h"
#include "E15_ProductObj.h"
#include "E15_DepthObj.h"

#include "E15_InstrumentCache.h"

static E15_Tree *   l_exchange_map_id = 0;
static E15_Strmap * l_exchange_map_name = 0;

void * l_db_so = 0;
void * (*l_db_Create)() = 0;

#define Instrument_InitMap(exchange,state,type,name) \
do \
{ \
	ti = l_exchange_map_id->GetItem(0, #exchange); \
	ti->user_int = type##_##state##_##exchange; \
	l_exchange_map_name->SetAtI((void *)name,ti->user_int); \
}while(0)

unsigned int * g_minute_map_data[24];

unsigned int * init_minute_map_once_hour(unsigned hour,int index,unsigned int minute)
{
    unsigned int * minute_ret = new unsigned int[60];
	for(int i=0; i< 60;i++)
	{
		minute_ret[i] = hour*10000 + i*100;
	}
	minute_ret[index] = minute;
	return minute_ret;
}

__attribute__((constructor)) void E15_Instrument_Init(void)
{

	l_db_so = E15_SystemApi::LoadDll("E15_db_sqlite.dll");


	if( l_db_so )
		l_db_Create = ( void * (*)() ) E15_SystemApi::Function(l_db_so, "Create_DB_Client");

	l_exchange_map_id = new E15_Tree;
	l_exchange_map_name = new E15_Strmap;

	E15_TreeItem * ti;
#ifdef WIN32
	Instrument_InitMap(SHFE,CN,FUTURE,"SHFE");
	Instrument_InitMap(DCE,CN,FUTURE,"DCE");
	Instrument_InitMap(CZCE,CN,FUTURE,"ZCCE");
	Instrument_InitMap(INE,CN,FUTURE,"INE");
	Instrument_InitMap(CFFEX,CN,FUTURE,"CFFEX");
	Instrument_InitMap(GFEX,CN,FUTURE,"GFEX");

	Instrument_InitMap(SH,CN,STOCK,"SH");
	Instrument_InitMap(SZ,CN,STOCK,"SZ");

	Instrument_InitMap(HKFE,HK,FUTURE,"HKFE");

	Instrument_InitMap(CME,UN,FUTURE,"CME");
	Instrument_InitMap(CBOT,UN,FUTURE,"CBOT");
	Instrument_InitMap(CBOE,UN,FUTURE,"CBOE");
	Instrument_InitMap(NYMEX,UN,FUTURE,"NYMEX");
	Instrument_InitMap(ICE,UN,FUTURE,"ICE");

	Instrument_InitMap(LME,EU,FUTURE,"LME");
	Instrument_InitMap(EUREX,EU,FUTURE,"EUREX");

	Instrument_InitMap(SGX,SG,FUTURE,"SGX");

	Instrument_InitMap(GLOBEX,IB,FUTURE,"GLOBEX");
	Instrument_InitMap(IPE,IB,FUTURE,"IPE");
	Instrument_InitMap(ECBOT,IB,FUTURE,"IB_ECBOT");
	Instrument_InitMap(HKFE,IB,FUTURE,"IB_HKFE");
	Instrument_InitMap(NYBOT,IB,FUTURE,"NYBOT");
	Instrument_InitMap(ICEEU,IB,FUTURE,"ICEEU");

	Instrument_InitMap(Future,CN,Stock,"cn_future");
	Instrument_InitMap(Future,CN,Stock,"cn_stock");
	Instrument_InitMap(Future,IB,Stock,"IB_future");
	Instrument_InitMap(Future,YS,Stock,"ys_future");
#else
	Instrument_InitMap(SHFE,CN,FUTURE,"上期所");
	Instrument_InitMap(DCE,CN,FUTURE,"大商所");
	Instrument_InitMap(CZCE,CN,FUTURE,"郑商所");
	Instrument_InitMap(INE,CN,FUTURE,"上期能源");
	Instrument_InitMap(CFFEX,CN,FUTURE,"中金所");
	Instrument_InitMap(GFEX,CN,FUTURE,"广期所");

	Instrument_InitMap(SH,CN,STOCK,"上交所");
	Instrument_InitMap(SZ,CN,STOCK,"深交所");

	Instrument_InitMap(HKFE,HK,FUTURE,"香港HKFE");

	Instrument_InitMap(CME,UN,FUTURE,"芝加哥CME");
	Instrument_InitMap(CBOT,UN,FUTURE,"芝加哥CBOT");
	Instrument_InitMap(CBOE,UN,FUTURE,"芝加哥CBOE");
	Instrument_InitMap(NYMEX,UN,FUTURE,"纽约NYMEX");
	Instrument_InitMap(ICE,UN,FUTURE,"美国ICE");

	Instrument_InitMap(LME,EU,FUTURE,"伦敦LME");
	Instrument_InitMap(EUREX,EU,FUTURE,"瑞士EUREX");

	Instrument_InitMap(SGX,SG,FUTURE,"新加坡SGX");

	Instrument_InitMap(GLOBEX,IB,FUTURE,"盈透GLOBEX");
	Instrument_InitMap(IPE,IB,FUTURE,"盈透IPE");
	Instrument_InitMap(ECBOT,IB,FUTURE,"盈透ECBOT");
	Instrument_InitMap(HKFE,IB,FUTURE,"盈透HKFE");
	Instrument_InitMap(NYBOT,IB,FUTURE,"盈透NYBOT");
	Instrument_InitMap(ICEEU,IB,FUTURE,"盈透ICEEU");

	Instrument_InitMap(Future,CN,Stock,"中国期货");
	Instrument_InitMap(Stock,CN,Stock,"中国股票");
	Instrument_InitMap(Future,IB,Stock,"IB期货");
	Instrument_InitMap(Future,YS,Stock,"易盛期货");
#endif
	Instrument_InitMap(BITMEX,BTC,FUTURE,"BITMEX");
	Instrument_InitMap(OKEX,BTC,FUTURE,"OKEX");


	int i;
	for( i=0; i< 24; i++ )
	{
		g_minute_map_data[i] = 0;
	}

	g_minute_map_data[2] = init_minute_map_once_hour(2,30,22900);
	g_minute_map_data[8] = init_minute_map_once_hour(8,59,90000);
	g_minute_map_data[10] = init_minute_map_once_hour(10,15,101400);
	g_minute_map_data[11] = init_minute_map_once_hour(11,30,112900);
	g_minute_map_data[15] = init_minute_map_once_hour(15,0,145900);
	g_minute_map_data[20] = init_minute_map_once_hour(20,59,210000);
//	g_minute_map_data[23] = init_minute_map_once_hour(23,00,225900);	
}

__attribute__((destructor)) void E15_Instrument_DeInit(void)
{
	delete l_exchange_map_name;
	delete l_exchange_map_id;
	if( !l_db_so )
		return ;
	E15_SystemApi::UnloadDll(l_db_so);

	int i;
	for( i=0; i< 24; i++ )
	{
		delete g_minute_map_data[i];
	}
}

int Call_Instrument_Compare(E15_QIF_InstrumentRef * obj1, E15_QIF_InstrumentRef * obj2,CalcMasterSlaveAssistData * p)
{
	return p->Compare(obj1->ins,obj2->ins,p->params);
}

int do_E15_Instrument_Compare(E15_QIF_Instrument * ins1, E15_QIF_Instrument * ins2,void * param)
{
	//逆序，obj2 排再obj1前
	//只管成交量，不关心持仓量
	if( ins2->depth->base.nTradeDay > ins1->depth->base.nTradeDay )
		return 1;//表明obj1没有成交
	if( ins2->depth->base.nTradeDay < ins1->depth->base.nTradeDay )
		return -1;//表明obj2没有成交

	//1 成交量和持仓量都为最大
	if (ins1->depth->base.iVolume > ins2->depth->base.iVolume && ins1->depth->base.OpenInterest > ins2->depth->base.OpenInterest)
	{
		return -1;
	}
	if (ins1->depth->base.iVolume < ins2->depth->base.iVolume && ins1->depth->base.OpenInterest < ins2->depth->base.OpenInterest)
	{
		//1 成交量和持仓量都为最小
		return 1;
	}

	bool bExpiredate = ins1->info->base->ExpireDate > ins2->info->base->ExpireDate ;
	if( bExpiredate )
	{
		if( E15_SystemApi::NextDate(ins2->depth->base.nTradeDay) >= ins2->info->base->ExpireDate )
		{
			//合约ins2即将到期
			return -1;
		}

		if (ins1->depth->base.iVolume > ins2->depth->base.iVolume)
			return -1;//2 远期合约，成交量也是最大
		//3 成交量一致，持仓量大的用远期合约
		if( ins1->depth->base.iVolume == ins2->depth->base.iVolume && ins1->depth->base.OpenInterest > ins2->depth->base.OpenInterest)
			return -1;
	}
	else
	{
		if( E15_SystemApi::NextDate(ins1->depth->base.nTradeDay) >= ins1->info->base->ExpireDate )
		{
			//合约ins1即将到期
			return 1;
		}

		if (ins1->depth->base.iVolume < ins2->depth->base.iVolume)
			return 1;//2 近期合约，成交量也是最小
		//3 成交量一致，持仓量小的
		if( ins1->depth->base.iVolume == ins2->depth->base.iVolume && ins1->depth->base.OpenInterest < ins2->depth->base.OpenInterest)
			return 1;
	}

	//在这里做乘积操作，主要是尽量减少乘法计算，提高效率
	double dAVul = ins1->depth->base.iVolume;
	double dBVul = ins2->depth->base.iVolume;
	dAVul *= ins1->depth->base.OpenInterest;
	dBVul *= ins2->depth->base.OpenInterest;

	//4 成交量小的，持仓量和成交量乘积大的，用远期合约

	if ( bExpiredate )
	{
		if( dAVul < dBVul )
			return 1;
		if( 2*dAVul > 3*dBVul )
			return -1;
	}
	else 
	{
		if( dAVul > dBVul )
			return -1;
		if( 3*dAVul < 2*dBVul )
			return 1;
	}
	if( dAVul > 2*dBVul)
		return -1; //但是成交和持仓乘积特别大
	else if( 2*dAVul < 2*dBVul)
		return 1;

	if( bExpiredate )
	{
		if( ins1->depth->base.OpenInterest > ins1->depth->fix.PreOpenInterest )
		{
			//增仓更多
			if( 2*(ins1->depth->base.OpenInterest - ins1->depth->fix.PreOpenInterest) > 3*(ins2->depth->base.OpenInterest - ins2->depth->fix.PreOpenInterest) )
				return -1;
		}
	}
	else
	{
		if( ins2->depth->base.OpenInterest > ins2->depth->fix.PreOpenInterest )
		{
			//增仓更多
			if( 2*(ins2->depth->base.OpenInterest - ins2->depth->fix.PreOpenInterest) > 3*(ins1->depth->base.OpenInterest - ins1->depth->fix.PreOpenInterest) )
				return 1;
		}
	}
	//最后的判断，以成交量为准,
	return ins2->depth->base.iVolume - ins1->depth->base.iVolume;

}


extern "C"
{

E15_InstrumentMgr_API E15_ExchangeId get_exchange_index(const char * exchange)
{
	E15_TreeItem * ti = l_exchange_map_id->PeekItem(0, exchange);
	if( !ti )
		return Exchange_UNKNOWN;
	return (E15_ExchangeId)ti->user_int;
}


E15_InstrumentMgr_API const char * GetMarketNameByCode(E15_ExchangeId id)
{
	const char * name = (const char *)l_exchange_map_name->LookupI(id);
	if( !name )
		return "__unknow__";

	return name;
}

E15_QIF_InstrumentRef * E15_Instrument_GetSlave(E15_QIF_InstrumentRef * master)
{
	if( !master )
		return 0;
	E15_QIF_InstrumentRef * slave = (E15_QIF_InstrumentRef *)master->Next();
	if( !slave )
		return 0;

	if( slave->ins->depth->base.iVolume < 1000 )
		return 0;
	//成交量> 1/10 或者 持仓量 > 1/4则为次主力
	do
	{
		if( slave->ins->depth->base.iVolume *10  < master->ins->depth->base.iVolume )
			break;
		return slave;
	}while(0);

	do
	{
		if( slave->ins->depth->base.OpenInterest *4  < master->ins->depth->base.OpenInterest )
			break;
		return slave;
	}while(0);

	if( (slave->ins->depth->base.iVolume * slave->ins->depth->base.OpenInterest )*8 > (master->ins->depth->base.iVolume * master->ins->depth->base.OpenInterest ) )
		return slave;

	return 0;
}

E15_InstrumentMgr_API int E15_Instrument_Compare(E15_QIF_InstrumentRef * obj1, E15_QIF_InstrumentRef * obj2,void * param)
{
	return do_E15_Instrument_Compare(obj1->ins,obj2->ins,param);
}

E15_InstrumentMgr_API E15_InstrumentCache * Create_E15_InstrumentCache()
{
	return new E15_InstrumentCacheObj();
}

E15_InstrumentMgr_API E15_QIF_DepthData * Create_E15_QIF_DepthData(const char * ins)
{
	E15_DepthDataObj * ret = new E15_DepthDataObj;
	ret->SetIns(ins);
	return ret;
}

E15_InstrumentMgr_API void FormatTradeUUID2V(const TradeUUID2 * uuid,E15_Value *v )
{
	v->AppendLong(uuid->src);
	v->AppendLong(uuid->strategy);
	v->AppendLong(uuid->date);
	v->AppendLong(uuid->time);
	v->AppendLong(uuid->level);
	v->AppendLong(uuid->seq);
	v->AppendLong(uuid->Direct);
	v->AppendLong(uuid->overweight);
	v->AppendLong(uuid->subpolicy);
}

E15_InstrumentMgr_API void FormatTradeUUID2(const TradeUUID2 * uuid,E15_String *s )
{
	if( !s )
	{
		E15_Debug::Printf(0, "%u,%u,%u,%u,%u,%u,%d,%u,%u", uuid->src,uuid->strategy,uuid->date,uuid->time,uuid->level,uuid->seq,uuid->Direct,uuid->overweight,uuid->subpolicy );
		return;
	}
	s->Sprintf("%u,%u,%u,%u,%u,%u,%d,%u,%u", uuid->src,uuid->strategy,uuid->date,uuid->time,uuid->level,uuid->seq,uuid->Direct,uuid->overweight,uuid->subpolicy );
}

E15_InstrumentMgr_API void AppendTradeUUID2(const TradeUUID2 * uuid,E15_String * s)
{
	if( !s )
	{
		E15_Debug::Printf(0, "%u,%u,%u,%u,%u,%u,%d,%u,%u", uuid->src,uuid->strategy,uuid->date,uuid->time,uuid->level,uuid->seq,uuid->Direct,uuid->overweight,uuid->subpolicy );
		return;
	}
	s->Append("%u,%u,%u,%u,%u,%u,%d,%u,%u", uuid->src,uuid->strategy,uuid->date,uuid->time,uuid->level,uuid->seq,uuid->Direct,uuid->overweight,uuid->subpolicy );
}


E15_InstrumentMgr_API int Decode_InstrumentPreData(const char * ptr,int dataLen,const char ** ins_id,const char **data_ptr)
{
	if( ptr[0] == 0)
	{
        *ins_id = ptr + 2;
		if( data_ptr )
        	*data_ptr = ptr + 2 + ptr[1];
        int ret = dataLen - 2 - ptr[1];
        return ret;
	}

    if( ptr[0] > ':' )
	{
		//固定长度合约id
		if( ins_id )
			*ins_id = ptr;
		if( data_ptr )
			*data_ptr = ptr + InstrumentID_MaxLength;
		return dataLen  - InstrumentID_MaxLength;
	}

	zip_store_header * zh = (zip_store_header*)ptr;
	if( zh->zipType > 2 )
		return 0;
	if( ins_id )
		*ins_id = ptr + sizeof(zip_store_header);
	if( data_ptr )
		*data_ptr = ptr + sizeof(zip_store_header) + zh->insLen;
	int ret = dataLen - (sizeof(zip_store_header) + zh->insLen);
	return ret;
}

E15_InstrumentMgr_API const char * GetInstrumentByData(const char * data,int len)
{
    if( data[0] > 10 )
        return data;
    if( data[0] == 0 )
    {
        return data+2;
    }
    const char * ins = data + sizeof(zip_store_header);
    return ins;
}

E15_InstrumentMgr_API const char * GetInstrumentAndData(const char * data,int len,const char ** ret)
{
    if( data[0] > 10 )
	{
		if( ret )
			*ret = (data + InstrumentID_MaxLength);
        return data;
	}
    if( data[0] == 0 )
    {
		if( ret )
			*ret = (data + data[1] + 2);		
        return data+2;
    }
    const char * ins = data + sizeof(zip_store_header);
	if( ret )
		*ret = (data + sizeof(zip_store_header) + ((zip_store_header*)data)->insLen );
    return ins;
}

void do_init_buffer_with_ins(E15_String * s,const char * id)
{
	s->Reset();
	s->Addch(0);
	int len = strlen(id)+1;
	int fix = (len + 2) & 0x3;
	if( fix )
	{
		fix = 0x4 - fix;
	}
	s->Addch(len+fix);
	s->Memcat(id,len);
	if( fix )
	{
		s->Addch(0,fix);
	}
}

E15_InstrumentMgr_API void SerializeDepth(E15_String * s,const char * id,const MarketDepthFull * depth)
{
	do_init_buffer_with_ins(s,id);
	s->Memcat( (const char *)depth->base,sizeof(MarketDepthBase2) );
	s->Memcat( (const char *)depth->fix,sizeof(MarketDepthFix) );
	s->Memcat( (const char *)depth->minute,sizeof(MarketDepthMinuteInfo) );
}

E15_InstrumentMgr_API void * SerializeWithInstrumentID(E15_String * s,const char * id,int size)
{
	do_init_buffer_with_ins(s,id);
	if( size )
		return s->Extend(size);
	return (void *)s->tail(0);
}

E15_InstrumentMgr_API unsigned int Normalization_Time(unsigned int ms,unsigned int ** minutes_map)
{
    unsigned int hour = ms / 10000000;
	if( !minutes_map )
		minutes_map = g_minute_map_data;

    if( !minutes_map[hour])
    {
        return (ms - ms % 1000);
    }

    unsigned int ret = (ms - ms % 100000);
    unsigned int minute_index = (ret / 100000) % 100;
    if( minute_index > 59 )
        return (ms - ms % 1000);

    unsigned int mi = minutes_map[hour][minute_index] * 1000 ;
    if( mi >= ret )
        return mi;
    return mi + 59999;
}

};
