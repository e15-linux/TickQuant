#include <string.h>

#include "E15_dispatch.h"
#include "instrument_callback.h"
#include "broker_msg.h"

class InstrumentInfoObj : public E15_QIF_InstrumentInfo
{
public:
	InstrumentInfoObj()
	{
		memset(&info,0,sizeof(info) );
		memset(&base,0,sizeof(base) );
		memset(&pro,0,sizeof(pro) );
		// E15_QIF_RateParams rate;
		// E15_QIF_Margin     margin;
		// E15_QIF_Charge     charge;
		memset(&margin,0,sizeof(margin));
		memset(&charge,0,sizeof(charge));
		rate.margin = &margin;
		rate.charge = &charge;

		info.base = &base;
		base.rate = &rate;
		info.product = &pro;

		pro.exchange = e.c_str();
		base.id = i.c_str() ;
		base.name = n.c_str();
		pro.id = p.c_str();
		base.UnderlyingInstrID = ui.c_str();
	}
	virtual ~InstrumentInfoObj() {};
public:
	virtual void Init(const char * exchange,const char * product,const char * id,const char * name,const char * UnderlyingInstrID)
	{
		e.Strcpy(exchange);
		p.Strcpy(product);
		i.Strcpy(id);
		n.Strcpy(name);
		ui.Strcpy(UnderlyingInstrID);

		pro.exchange = e.c_str();
		base.id = i.c_str() ;
		pro.name = n.c_str();
		pro.id = p.c_str();
		base.name = pro.name;
		base.UnderlyingInstrID = ui.c_str();
	}

	virtual InstrumentBaseInfo * InstrumentInfo()
	{
		return &base;
	}
	virtual ProductBaseInfo * ProductInfo()
	{
		return &pro;
	}

private:
	E15_String e;
	E15_String p;
	E15_String i;
	E15_String n;
	E15_String pn;
	E15_String ui;//UnderlyingInstrID


	InstrumentBaseInfo base;
	ProductBaseInfo 	pro;
	E15_QIF_RateParams rate;
	E15_QIF_Margin     margin;
	E15_QIF_Charge     charge;
	// memset(&margin,0,sizeof(margin));
	// memset(&charge,0,sizeof(charge));
	// rate.margin = &margin;
	// rate.charge = &charge;
};

InstrumentCallbackHelper::InstrumentCallbackHelper(E15_Dispatch * dp,E15_Id *id)
{
	sender.l = 0;
	sender.h = E15_Broker_Msg_Category_Instrument;
	userid.id = id->id;

	dispatch = dp;

	disable = 0;
}

InstrumentCallbackHelper::~InstrumentCallbackHelper()
{

}

void InstrumentCallbackHelper::OnInstrumentStatus(unsigned int date,unsigned int time,const char * ins,int status)
{
	if( disable )
		return ;
	E15_String * s = new E15_String;
	s->Write(date);
	s->Write(time);
	s->Strcat(ins);
	dispatch->Push(&sender, &userid, E15_Broker_Instrument_Msg_InsStatus, status, s);
}

void InstrumentCallbackHelper::OnProductStatus(unsigned int date,unsigned int time,const char * product,int status)
{
	if( disable )
		return ;
	E15_String * s = new E15_String;
	s->Write(date);
	s->Write(time);
	s->Strcat(product);
	dispatch->Push(&sender, &userid, E15_Broker_Instrument_Msg_ProductStatus, status, s);
}

void InstrumentCallbackHelper::OnInstrument(E15_QIF_InstrumentInfo * info)  //获得一个完整有效的合约
{
	dispatch->Push(&sender, &userid, E15_Broker_Instrument_Msg_Info, 0, info, 1);
}

void InstrumentCallbackHelper::OnInstrumentFinish(unsigned int day) //合约列表完成
{
	dispatch->Push(&sender, &userid, E15_Broker_Instrument_Msg_Finish, day, 0, 0);
}

E15_QIF_InstrumentInfo * InstrumentCallbackHelper::CreateInfo()
{
	if( disable )
		return 0;

	return new InstrumentInfoObj;
}

int InstrumentCallbackHelper::Discard(E15_InstrumentType pt ,const char * exchange,const char * product,const char * id)
{
	if( disable )
		return 1;
	InstrumentBaseInfo base;
	ProductBaseInfo 	pro;
	E15_ContractInfo info;

	info.base = &base;
	info.product = &pro;
	pro.minutes_map = 0;
	pro.type_e = pt;
	pro.exchange = exchange;
	pro.id = product;
	base.id = id;
	base.UnderlyingInstrID = 0;

	return dispatch->Send(&sender, &userid, E15_Broker_Instrument_Msg_CheckDiscard, 0, (E15_Object *)&info, 0);
}

void InstrumentCallbackHelper::Disable(int flag)
{
	disable = flag;
}
