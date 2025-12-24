#include <string.h>
#include "dia_pri.h"

DiaTickData::DiaTickData()
{
	memset((char *)&tdata,0,sizeof(tdata));
}

DiaTickData::~DiaTickData()
{
}

DiaTickData * DiaTickData::Dup()
{
	DiaTickData * ret;
	ret = new DiaTickData();

	ret->base = base;
	ret->tdata = tdata;
	return ret;
}

void DiaTickData::ImportPrivate(const char * pri,long ext_len)
{
	if( ext_len <  (long)sizeof(DiaTick) )
		return;
	memcpy((char *)&tdata,pri,sizeof(DiaTick));
}

void DiaTickData::DumpPrivate(E15_String * buffer) const
{
	buffer->Memcat((char*)&tdata,sizeof(tdata));
}

const char * DiaTickData::GetPrivate(long * len) const
{
	if( len )
		*len = sizeof(tdata);
	return (const char *)&tdata;
}
