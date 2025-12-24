#ifndef __Callback_Obj_H
#define __Callback_Obj_H

#include "E15_queue.h"
#include "E15_string.h"

#include "dia_base.h"
#include "E15_strategy_module.h"


class E15_DiaMapItem
{
public:
	E15_Queue * data;		//图表
	E15_Queue * old;		//图表旧的数据
	int history_flag;
public:
	E15_DiaMapItem();
	virtual ~E15_DiaMapItem();

	void OnData(DiaType * dt,const DiaData * data,int mode,int history_flag);
	void OnTag(DiaType * dt,DiaType * tt,const DiaTag * tag,int mode,int history_flag);

	void OnData(DiaType * dt,unsigned long long uuid,E15_String * data,int mode,int history_flag);
	void OnTag(DiaType * dt,DiaType * tt,unsigned long long uuid,E15_String * data,int mode,int history_flag);

	void  Clear();

private:

	DiaItem * GetItem(DiaType * dt,unsigned long long uuid);
	DiaItem * PeekItem(DiaType * dt,unsigned long long uuid);
	DiaItem * cur;
};

class E15_DiaCallback
{
public:
	InstrumentUserInfo * si;
	E15_Queue * data;		//图表
	E15_Queue * old;		//图表旧的数据

	int history_flag;
public:
	E15_DiaCallback();
	virtual ~E15_DiaCallback();

	DiaItem * GetItem(DiaType * dt,unsigned long long uuid);
	DiaItem * PeekItem(DiaType * dt,unsigned long long uuid);

	void  Clear();
private:
	DiaItem * cur;
};

class InstrumentStrategyInfo;
class E15_StrategyCallback
{
public:
	E15_StrategyCallback(){si = 0;};
	~E15_StrategyCallback(){};

public:
	InstrumentUserInfo * si;
	MarketDepthData2 * depth;
};

class InstrumentUserInfo
{
public:
	struct
	{
		E15_DiaBundle	* dia;
		E15_StrategyBundle * strategy;
	}bundle;

	struct
	{
		E15_DiaCallback dia;
		E15_StrategyCallback strategy;
	}callback;

	E15_DiaMapItem dia;
	long long price;

	E15_Value m_vt;
public:
	InstrumentUserInfo(E15_StrategyPluginObj * obj,E15_QIF_Instrument * ins);
	virtual ~InstrumentUserInfo();

};


void Delete_InstrumentUserInfo(void * );

#endif
