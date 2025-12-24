#include <string.h>

#include "E15_DepthObj.h"


E15_DepthDataObj::E15_DepthDataObj()
{
	info = &full_info;
	buffer = new E15_String;

	depth = (MarketDepthData2 *)SerializeWithInstrumentID(buffer,"       ",sizeof(MarketDepthData2));
	id = buffer->c_str() +2;
	memset(depth,0,sizeof(MarketDepthData2));

	info->base = &depth->base;
	info->fix = &depth->fix;
	info->bid_ask_cnt = 0;
	info->bid_ask = 0;
	info->minute = &depth->minute;
}

E15_DepthDataObj::~E15_DepthDataObj()
{
	delete buffer;
}

MarketDepthData2 * E15_DepthDataObj::Exchange(E15_String *& data)
{
	E15_String * bak = buffer;
	buffer = data;
	data = bak;

	int data_len = Decode_InstrumentPreData(buffer->c_str(),buffer->Length(),&id,(const char **)&depth);

	info->base = &depth->base;
	info->fix = &depth->fix;
	info->bid_ask = 0;
	info->bid_ask_cnt = (data_len - sizeof(MarketDepthData2)) / sizeof(MarketBidAsk);
	if( info->bid_ask_cnt > 0 )
	{
		info->bid_ask = (MarketBidAsk*)( ((const char *)depth) + sizeof(MarketDepthData2));
	}

	return depth;
}

E15_QIF_DepthData * E15_DepthDataObj::SetIns( const char * ins)
{
	const char * ptr = buffer->c_str();
	int len = strlen(ins) + 1;
	if( len < ptr[1] )
	{
		memcpy((char *)id,ins,len);
		return this;
	}

	int offset = 2 + ptr[1];
	int data_len = buffer->Length() - offset;
	E15_String s ;
	s.Memcpy(ptr ,data_len );

	SerializeWithInstrumentID(buffer,ins,0);
	
	if( data_len > 0)
	{
		buffer->Memcat(s.c_str(),data_len);
		depth = (MarketDepthData2*)buffer->tail(data_len);
	}
	else
		depth = (MarketDepthData2*)buffer->Extend(sizeof(MarketDepthData2));
	id = buffer->c_str() +2;

	info->base = &depth->base;
	info->fix = &depth->fix;
	info->bid_ask_cnt = 0;
	info->bid_ask = 0;

	return this;
}

MarketBidAsk * E15_DepthDataObj::InitBidAsk(int cnt)
{
	info->bid_ask_cnt = cnt;
	if( info->bid_ask_cnt < 0 )
		info->bid_ask_cnt = 0;

	if( info->bid_ask_cnt == 0)
		return info->bid_ask;

	buffer->Extend(cnt * sizeof(MarketBidAsk));
	int data_len = Decode_InstrumentPreData(buffer->c_str(),buffer->Length(),&id,(const char **)&depth);

	info->base = &depth->base;
	info->fix = &depth->fix;
	info->bid_ask = (MarketBidAsk*)( ((const char *)depth) + sizeof(MarketDepthData2));
	return info->bid_ask;	
}

void E15_DepthDataObj::Dump(E15_String * s) const
{
	*s = *buffer;
}

void E15_DepthDataObj::Copy(const E15_QIF_DepthData * src)
{
	src->Dump(buffer);
	int data_len = Decode_InstrumentPreData(buffer->c_str(),buffer->Length(),&id,(const char **)&depth);

	info->base = &depth->base;
	info->fix = &depth->fix;
	info->bid_ask = 0;
	info->bid_ask_cnt = (data_len - sizeof(MarketDepthData2)) / sizeof(MarketBidAsk);
	if( info->bid_ask_cnt > 0 )
	{
		info->bid_ask = (MarketBidAsk*)( ((const char *)depth) + sizeof(MarketDepthData2));
	}
}

void E15_DepthDataObj::Import(const E15_String * s)
{
	if( ((E15_String*)s)->Length() < (2 + sizeof(MarketDepthData2)  ) )
		return ;
	*buffer = *s;
	int data_len = Decode_InstrumentPreData(buffer->c_str(),buffer->Length(),&id,(const char **)&depth);

	info->base = &depth->base;
	info->fix = &depth->fix;
	info->bid_ask = 0;
	info->bid_ask_cnt = (data_len - sizeof(MarketDepthData2)) / sizeof(MarketBidAsk);
	if( info->bid_ask_cnt > 0 )
	{
		info->bid_ask = (MarketBidAsk*)( ((const char *)depth) + sizeof(MarketDepthData2));
	}
}

void E15_DepthDataObj::SetDepth(const char * ins,const MarketDepthFull * df)
{
	SerializeDepth(buffer,ins,df);
	if( df->bid_ask_cnt > 0 )
		buffer->Memcat((const char *)df->bid_ask,df->bid_ask_cnt* sizeof(MarketBidAsk));

	int data_len = Decode_InstrumentPreData(buffer->c_str(),buffer->Length(),&id,(const char **)&depth);
	info->base = &depth->base;
	info->fix = &depth->fix;
	info->bid_ask = 0;
	info->bid_ask_cnt = (data_len - sizeof(MarketDepthData2)) / sizeof(MarketBidAsk);
	info->minute->minute = df->minute->minute;
	if( info->bid_ask_cnt > 0 )
	{
		info->bid_ask = (MarketBidAsk*)( ((const char *)depth) + sizeof(MarketDepthData2));
	}
}