#include "instrument.h"

InstrumentInfo::InstrumentInfo()
{
	m_subscribe_hash = new E15_Intmap;
    info = 0;
}

InstrumentInfo::~InstrumentInfo()
{
	delete m_subscribe_hash;
}


void del_instrument(void * obj)
{
	delete (InstrumentInfo*)obj;
}
