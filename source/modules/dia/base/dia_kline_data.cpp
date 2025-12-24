#include <string.h>


#include "dia_pri.h"

DiaKlineData::DiaKlineData()
{
	memset((char *)&kdata,0,sizeof(kdata));
}

DiaKlineData::~DiaKlineData()
{

}

DiaKlineData * DiaKlineData::Dup()
{
	DiaKlineData * ret;
	ret = new DiaKlineData();

	ret->base = base;
	ret->kdata = kdata;
	return ret;
}

void DiaKlineData::ImportPrivate(const char * pri,long ext_len)
{
	if( ext_len <  (long)sizeof(DiaKline) )
		return;
	memcpy((char *)&kdata,pri,sizeof(DiaKline));
}

void DiaKlineData::DumpPrivate(E15_String * buffer) const
{
	buffer->Memcat((char*)&kdata,sizeof(kdata));
}

const char * DiaKlineData::GetPrivate(long * len) const
{
	if( len )
		*len = sizeof(kdata);
	return (const char *)&kdata;
}
