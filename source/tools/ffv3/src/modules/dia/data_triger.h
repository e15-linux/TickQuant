#ifndef __Data_Triger_H
#define __Data_Triger_H

#include "DiaTypeMap.h"

#include "dia_base.h"

//当有新的数据产生时，写入数据库，同时发送给订阅者
class DiagramDataTriger : public DiaTriger
{
public:
	int m_index;

protected:
	virtual void OnInitFinish(E15_DiaBundle * bundle);
	void Begin(E15_DiaBundle * bundle,const DiaDataTrigerDepthInfo * tickdata,int history_flag  = 0);
	virtual void OnData(E15_DiaBundle * bundle,const DiaDataTrigerDepthInfo * tick,DiaType * dt,const DiaData * data,int mode,int history_flag);
	virtual void OnTag(E15_DiaBundle * bundle,const DiaDataTrigerDepthInfo * tick,DiaType * dt,DiaType * tt,const DiaTag * tag,int mode,int history_flag);
	void End(E15_DiaBundle * bundle,const DiaDataTrigerDepthInfo * tickdata,int history_flag);
public:
	DiagramDataTriger(int idx);
	virtual ~DiagramDataTriger();

private:
};

#endif
