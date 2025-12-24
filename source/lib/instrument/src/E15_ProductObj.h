#ifndef __E15_ProductObj_H
#define __E15_ProductObj_H

#include "E15_string.h"

#include "instrument_mgr.h"


class E15_QIF_ProductObj : public E15_QIF_Product
{
public:
	virtual void Init() ;
	virtual void Each(int (*)(E15_QIF_Instrument * ins,void * obj),void * callback_obj);
	virtual E15_Value * Dump(E15_Value * vt);
	virtual void SetData(void * obj,void (*del_obj)(void *));
	virtual unsigned int Minute(unsigned int ms) ;
public:
	E15_QIF_ProductObj();
	virtual ~E15_QIF_ProductObj();

	E15_String name_str;


	E15_String exchange_str;
	E15_QIF_RateParams rate_buffer;
	E15_QIF_Margin     margin;
	E15_QIF_Charge     charge;

	E15_String callback;

	E15_String sdk_exchange_ext;

	void (*f_del_obj)(void *);
};


#endif
