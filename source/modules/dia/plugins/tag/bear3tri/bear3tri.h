#ifndef __Bear3Tri_H
#define __Bear3Tri_H

#include "dia_base.h"
#include "E15_queue.h"
#include "top_bottom.h"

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

private:
	int OnTopBottom(DiaDriverData * driver,E15_K_TopBottom * tb);

	int CheckBreak(E15_K_TopBottom * tb);

	int CheckTriangle(DiaDriverData * driver);
	int InitFirstTopBottom(int one_flag = 0);
private:
	E15_Queue *   tb_list;	//高低点
	long tb_cnt;
	Bear3Tag m_tag;

	int in_triangle;

	long long kline_h_avg;

	E15_StockDataUUID  tri_uuid;
	E15_K_TopBottom * tb_tri[4];

	int last_bi_type;

private:
	//处理高低点

	E15_K_TopBottom * CheckTopBottom(DiaDriverData * driver);

	E15_Queue *   kline_list;	//
	E15_K_Item * k_tail;
	E15_K_Item * ref_k;//当前需要检测的K线
	int ref_type ;

	E15_K_TopBottom * tb_current;

	unsigned long k_seq;
};

#endif
