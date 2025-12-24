#ifndef __Bear3Tri_H
#define __Bear3Tri_H

#include "dia_base.h"
#include "E15_queue.h"
#include "top_bottom.h"

#include "cpoint.h"
#include "bi.h"

struct TriTrigerCallback
{
	DiaHandler * h;
	DiaDriverData * driver;
	DiaTag tag;
};

class Bear3Tag : public DiaTag
{
public:
	virtual void DumpPrivate(E15_String * buffer) const; //继承对象的数据输出
	virtual const char * GetPrivate(long * len) const;
	DiaTriangle triangle;
public:
	Bear3Tag();
	virtual ~Bear3Tag();
};

class E15_dia_plugin_API Bear3TriHandler : public DiaHandler
{
public:
	virtual void Reset();
	virtual void Init(E15_ContractInfo *ins,DiaType * driver,DiaType * self,DiaHistoryNeed * history); //初始化，生成对应的合约数据，加载历史数据等操作

	virtual DiaData * OnData(DiaDriverData * driver);

public:
	Bear3TriHandler();
	virtual ~Bear3TriHandler();

	int OnTopBottom(DiaDriverData * driver,E15_K_TopBottom * tb,int mode);
	void CalcBiHeight();
private:


	int CheckBreak(E15_K_TopBottom * tb);

	int CheckTriangle(DiaDriverData * driver);
	int InitFirstTopBottom(int one_flag = 0);

private:
	E15_Queue *   kline_list;	//
	E15_K_Item * k_tail;

private:

	int in_triangle;

	long long kline_h_avg;

	E15_StockDataUUID  tri_uuid;
	E15_K_TopBottom * tb_tri[4];

private:

	TriTrigerCallback cb;
	Bear3Cpoint cpoint;
	Bear3Bi 	bi;


	E15_K_TopBottom * tb_current;
	E15_Queue * tb_list;
	long tb_cnt;
	Bear3Tag m_tag;

	unsigned long k_seq;

};

#endif
