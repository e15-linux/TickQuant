#ifndef __Bi_Handler_H
#define __Bi_Handler_H

#include <string.h>

#include "E15_debug.h"
#include "E15_value.h"
#include "dia_base.h"


class TwistBiTag : public DiaTag
{
public:
	virtual void DumpPrivate(E15_String * buffer) const; //继承对象的数据输出
	DiaBi  bi;
	long long price_h;
	long long uuid_h;

	long long price_l;
	long long uuid_l;

	long long value_raw;

	long long uuid_r; //右

	long long value_raw2;
public:
	TwistBiTag();
	virtual ~TwistBiTag();
};

//缠论合并K线
class TwistKline : public DiaData
{
public:
		__int64 price_max;
		__int64 price_min;
		__int64 diff;
		__int64 dea;
		short red_blue;

		//记录前第3笔的uuid,用来确保两笔之间距离满足要求
		union
		{
			struct
			{
				unsigned int m_pre4_seq;
				unsigned int m_pre4_date;
			};
			long long m_pre4_uuid;
		};

		int CalcContain(DiaKlineData * raw,int direct);

		__int64 raw_max;
		__int64 raw_min;
public:
		TwistKline();
    virtual ~TwistKline();
};



class TwistBiHandler : public DiaHandler
{
public:
	virtual void Reset();
	virtual void Init(E15_ContractInfo *ins,DiaType * driver,DiaType * self,DiaHistoryNeed * history); //初始化，生成对应的合约数据，加载历史数据等操作
	virtual DiaData * OnData(DiaDriverData * driver);

public:
	TwistBiHandler();
	virtual ~TwistBiHandler();

private:

	E15_Queue *   m_klines; //笔的配对
	TwistKline		*right;
	int m_direct; 					//当前包含关系的方向

	TwistBiTag * m_tag;

	E15_Queue * m_uuid_list; //最近3K线的UUID
	union
	{
		struct
		{
			unsigned int m_latest_seq;
			unsigned int m_laste_date;
		};
		unsigned long long m_latest_uuid;
	};
};

int ContainerKline(TwistKline * twist,DiaKlineData * raw);

int is_top_point(TwistKline * left,TwistKline *middle,TwistKline * right);
int is_bottom_point(TwistKline * left,TwistKline *middle,TwistKline * right);


#endif

