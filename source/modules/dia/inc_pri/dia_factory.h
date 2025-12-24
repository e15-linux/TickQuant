#ifndef __Dia_Factory_H
#define __Dia_Factory_H

#include "E15_string.h"
#include "E15_map.h"

#include "E15_queue.h"

#include "dia_pri.h"

#include "plugin_mgr.h"
#include "DiaTypeMap.h"

struct tick_handler_param
{
	E15_DiaBundle * bundle;
	DiaType * raw;
	DiaData   rawdata;
	const DiaData * root;
	DiaType * min1;
	const TradeStatus * status;

	DiaDataTrigerDepthInfo depth;
};

class E15_dia_base_API DiaFactoryHelper : public DiaOnHistoryData
{
public:
	DiaFactoryHelper(DiaPluginMgr * plugins);
    virtual ~DiaFactoryHelper();

	virtual void Reset() ;
//	virtual void LoadPlugins(const char * plugin_list_ini);
	virtual void InitHandler( DiaTypeMap * dia_list); //对应的处理器

	virtual void RemoveData(const char * cls_name,const char * name,long param);
	virtual void RemoveTag(const char * cls_name,const char * name,long param);

	//每个合约在处理行情前都需要初始化
	virtual void Init4Instrument(E15_DiaBundle * bundle); //初始化合约数据
	//原始数据，需要加工
	virtual void OnTick(E15_DiaBundle * bundle,const MarketDepthFull * tickdata,int history_flag = 0);
	//为方便加载历史数据
	virtual void OnHistory(E15_DiaBundle * bundle,const MarketDepthFull * tickdata);
	virtual void OnHistory(E15_DiaBundle * bundle,const DiaKlineData * k,DiaType * dt);//历史分钟K线数据

	virtual void OnTradeStatus(E15_DiaBundle * bundle,const TradeStatus * status);

	virtual void OnTick(E15_DiaBundle * bundle,const E15_DepthMinBlock * min_block,int history_flag = 0);

public:
	DiaFactoryData m_data;
	long history_bar_need;
    DiaTypeMap m_dia;

    DiaType * bar_type[6]; 		//5种基本数据的类型
    DiaType	  bar_type_dt[6];	//

    E15_StockDataUUID day_time;
    void MapBarType();
private:

    E15_String tempstr;
	MarketDepthMinuteInfo minute;
    MarketDepthFull m_tick;//历史数据加载时，模拟一个
    tick_handler_param m_tickP;
	
    DiaType bar_min;
};


#endif
