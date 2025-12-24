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

class E15_dia_plugin_API Bear3BackStrokeHandler : public DiaHandler
{
public:
	virtual void Reset();
	virtual void Init(E15_ContractInfo *ins,DiaType * driver,DiaType * self,DiaHistoryNeed * history); //初始化，生成对应的合约数据，加载历史数据等操作
	virtual DiaData * OnData(DiaDriverData * driver); //
	virtual DiaData * OnTag(DiaDriverData * driver);  //pbx

public:
	Bear3BackStrokeHandler();
	virtual ~Bear3BackStrokeHandler();

private:
	void checkKline(DiaDriverData * driver);

	void checkSellBackStroke(DiaDriverData * driver);
	void checkBuyBackStroke(DiaDriverData * driver);

	E15_Queue *   kline_list;	//
	E15_K_Item * k_tail;

	Bear3Cpoint cpoint;

	struct
	{
		long long value;
		long param;
	}pbx[3];

	E15_StockDataUUID cur_uuid;
	int pbx_init;

	int pbx_dir;	//方向
	long long pbx_cross;	//穿越时的价格
	long cross_index;
	long long kavg;	//K线平均振幅

	struct
	{
		E15_K_Item * ref;
		E15_StockDataUUID uuid;
	}sell,buy;

	DiaTag tag;

	int pbx_6_14;//上下关系
};

#endif
