#include <string.h>

#include "E15_ProductObj.h"

void E15_QIF_ProductObj::Init()
{

}

extern unsigned int * g_minute_map_data[24];

E15_QIF_ProductObj::E15_QIF_ProductObj()
{
	instruments = new E15_Queue(0,0);
	memset(&base,0,sizeof(base) );

	memset(&margin,0,sizeof(margin));
	memset(&charge,0,sizeof(charge));
	rate_buffer.margin = &margin;
	rate_buffer.charge = &charge;

	rate = &rate_buffer;

	is_trading = 0;
	time_status_id.uuid = 0;
	base.id = "";
	base.name = "";
	base.exchange = "";
	base.type = E15_InstrumentType_UnKnown;

	base.Multiple =1;
	base.magnification = 10000;
	base.price_tick = 1;

	base.exchange_type = Exchange_UNKNOWN;
	base.trade_time.open_time   = 210000;
	base.trade_time.close_time  = 150000;
	base.trade_time.moning_open =  90000;
	base.trade_time.night_close = 230000;
	base.minutes_map = g_minute_map_data;

	dominant.day_time.uuid = 0;
	dominant.tradeDay = 0;
	dominant.ins[0] = 0;	//主力
	dominant.ins[1] = 0;	//次主力

	id = 0;
	uuid.id = 0;
	update_flag = 0;

	depth_time.uuid = 0;
	depth_trade_day = 0;
	depth_cnt = 0;

	latest.iTurnover = 0;
	latest.iVolume = 0;

	f_del_obj = 0;
	data = 0;
	master = 0;
}

E15_QIF_ProductObj::~E15_QIF_ProductObj()
{
	delete master;
	delete instruments;

	if( f_del_obj && user_obj )
		f_del_obj(user_obj);
}

void E15_QIF_ProductObj::Each(int (*pf)(E15_QIF_Instrument * ins,void * obj),void * callback_obj)
{
	pf( master ,callback_obj);
	instruments->each( (int (*)(E15_Object *,void *))pf, callback_obj);
}

E15_Value * E15_QIF_ProductObj::Dump(E15_Value * t)
{
	E15_Value * ret = t->ValueS(base.id);
	if( ret )
		return ret;
	ret = t->InsertS(base.id);

	E15_Value * pi = ret->InsertS("pi");

	pi->SetSS("n", base.name);
	pi->SetSS("ex", base.exchange);
	pi->SetSS("p", base.id);
	pi->SetSI("et", base.market);
	pi->SetSI("t", base.price_tick);
	pi->SetSI("M", base.Multiple);
	pi->SetSI("pt",base.type); //产品类型
	pi->SetSI("m",base.magnification); //放大系数
	pi->SetSI("r",base.rounded); //产品类型
	pi->SetSI("mday",dominant.tradeDay); //主力计算日期（交易日）
	pi->SetSI("to",base.trade_time.open_time);
	pi->SetSI("tc",base.trade_time.close_time);
	pi->SetSI("tm",base.trade_time.moning_open);
	pi->SetSI("tn",base.trade_time.night_close);

	ret->InsertS("ins");

	return ret;
}

void E15_QIF_ProductObj::SetData(void * obj,void (*del_obj)(void *))
{
	f_del_obj = del_obj;
	data = obj;
}

unsigned int E15_QIF_ProductObj::Minute(unsigned int ms)
{
    unsigned int hour = ms / 10000000;
    unsigned int minute_ret = (ms - ms % 100000) / 1000;

	if( !base.minutes_map )
		base.minutes_map = g_minute_map_data;

    if( !base.minutes_map[hour])
        return minute_ret;

    unsigned int minute_index = (minute_ret / 100) % 100;
    if( minute_index > 59 )
        return minute_ret;
    return base.minutes_map[hour][minute_index];
}