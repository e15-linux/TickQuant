#ifndef __E15_InstrumentObj_H
#define __E15_InstrumentObj_H

#include "E15_string.h"
#include "instrument_mgr.h"

class E15_QIF_DepthData;

class E15_QIF_InstrumentObj : public E15_QIF_Instrument
{
public:
	E15_QIF_InstrumentObj();
	virtual ~E15_QIF_InstrumentObj();

	virtual E15_QIF_DepthData * Replace(E15_QIF_DepthData * data);
	virtual E15_QIF_DepthData * SetDepth(const MarketDepthData2 * depth );
	virtual E15_QIF_DepthData * SetDepth(const MarketDepthBase2 * base,const MarketDepthFix * ext);
	virtual E15_QIF_DepthData * SetDepth(const E15_String * s) ;
	virtual E15_QIF_DepthData * SetDepth(const MarketDepthFull * df);
	virtual E15_QIF_DepthData * Copy(const E15_QIF_DepthData * depth);
	virtual void SetData(void * obj,void (*del_obj)(void *));
	virtual E15_QIF_DepthData * SetSettlement(long long settlement_price);

	virtual InstrumentBaseInfo * InstrumentInfo();
	virtual ProductBaseInfo * 	 ProductInfo();
	virtual E15_Value * Dump(E15_Value * vt);

public:
	E15_String   name_str;
	E15_String   id_str;
	E15_ContractInfo info_data;
	E15_String   *nick;
	E15_String   *UnderlyingInstrID;

	MarketDepthData2	pre_tick_buffer;
	DepthDelta		tick_delta;
	void (*f_del_obj)(void *);

	void calc_ar();

	void update_delta();

	InstrumentBaseInfo baseinfo;
	E15_QIF_RateParams rate;
	E15_QIF_Margin     margin;
	E15_QIF_Charge     charge;


private:
	unsigned int SetDepthBase(const MarketDepthBase2 * base);
};


#endif
