#ifndef __E15_ArbitrageObj_H
#define __E15_ArbitrageObj_H

#include "instrument_mgr.h"

class E15_QIF_ArbitrageObj : public E15_QIF_Arbitrage
{
public:
	virtual void Init(E15_QIF_Instrument * ar,E15_QIF_Instrument * a,E15_QIF_Instrument * b);
	virtual void SetArbitrage(E15_QIF_Instrument * ar);
	virtual void SetFirst(E15_QIF_Instrument * a);
	virtual void SetSecond(E15_QIF_Instrument * b);

	virtual void SetCallback(void (*ondepth)(E15_QIF_Instrument * ins,void * obj),void * obj );
	virtual void OnDepth(E15_QIF_Instrument * ins);
public:
	E15_QIF_ArbitrageObj();
	virtual ~E15_QIF_ArbitrageObj();

public:
	short init_ok;
	E15_StockDataUUID uuid;	//上一个上报行情的uuid
	long long price;		//上一个上报行情的uuid
	void (*on_depth)(E15_QIF_Instrument * ins,void * obj);
	void * cb_obj;
};

#endif
