#ifndef __E15_InstrumentCache_H
#define __E15_InstrumentCache_H

#include "E15_ini.h"
#include "instrument_mgr.h"

struct import_params;

struct CalcMasterSlaveAssistData
{
	E15_Queue * sort_q;
	void (*onchange)(E15_QIF_Product *,E15_ProductDominant * old,void * );
	void * params;
	int (*Compare)(E15_QIF_Instrument * ins1, E15_QIF_Instrument * ins2,void * param);
	int force;
};

class E15_InstrumentCacheObj : public E15_InstrumentCache
{
public:
	E15_InstrumentCacheObj();
	virtual ~E15_InstrumentCacheObj();

	virtual void Init(const char * ini) ;
	virtual void RemoveAll() ;
	virtual void RemoveInstrument(const char * id) ;
	virtual void RemoveProduct(const char * id) ;

public:
	virtual E15_QIF_Instrument * PeekInstrument(const char * id);
	virtual E15_QIF_Product * PeekProduct(const char * id);


	virtual int Discard(const InstrumentBaseInfo * info,const ProductBaseInfo * product);
	virtual E15_QIF_Product * InitProduct(const ProductBaseInfo * product) ;
	virtual E15_QIF_Instrument * CheckInstrument(const InstrumentBaseInfo * info,const ProductBaseInfo * product);

	virtual E15_Queue * ReSort(unsigned int trading_day); //重新排序，返回过期的合约列表

	virtual void Each( int (*)(E15_QIF_Instrument * ins,void * obj),void * callback_obj );
	virtual void Each( int (*)(E15_QIF_Product * p,void * obj),void * callback_obj );

	virtual E15_QIF_Instrument * Import(E15_QIF_Product * p,const char * id,E15_Value * v);

	virtual void Import(E15_Value * t,E15_InstrumentImportCallback * cb = 0);
	virtual void Dump(E15_Value * t,E15_InstrumentImportCallback * filter) ;
	virtual void Dump(E15_Value * t,E15_QIF_Instrument * ins);

	virtual void PrintDominant();
	virtual int UpdateDominant( void (*onchange)(E15_QIF_Product * ,E15_ProductDominant * old,void * ) = 0 ,void * params = 0,int force = 0) ;

	virtual void PrintInstrument();

	virtual void InitArbitrage(const char * arbitrage,int (*)(E15_QIF_Instrument * ins,void * obj),void * callback_obj);
	virtual void DumpArbitrage(E15_Value * t);

	virtual E15_QIF_Product * ImportProduct(const char * pid,E15_Value * v);
private:
	int CalcMasterSlave(E15_QIF_Product * product,CalcMasterSlaveAssistData * assist);

	void RemoveExpiredIns(E15_Queue * q,unsigned int trading_day); //清理过期合约
	void Dump(E15_Value * t,E15_QIF_Product * p,E15_InstrumentImportCallback * filter);
	const char * GetProductName(const ProductBaseInfo * pinfo,int force = 0);
	E15_Queue * 	m_expired; //过期的合约
	char m_type_limit[256];
	E15_Ini ini; //产品合约限制 (某些合约和产品不需要的情况)
	int filter_mode; //合约过滤模式（0：不过滤，1：白名单，2：黑名单）

	int nick_id;

	E15_QIF_Product * doInitProduct(const ProductBaseInfo * pinfo,int force = 0);
	E15_QIF_Instrument * doCheckInstrument(const InstrumentBaseInfo * info,const ProductBaseInfo * pinfo,int force = 0);

	void InitArbitragePP(E15_Ini * ar,int (*)(E15_QIF_Instrument * ins,void * obj),void * callback_obj);
	void InitArbitragePP_Item(E15_Ini * ar,int (*)(E15_QIF_Instrument * ins,void * obj),void * callback_obj);

	//隔月套
	void InitArbitrageP(E15_Ini * ar,int (*)(E15_QIF_Instrument * ins,void * obj),void * callback_obj);
	void InitArbitrageP_Item(const char * pid,int diff,int (*)(E15_QIF_Instrument * ins,void * obj),void * callback_obj);

	void InitArbitragePM(E15_Ini * ar,int (*)(E15_QIF_Instrument * ins,void * obj),void * callback_obj);
	void InitArbitragePM_Item(const char * pid,const char * ml,int (*)(E15_QIF_Instrument * ins,void * obj),void * callback_obj);
	void InitArbitragePM_ItemOnce(E15_QIF_Product * p,E15_QIF_Instrument * ia,E15_QIF_Instrument * ib,int (*)(E15_QIF_Instrument * ins,void * obj),void * callback_obj);

public:
	E15_QIF_Instrument * Import(E15_QIF_Product * product,const char * id,E15_Value * v,import_params * p);

private:
	struct 
	{
		unsigned int product;
		unsigned int instrument;
	}uuid_seq;

};


int Call_Instrument_Compare(E15_QIF_InstrumentRef * obj1, E15_QIF_InstrumentRef * obj2,CalcMasterSlaveAssistData * p);

#endif
