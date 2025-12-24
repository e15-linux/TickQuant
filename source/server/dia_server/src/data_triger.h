#ifndef __Data_Triger_H
#define __Data_Triger_H

#include "E15_map.h"
#include "E15_queue.h"
#include "E15_zip.h"
#include "E15_server.h"

#include "E15_string_array.h"
#include "DiaTypeMap.h"

#include "stock_history.h"

#include "dia_base.h"

//当有新的数据产生时，写入数据库，同时发送给订阅者

class DiagramDataTriger : public DiaTriger
{
public:
	int m_index;

protected:
	virtual void OnInitFinish(E15_DiaBundle * bundle);

	virtual void Begin(E15_DiaBundle * bundle,const DiaDataTrigerDepthInfo * tickdata,int history_flag = 0); //新的数据到来，启动单次工作
	virtual void OnData(E15_DiaBundle * bundle,const DiaDataTrigerDepthInfo * tick,DiaType * dt,const DiaData * data,int mode,int history_flag);
	virtual void OnTag(E15_DiaBundle * bundle,const DiaDataTrigerDepthInfo * tick,DiaType * dt,DiaType * tt,const DiaTag * tag,int mode,int history_flag);
	virtual void End(E15_DiaBundle * bundle,const DiaDataTrigerDepthInfo * tickdata,int history_flag = 0); //单次数据处理完全结束

private:
	void WriteData(E15_QIF_Instrument *ins,DiaType * dt,const DiaData * data,int mode,int history_flag);
	E15_String      m_buffer;

	E15_Zip			m_zip;

public:
	DiagramDataTriger(int idx);
	virtual ~DiagramDataTriger();

private:
};

#endif
