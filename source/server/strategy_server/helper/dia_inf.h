#ifndef __Dia_Inf_H
#define __Dia_Inf_H

#include "dia_base.h"

class E15_StockModuleBundle;

class StrategyDiaTriger : public DiaTriger
{
public:

	virtual void OnInitFinish(E15_DiaBundle * bundle) ;
	virtual void Begin(E15_DiaBundle * bundle,const DiaDataTrigerDepthInfo * tickdata,int history_flag) ; //新的数据到来，启动单次工作
	virtual void OnData(E15_DiaBundle * bundle,const DiaDataTrigerDepthInfo * tick,DiaType * dt,const DiaData * data,int mode,int history_flag) ;
	virtual void OnTag(E15_DiaBundle * bundle,const DiaDataTrigerDepthInfo * tick,DiaType * dt,DiaType * tt,const DiaTag * tag,int mode,int history_flag) ;
	virtual void End(E15_DiaBundle * bundle,const DiaDataTrigerDepthInfo * tickdata,int history_flag) ; //单次数据处理完全结束

public:
	StrategyDiaTriger(E15_StockModuleBundle * _strategy);
	virtual ~StrategyDiaTriger();

private:
	E15_StockModuleBundle * modules;

};

#endif
