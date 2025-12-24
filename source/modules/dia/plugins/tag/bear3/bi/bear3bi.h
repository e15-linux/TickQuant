#ifndef __Bear3Bi_H
#define __Bear3Bi_H

#include "dia_base.h"
#include "E15_queue.h"
#include "top_bottom.h"

#include "cpoint.h"
#include "bi.h"

struct BiTrigerCallback
{
	DiaHandler * h;
	DiaDriverData * driver;
	DiaTag tag;
};

class E15_dia_plugin_API Bear3BiHandler : public DiaHandler
{
public:
	virtual void Reset();
	virtual void Init(E15_ContractInfo *ins,DiaType * driver,DiaType * self,DiaHistoryNeed * history); //初始化，生成对应的合约数据，加载历史数据等操作
	virtual DiaData * OnData(DiaDriverData * driver); //

public:
	Bear3BiHandler();
	virtual ~Bear3BiHandler();

private:
	E15_Queue *   kline_list;	//
	E15_K_Item * k_tail;

	BiTrigerCallback cb;
	Bear3Cpoint cpoint;
	Bear3Bi 	bi;
};

#endif
