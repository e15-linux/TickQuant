#ifndef __top_bottom_H
#define __top_bottom_H

#include "dia_base.h"

class E15_K_Item : public E15_QueueItem
{
public:
	DiaDataBase base;
	DiaKline    kline;
	unsigned long kindex;

	long long pbx4;
	long long pbx14;
public:
	E15_K_Item();
	virtual ~E15_K_Item();
};


class E15_K_TopBottom : public E15_QueueItem
{
public:
	E15_StockDataUUID uuid;
	int type; //-1 || 1
	int left;
	int right;
	long long value;
	long long ref_val;
	long long height;
	unsigned long kindex;

	void Copy(const E15_K_TopBottom * src);

public:
	E15_K_TopBottom();
	virtual ~E15_K_TopBottom();
};

#endif
