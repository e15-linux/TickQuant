#ifndef __Data_Mgr_H
#define __Data_Mgr_H

#include "instrument_mgr.h"

#include "dia_base.h"
#include "DiaTypeMap.h"

class DiaDataGroup
{
public:
	E15_Queue * datas[10];
	DiaDataGroup * next;

	void Reset();
public:
	DiaDataGroup();
	virtual ~DiaDataGroup();
};

class DiaDataFactory
{
public:
	DiaDataFactory();
	~DiaDataFactory();

	void Reset(); //清理数据，避免内存占用太多
public:
	E15_Queue * GetDataGroup(int index);

	int OnData(DiaItem * data,int history_flag);

	int OnData(DiaType * dt,E15_String * content,int mode,int history_flag);
	int OnTag(DiaType * dt,DiaType * tt,E15_String * content,int mode,int history_flag);
	int OnTrade(E15_QIF_Instrument * ins,DiaTradeItem *& ti);
	int OnMarkInfo(E15_QIF_Instrument * ins,DiaMarkInfo * info,E15_Value *& v);

private:
	DiaDataGroup group;

	DiaItem * GetData(unsigned int type_index,unsigned long long uuid,int mode,int & is_new);
	DiaItem * GetTag(DiaType * tt,unsigned long long uuid,int mode);
};


#endif
