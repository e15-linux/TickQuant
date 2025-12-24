#include "ins.h"

DiaInstrumentObjs::DiaInstrumentObjs()
{
	index = 0;
	m_subscribe_hash = new E15_Intmap;
	m_subscribe_hash->Init(1997);

	ins = 0;
	m_dia_cnt = 0;
	m_dia = 0;
	m_depth = 0;
	depth_s = 0;

	bundle = CreateDiaBundle();
	store_obj = 0;

}

DiaInstrumentObjs::~DiaInstrumentObjs()
{
	delete m_subscribe_hash;
	delete bundle;
}

void DeleteDiaInstrumentObjs(void * obj)
{
	delete (DiaInstrumentObjs*)obj;
}
