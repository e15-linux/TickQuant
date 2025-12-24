#ifdef Enable_StrategyMACD

#include "macd.h"

StrategyMACDInfo::StrategyMACDInfo()
{
	type = 0;
	diff = 0;
	dea = 0;
	topk_max = 0;
	topk_min = 0;
	k_left = 0;
	k_right = 0;
	dea_right = 0;
	cnt = 0;
}

StrategyMACDInfo::~StrategyMACDInfo()
{
}


StrategyMACD_Mgr::StrategyMACD_Mgr()
{
	macd = new StrategyMACDInfo;
	tri = new E15_Queue(0,0);

	tri->PutTail(macd);
}

StrategyMACD_Mgr::~StrategyMACD_Mgr()
{
	delete macd;
	delete tri;
}

StrategyMACDInfo * StrategyMACD_Mgr::GetLatest()
{
	return (StrategyMACDInfo *)macd->Pre();
}

void StrategyMACD_Mgr::InitCurrent(MarketAnalyseKline * kdata)
{
	macd->dea_right = kdata->dea;
	macd->dea = kdata->dea;
	macd->diff = kdata->diff;
	macd->topk_max = kdata->max_item.price;
	macd->topk_min = kdata->min_item.price;

	if( kdata->bar > 0 )
	{
		macd->type = 1;
		macd->k_left = kdata->min_item.price;
	}
	else if( kdata->bar < 0 )
	{
		macd->type = -1;
		macd->k_left = kdata->max_item.price;
	}

	macd->cnt = 1;

}

StrategyMACDInfo * StrategyMACD_Mgr::Update(MarketAnalyseKline * kdata)
{
	if( macd->type == 0 )
	{
		InitCurrent(kdata);
		return 0;
	}

	return doUpdate(kdata);
}

StrategyMACDInfo * StrategyMACD_Mgr::doUpdate(MarketAnalyseKline * kdata)
{
	do
	{
		if( macd->type > 0 && kdata->bar > 0 )
			break;
		if( macd->type < 0 && kdata->bar < 0 )
			break;

		//反向了，前一个macd已经完成
		StrategyMACDInfo * ret = macd;
		macd = new StrategyMACDInfo;
		tri->PutTail(macd);
		InitCurrent(kdata);

		if( tri->Count() > 7 )
			delete tri->Head(0);

		return ret;
	}while(0);


	if( macd->type > 0 )
	{
		//同向
		macd->k_right = kdata->min_item.price;
		macd->dea_right = kdata->dea;

		if( kdata->diff > macd->diff )
		{
			macd->diff = kdata->diff;
			macd->topk_max = kdata->max_item.price;
			macd->topk_min = kdata->min_item.price;
		}
		if( kdata->dea > macd->dea )
			macd->dea = kdata->dea;
	}
	else
	{
		macd->k_right = kdata->max_item.price;
		macd->dea_right = kdata->dea;

		if( kdata->diff < macd->diff )
		{
			macd->diff = kdata->diff;
			macd->topk_max = kdata->max_item.price;
			macd->topk_min = kdata->min_item.price;
		}
		if( kdata->dea < macd->dea )
			macd->dea = kdata->dea;
	}

	macd->cnt++;
	return 0;
}


#endif
