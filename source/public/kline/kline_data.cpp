#include "kline_data.h"


StrategyKlineInfo::StrategyKlineInfo()
{
	type = 0;
}

StrategyKlineInfo::~StrategyKlineInfo()
{

};


StrategyKlineAvg::StrategyKlineAvg()
{
	del_flag = 0;
}

StrategyKlineAvg::~StrategyKlineAvg()
{
	latest.data.Clear(del_flag);
	pre.data.Clear(del_flag);
}

void StrategyKlineAvg::Init(int cnt,int del)
{
	del_flag = del;

	latest.data.Init(cnt);
	pre.data.Init(cnt);

	latest.Amplitude = 0;
	latest.volume = 0;
	latest.AvgA = 0;
	latest.AvgV = 0;
	latest.RedV = 0;
	latest.GreenV = 0;

	pre.Amplitude = 0;
	pre.volume = 0;
	pre.AvgA = 0;
	pre.AvgV = 0;
	pre.RedV = 0;
	pre.GreenV = 0;

}

inline StrategyKlineInfo * doUpdate(StrategyKlineAvg::AvgInfo * avg,StrategyKlineInfo * info)
{
	avg->Amplitude += info->Amplitude;
	avg->volume += info->vol;
	if( info->type > 0 )
		avg->RedV += info->vol;
	else
		avg->GreenV +=info->vol;

	StrategyKlineInfo * ret = (StrategyKlineInfo *)avg->data.Put(info);

	if( ret )
	{
		avg->Amplitude -= ret->Amplitude;
		avg->volume -= ret->vol;

		if( ret->type > 0 )
			avg->RedV -= ret->vol;
		else
			avg->GreenV -= ret->vol;
	}

	avg->AvgA = avg->Amplitude / avg->data.Count();
	avg->AvgV = avg->volume / avg->data.Count();

	return ret;
}

StrategyKlineInfo * StrategyKlineAvg::Update(StrategyKlineInfo * info)
{
	StrategyKlineInfo * ret = doUpdate(&latest,info);

	if( ret )
	{
		info = doUpdate(&pre,ret);
		if( ret == info )
			return 0;

		return info;
	}

	return doUpdate(&pre,info);

}

void StrategyKlineAvg::Clear()
{
	latest.data.Clear(del_flag);
	pre.data.Clear(del_flag);
}

