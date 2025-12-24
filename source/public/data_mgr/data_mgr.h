#ifndef __Data_Mgr_H
#define __Data_Mgr_H

#include "E15_map.h"
#include "E15_queue.h"
#include "E15_string_array.h"
#include "E15_value.h"
#include "E15_thread.h"

#include "instrument_mgr.h"

#include "stock_data.h"
#include "DiaTypeMap.h"


class DiagramTag
{
public:
	DiaTagBase base;	//基本数据
	E15_String *pri;						//扩展数据，根据类型而不同

public:
	DiagramTag();
	~DiagramTag();

private:
	friend class DiagramDataFactory;
};

class DiagramDataItem : public E15_QueueItem
{
public:
	DiaDataBase base;	//基本数据
	E15_String 						*pri;	//扩展数据，根据类型而不同

	DiagramTag * PeekTag(int index);

public:
	DiagramDataItem(int tag_cnt);
	virtual ~DiagramDataItem();
    E15_Queue *		m_buys;		//buy买卖点

private:
	DiagramTag ** tags;
	int			  tag_cnt;


	friend class HistoryStoreHelper;
	friend class DiagramDataFactory;
	friend class DiagramDataHandler;

};

class DiagramDataHandler ;
class DiagramDataFactory
{
public:
	DiagramDataFactory( );
	~DiagramDataFactory();
	void Init(DiaTypeMap * dm ); //数据描述信息
	void Reset(); //清理数据，避免内存占用太多
public:
	DiagramDataHandler * GetDataHandler(int index);

	int OnData(const MarketDepthFull * depth,int mode,int index,E15_String * vt); 	//网络实时发送的数据
	int OnTag(const MarketDepthFull * depth,int mode,int data_index,int tag_index,E15_String * vt);		//网络实时发送的数据
    	//int onBuy(unsigned int data_index,order_instruction* base);//网络实时买卖点
	int LoadHistoryData(HistoryRequest * req,const char * data,unsigned int len,int index ,int more_data);//加载历史数据
	int LoadHistoryTag(HistoryRequest * req,const char * data,unsigned int len,int index,int parent_index ,int more_data);//加载历史数据

	int LoadCacheData(const char * data,unsigned int len,int index ,int block_size);//加载最新缓存数据
	int LoadCacheTag(const char * data,unsigned int len,int index,int parent_index ,int block_size);//加载最新缓存数据

	E15_ContractInfo 		*m_info;
	int OnData(const MarketDepthFull * depth,int mode,int index,DiaDataBase * base,const char * ext_data,int len); 	//网络实时发送的数据
	int OnTag(const MarketDepthFull * depth,int mode,int data_index,int tag_index,DiaTagBase * base,const char * ext_data,int len);		//网络实时发送的数据


private:
	E15_Queue * 	m_data;


	friend int factory_on_data(DiaType * desc, DiaType * parent,DiagramDataFactory * factory);
	friend class HistoryStoreHelper;
};

class E15_Zip;
class DiagramHanlderParam;
//保留最新的部分数据以及需要显示的完整数据，其余部分存放在磁盘动态加载，避免内存需求过高
class DiagramDataHandler : public E15_QueueItem
{
public:

	int GetTagCount();

	DiaType * GetDataType();
	DiaType * GetTagType(int index);
	DiagramDataItem * PeekDataItem(int offset);

	E15_Queue * PeekData();
	E15_Queue *	PeekSub();
	E15_Queue *	GetSub();

	void BuildHistoryReq(E15_String * req); //请求的历史数据格式

	DiaType * DataType();

	int SaveData(E15_Zip * zip);
	int SaveTag(int index,E15_Zip * zip);

private:
	DiagramDataItem * FindData(unsigned int  date,unsigned int seq);


private:
	E15_Queue * 	m_data; 	//待显示绘制数据
	E15_Queue *		m_sub;		//tag的类型描述

	DiaType * m_dt;

	unsigned int m_cache_date;
	unsigned int m_cache_seq;


public:
	short						m_history_over; //当没有更多历史数据时
	unsigned int 		ext_len; //扩展数据长度

	DiagramDataHandler();
	virtual ~DiagramDataHandler();

	friend class DiagramDataFactory;
	friend int factory_on_tag(DiaType * desc,DiaType * parent, DiagramDataHandler * h);
	friend int factory_on_data(DiaType * desc,DiaType * parent, DiagramDataFactory * factory);
	friend int handler_diagram_item(E15_Key * key,E15_Value * info,DiagramHanlderParam * p);
	friend class HistoryStoreHelper;
};


//--------------------------------------------------------------------

class DiagramDataMgrParams
{
public:
	DiagramDataMgrParams(){};
	virtual ~DiagramDataMgrParams(){};
};

class DiagramDataMgr;

class DiagramUpdateRef : public E15_QueueItem
{
public:
	DiagramDataMgr * stock;
public:
	DiagramUpdateRef(DiagramDataMgr * s){stock = s;}
	virtual ~DiagramUpdateRef(){};
};

class DiagramDataMgr
{
public:
	E15_ContractInfo 		*info;		//合约信息
	DiagramDataFactory 		*factory;    //数据工厂

	DiagramDataMgrParams * m_params;

	E15_Value  m_vt;
	MarketDepthData2 * depth;

	E15_Lock lock;

	int dirty;

	E15_DiaBundle * bundle;
	int dia_init;

	double speed;
	long volume;

	void CreateFactory();


public:
	DiagramDataMgr(int create_factory  );
	virtual ~DiagramDataMgr();
};


DiagramDataMgr * DiagramDataMgr_PeekData(int market,const char * id); //仅仅查找是否存在

void Diagram_doFlush(unsigned long );
void DiagramDataMgr_RemoveAll();

extern DiaTypeMap g_data_tag_info;

#endif
