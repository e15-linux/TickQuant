#ifndef __Ins_H
#define __Ins_H

#include "dia_base.h"

class DiaDepthHandler;

class DiaInstrumentObjs
{
public:
	int index;
	E15_DiaBundle		* bundle;
	E15_QIF_Instrument * ins;
	E15_Intmap 			*m_subscribe_hash; //订阅者列表

	E15_Value 		m_vt;
	E15_Value *	m_dia;
	E15_Value * m_depth;
	E15_String * depth_s;

	long				m_dia_cnt;

	void * store_obj;
public:
	DiaInstrumentObjs();
	~DiaInstrumentObjs();
};

void DeleteDiaInstrumentObjs(void * obj);
#endif
