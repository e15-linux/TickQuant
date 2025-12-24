#ifndef __Data_Module_H
#define __Data_Module_H

#include "E15_value.h"

#include "E15_map.h"
#include "E15_queue.h"
#include "E15_zip.h"
#include "E15_timer.h"
#include "E15_dispatch.h"

#include "DiaTypeMap.h"

#include "instrument_mgr.h"
#include "plugin_mgr.h"

class DiaDepthHandler;

struct DiaModuleHandleInfo
{
	unsigned int m_handler_cnt; //配置处理器数量，默认2个
	E15_Dispatch   		**m_dispatch;
	DiaDepthHandler 	**m_handler;
	int is_running;
};

class DiaModuleImp : public DiaModule
{
public:
	DiaModuleImp();
	virtual ~DiaModuleImp();

	virtual int Init(const char * dia_json,int thread_cnt = 0);//通过服务器发送的json串来生成数据，不用本地配置文件
	virtual int Init(int thread_cnt = 0,const char * path = nullptr,const char * ini = 0);//ini为配置类型，0默认为default
	virtual int Init(E15_Value * dia,int thread_cnt = 0);
	virtual void Reset(E15_DiaBundle * bundle);

	virtual void Start();
	virtual void Stop();

	virtual E15_String * DiaInfo();

	virtual void MapDriver(DiaTypeMap * t);

	virtual void AddType(DiaTypeMap * t);

	virtual void RemoveData(const char * cls_name,const char * name,long param);
	virtual void RemoveTag(const char * cls_name,const char * name,long param) ;

	virtual void InitInstrument(E15_DiaBundle * bundle);
	//原始数据，需要加工
	virtual void OnTick(E15_DiaBundle * bundle,const char * id,const MarketDepthFull * depth,int history_flag = 0);
	virtual void OnTick(E15_DiaBundle * bundle,E15_String *& depth,int history_flag = 0);			//depth内容为标准的传输tick格式(Id[32Byte]+ MarketDepthData2)
	virtual void OnHistoryBar(E15_DiaBundle * bundle,E15_String *& bar,DiaType * type,int first = 0);		//历史分钟K线数据

	void doRemoveTag(DiaType * tag);

	virtual void OnZipTick(E15_DiaBundle * bundle,E15_String *& depth,int zipMethod,int history_flag = 1) ;			//depth内容为标准的传输tick格式(Id[32Byte]+ MarketDepthData2)

	virtual void OnZipHistoryBar(E15_DiaBundle * bundle,E15_String *& bar,DiaType * type,int zipMethod,int first = 0) ;		//历史分钟K线数据

	virtual void InitDrawType(DiaTypeMap * m);
	virtual void OnInstrumentStatus(E15_DiaBundle * bundle,const char * id,TradeStatus * status);
	virtual void OnTick(E15_DiaBundle * bundle,const char * id,E15_DepthMinBlock *& depth,int history_flag);
private:

	void InitPluginIni(const char * path , const char * ini);
	void InitPluginJson(const char * json_data,long len);
	int InitHandler(int handler_cnt);

	DiaTypeMap 	m_dia;
	E15_String m_dia_info;

	DiaModuleHandleInfo m_handlers;
	DiaPluginMgr plugins;
	E15_Value    json; //把配置转换为json格式信息
	int running;
};

#endif
