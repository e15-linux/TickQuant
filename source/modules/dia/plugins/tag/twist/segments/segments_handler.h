#ifndef __TwistSeg_Handler_H
#define __TwistSeg_Handler_H

#include <string.h>

#include "dia_base.h"

class TwistBi : public E15_QueueItem
{
public:
	unsigned int date;
	unsigned int seq;
	__int64 price;
	short   type; //1,顶，-1底，0无效
	short   top_bottom;
public:
	TwistBi();
	virtual ~TwistBi();
};

class SegmentsKline : public E15_QueueItem
{
public:
	union
	{
	__int64 high; //价格高点
	__int64 low;  //价格低点
	}raw,standar; //原始，标准化

	TwistBi * b1;
	TwistBi * b2;
	int CalcContain(SegmentsKline * bi,int direct);

public:
	SegmentsKline();
	virtual ~SegmentsKline();
};


class TwistSegmentsHandler : public DiaHandler
{
public:
	virtual DiaData * OnTag(DiaDriverData * driver);
public:
	TwistSegmentsHandler();
	virtual ~TwistSegmentsHandler();

	virtual void Reset();

	virtual void Init(E15_ContractInfo *ins,DiaType * driver,DiaType * self,DiaHistoryNeed * history); //初始化，加载历史数据等操作

private:
	TwistBi * FindStart(const DiaData * data);
	//int   Normalizing(TwistBi * bi);
	int   Normalizing2(TwistBi * bi);
	int IsTopBottom();

	int IsTopBottom2();

	int IsBiBreak();
	int NeedCheck(const DiaTagBase * tag,int tag_mod);

	int IsPriceBreak(); //价格创新高新低

	DiaData * doParams(DiaDriverData * driver,int tag_mod);
private:

	E15_Queue *   m_bi_list; 		//原始笔序列
	E15_Queue *   m_kline_list1; //标准特征序列1 待确认线段的特征序列
	E15_Queue *   m_kline_list2; //标准特征序列2，破坏线段的特征序列


	TwistBi * m_segments_s; //线段起点
	TwistBi * m_segments_e; //终结前一个线段的顶底
	TwistBi * m_segments_p; //线段待定的终点
	DiaTag * m_tag;

	TwistBi * m_last_bi;




};

int ContainerKline(SegmentsKline * twist,SegmentsKline * raw);

int is_top_point(SegmentsKline * left,SegmentsKline *middle,SegmentsKline * right);
int is_bottom_point(SegmentsKline * left,SegmentsKline *middle,SegmentsKline * right);


#endif

