#ifndef __Dpo_Handler_H
#define __Dpo_Handler_H

#include <string.h>

#include "dia_base.h"


class TwistDpoTag : public DiaTag
{
public:
	virtual void DumpPrivate(E15_String * buffer) const; //继承对象的数据输出
	virtual const char * GetPrivate(long * len) const;
	DiaDpo  dpo;
public:
	TwistDpoTag();
    virtual ~TwistDpoTag();
};


class TwistBi : public E15_QueueItem
{
public:
	unsigned int date;
	unsigned int seq;
	__int64 price;
	short   type; //1,顶，-1底，0无效
public:
	TwistBi(){};
	virtual ~TwistBi(){};
};

class TwistDpoItem: public E15_QueueItem
{
public:
	struct
	{
		unsigned int date;
		unsigned int seq;
	}s,e; //起止点的坐标

	__int64  top;
	__int64  bottom;

	short dir; //中枢的方向
public:
	TwistDpoItem();
	virtual ~TwistDpoItem();
};

class TwistDpoHandler : public DiaHandler
{
public:
	TwistDpoHandler();
	virtual ~TwistDpoHandler();

public:
//	virtual DiaData * OnData(DiaDriverData * driver);
	virtual DiaData * OnTag(DiaDriverData * driver);

	virtual void Init(E15_ContractInfo *ins,DiaType * driver,DiaType * self,DiaHistoryNeed * history); //初始化，加载历史数据等操作
	virtual void Reset();

private:
//中枢的计算
	void CalcDpo(DiaDriverData * driver);
	int check_dpo_break( TwistBi * bi);

private:
	E15_Queue * m_latest_bi_10; //线段的列表
	E15_Queue * m_dpo; //Detrended Price Oscillator,中枢列表
	TwistDpoItem * dpo_current;

	TwistDpoTag * m_tag;

	TwistBi * m_cache;
};

#endif

