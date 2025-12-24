#ifndef __top_bottom_H
#define __top_bottom_H

#include "dia_base.h"

class E15_K_Item : public E15_QueueItem
{
public:
	DiaDataBase base;
	DiaKline    kline;
	unsigned long kindex;
public:
	E15_K_Item();
	virtual ~E15_K_Item();
};

class E15_K_TopBottom : public E15_QueueItem
{
public:
	//E15_K_Item * k;
	E15_StockDataUUID uuid;
	int type; //-1 || 1

	long long value;
	long long ref_val;
	long long height; //距离前后一笔的高度

	unsigned long kindex; //用于计算偏移量
public:
	E15_K_TopBottom();
	virtual ~E15_K_TopBottom();
};

#endif
