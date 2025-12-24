#ifndef __Product_Bundle_H
#define __Product_Bundle_H

#include "E15_queue.h"

#include "E15_strategy.h"

class ProductBundle : public E15_QueueItem
{
public:
	E15_StrategyProductGroup group;
	E15_Strategy_ProductGroupInfo info;
	E15_StrategyPuginGroupInfo   vol;

	struct
	{
		int group;	//组内限制
		int ins;	//单合约限制
	}trade_limit;//裸头寸限制

public:
	ProductBundle();
	virtual ~ProductBundle();
};

class ProductBundleRef : public E15_QueueItem
{
public:
	ProductBundle * bundle;
	unsigned int 	vol;
	unsigned int 	index;

public:
	ProductBundleRef();
	virtual ~ProductBundleRef();
};

class ProductParams : public E15_QueueItem
{
public:
	E15_Value * json;
	ProductParams()
	{
		json = new E15_Value;
	}
	virtual ~ProductParams()
	{
		delete json;
	}
};

#endif

