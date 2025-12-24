#ifndef __Strategy_Handler_H
#define __Strategy_Handler_H

#include "E15_zip.h"
#include "E15_tree.h"
#include "E15_dispatch.h"
#include "E15_strategy.h"


class E15_StrategyPythonSupport;
class E15_StrategyModuleEvent;
class E15_StrategyModule;

struct StrategyHandler_ZipDepthCallbackData;
class InstrumentStrategyInfoRef;
class E15_ProductInsStatusEvt;

class StrategyHandler : public E15_DispatchHandler
{
public:
	StrategyHandler(E15_StrategyModule * module ,const char * path ,int thd_index,E15_Dispatch * dp);
	virtual ~StrategyHandler();
	virtual long OnMessage(E15_Msg * msg);

private:
	long OnUserEvent(E15_Msg * msg);
	long OnInitInstrument(	E15_StrategyModuleEvent * hp);//初始化合约
	long OnReInitInstrument(	E15_StrategyModuleEvent * hp);

	long OnTick(E15_Msg * msg,E15_StrategyModuleEvent * hp);//tick行情
	long OnZipTick(E15_Msg * msg,E15_StrategyModuleEvent * hp);
	long OnZipTick2(E15_Msg * msg,E15_StrategyModuleEvent * hp);
	long OnDia(E15_Msg * msg,E15_StrategyModuleEvent * hp);//图表数据
	long OnDiaGroup(E15_Msg * msg,E15_StrategyModuleEvent * hp);//图表数据集合

	long OnRemoveInstrument(E15_StrategyModuleEvent * e);
	long OnDomainChange(E15_StrategyModuleEvent * e);
	long doEnable(E15_StrategyModuleEvent * e,int flag);

	long OnMinBlock(E15_Msg * msg,E15_StrategyModuleEvent * hp);//tick行情,以分钟为组

	void CheckBusy(E15_Msg * msg,InstrumentStrategyInfoRef * ref);

	void doProductStatus(E15_ProductInsStatusEvt * e);
	void doInstrumentStatus(E15_ProductInsStatusEvt * e);

	E15_Zip  m_unzip;
	E15_String m_unzip_buffer;
	E15_Value m_vt;

	E15_Queue * m_data;
	E15_Queue * m_old;

	E15_InstrumentCache * cache;//用来存放合约
	E15_QIF_DepthData * depth_cache;
	E15_StrategyModule * module;

private:
	//交易时间管理
	E15_Tree m_tree;
	E15_Queue * m_ranges;
	StrategyCancelLimit cancel_limit;
	void InitLimit(const char * path);

	E15_Queue * limit_group;
	StrategyTradeTimeInfo limit_default;
	TradeTimeRange		  time_default;

	E15_StockDataUUID time_stamp;
	
	int thread_index;
	E15_Dispatch * dp;

	E15_String temp_str;
	int busy_status;
public:
	void doTickOnce(StrategyHandler_ZipDepthCallbackData * cb,const char *ins_id,const MarketDepthFull * depth);

};


#endif
