#ifndef __PBX_H
#define __PBX_H

#include "dia_base.h"

class EPBX_Item
{
public:
    EPBX_Item();
    ~EPBX_Item();

	E15_Deque m_cache; //根据需要来缓存数据
	E15_Deque m_cache2;
	E15_Deque m_cache4;

	long long ema; //收盘价的M1日指数移动平均;
	long long ma2; //收盘价的M1*2日简单移动平均;
	long long sum_ma2;

	long long ma4; //收盘价的M1*4日简单移动平均;
	long long sum_ma4;
	long long pbx;

	long 	  pbx_param;

public:
    void Reset();
    long long OnClosePrice(long long value);

    void Init(long param);
};


#endif