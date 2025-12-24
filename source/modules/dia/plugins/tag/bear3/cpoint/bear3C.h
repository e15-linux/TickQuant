#ifndef __Bear3C_H
#define __Bear3C_H

#include "dia_base.h"
#include "E15_queue.h"
#include "top_bottom.h"
#include "cpoint.h"

class E15_dia_plugin_API Bear3CHandler : public DiaHandler
{
public:
	virtual void Reset();
	virtual void Init(E15_ContractInfo *ins,DiaType * driver,DiaType * self,DiaHistoryNeed * history); //初始化，生成对应的合约数据，加载历史数据等操作
	virtual DiaData * OnData(DiaDriverData * driver); //

public:
	Bear3CHandler();
	virtual ~Bear3CHandler();

private:
	E15_Queue *   kline_list;	//
	E15_K_Item * k_tail;
	Bear3Cpoint cpoint;
	int type;
	DiaTag tb_tag;
};

#endif
