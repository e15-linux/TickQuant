#ifndef __Dia_Pri_H
#define __Dia_Pri_H

#include "dia_base.h"
class DiaFactoryHelper;

/*class E15_dia_base_API DiaHandlerDriver
{
public:
	DiaType * driver;
	E15_Queue 	* children;

public:
	DiaHandlerDriver();
	virtual ~DiaHandlerDriver();
};*/


class DiaDriverDataHelper : public  DiaDriverData
{
public:
	DiaFactoryHelper * fh;
	E15_DiaBundle * bundle;

public:
	DiaDriverDataHelper();
	virtual ~DiaDriverDataHelper();
};

class InstrumentDiaInfo
{
public:
	InstrumentDiaInfo();
	virtual ~InstrumentDiaInfo();

	virtual void Reset();
	virtual void Init(E15_ContractInfo * info);

	DiaDriverDataHelper dd;
	//E15_StockDataUUID latest[5];//tick最新
	E15_StockDataUUID latest;//tick最新
	E15_StockDataUUID first[5];	//各级别

	//DiaData
	DiaHandler ** 	handlers;
	unsigned int cnt;

	E15_String * depth_buffer;
	MarketDepthFull full_depth_buffer;
	MarketDepthMinuteInfo minute;
	const MarketDepthFull * full_depth;
};

void del_InstrumentDiaInfo(void * );

class DiaFactoryHelper;

class DiaHandlerPrivate
{
public:
	void CallBarHandler(DiaHandler * handler,InstrumentDiaInfo * info,DiaKlineData *k,DiaType * dt);
	void CallDataHandler(DiaHandler * handler,InstrumentDiaInfo * info,const DiaData * data,DiaType * dt);
	void CallTagHandler(DiaHandler * handler,InstrumentDiaInfo * info,const DiaData * data,const DiaTag * tag,DiaType * dt,DiaType * tt,int mode);

	void CallStatusHandler(DiaHandler * handler,InstrumentDiaInfo * info,const TradeStatus * status,DiaType * dt);

	void CallSubHandler(DiaHandler * handler,InstrumentDiaInfo * info,const DiaData * dd,const DiaData * data,DiaType * dt);
	void CallSubHandler(DiaHandler * handler,InstrumentDiaInfo * info,const DiaData * dd,const DiaTag * tag,DiaType * dt);

	DiaType * dt_driver;
	DiaType * dt_self;

	DiaType notify;

	E15_StockDataUUID  seq;
	E15_StockDataUUID cur;

	E15_Ini * pIni;
	E15_Lock * pLock;

};

class DiaPluginMgr;

typedef  struct DiaFactoryData
{
	DiaTypeMap * 	dia;
	DiaType    *    raw;
	DiaPluginMgr	*plugins;
}DiaFactoryData;

class DiaItemGroup
{
public:
	DiaItem * tags[10];
	DiaItemGroup * next;

public:
	DiaItemGroup()
	{
		int i;
		for( i=0; i< 10; i++ )
		{
			tags[i] = 0;
		}
		next = 0;
	}
	~DiaItemGroup()
	{
		// int i;
		// for( i=0; i< 10; i++ )
		// {
		// 	delete tags[i];
		// }
		delete next;
	}
};



class DiaItemObj : public DiaItem
{
public:
	virtual DiaItem * GetTag(DiaType * tt,long long uuid);
	virtual DiaItem * PeekTag(unsigned int tag_type);
	virtual void RemoveTag(unsigned int tag_type);
	virtual DiaTradeItem * InsertTrade(  DiaTradeItem * ti );
	virtual DiaMarkInfoItem * OnMarkInfo( DiaMarkInfo * info,E15_Value *& v);
	virtual DiaItem * Dup() const ;
public:
	DiaItemObj();
	virtual ~DiaItemObj();
private:
	DiaItemGroup  * tags;
};



class E15_DiaBundleObj : public E15_DiaBundle //策略运行时，信号触发，合约与策略对象的关联
{
private:
	void (*del_func)(void *);
public:
	virtual void SetData(void * data,void (*del_func)(void *));

	E15_DiaBundleObj();
	virtual ~E15_DiaBundleObj();
};

#endif
