#ifndef __Instrument_Callback_H
#define __Instrument_Callback_H


#include "E15_quote_api.h"
class E15_Dispatch;

class InstrumentCallbackHelper : public E15_InstrumentCallback
{
public:
	InstrumentCallbackHelper(E15_Dispatch * dispatch,E15_Id * id);
	virtual ~InstrumentCallbackHelper();

public:
	//合约是否忽略
	virtual void OnInstrument(E15_QIF_InstrumentInfo *) ; //获得一个完整有效的合约
	virtual void OnInstrumentFinish(unsigned int day) ; //合约列表完成

	virtual void OnInstrumentStatus(unsigned int date,unsigned int time,const char * ins,int status) ;
	virtual void OnProductStatus(unsigned int date,unsigned int time,const char * product,int status);

	virtual E15_QIF_InstrumentInfo * CreateInfo() ;
	virtual int Discard(E15_InstrumentType pt ,const char * exchange,const char * product,const char * id);

	virtual void Disable(int disable_flag );
private:
	E15_Dispatch * dispatch;
	E15_Id sender;
	E15_Id userid;

	int disable;

};

#endif
