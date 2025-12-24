#include "kline_e_average.h"

#include "E15_debug.h"
#include "E15_system.h"

static DiaTypeInfo l_info = {DiaDrawType_Tag,0,0,3,3};

E15_dia_plugin_API const DiaTypeInfo * GetDiaTypeInfo()
{
	return &l_info;
}


void EAverageTag::DumpPrivate(E15_String * buffer) const//继承对象的数据输出
{
	buffer->Memcat((const char *)&trend,sizeof(trend));
}

EAverageTag::EAverageTag()
{
	trend.trend = 0;
	trend.accelerate = 0;	//加速度
	trend.gradient = 0; //斜率
	trend.top_value = 0;//极值（对于有0轴的数据）
	trend.area = 0; //面积
}

EAverageTag::~EAverageTag()
{

}

void E_AverageHandler::Init(E15_ContractInfo *ins,DiaType * dt,DiaType * tt,DiaHistoryNeed * history)
{
	history->data_cnt = tt->param+1;
	k_cnt = tt->param;
	if( k_cnt < 2 )
		k_cnt = 2;
}

DiaData * E_AverageHandler::OnData(DiaDriverData * driver)
{
	int mode = 1;
	DiaKlineData * kline = (DiaKlineData *)driver->data;
	if( kline->base._state != 2 )
		return 0;

	if( m_tag->base.uuid == 0 )
	{
		m_tag->base._value_arr[0] = kline->kdata.close_item.price;
		m_tag->base._value_arr[1] = kline->kdata.max_item.price;
		m_tag->base._value_arr[2] = kline->kdata.min_item.price;
	}
	else
	{
		m_tag->base._value_arr[0] = (m_tag->base._value_arr[0] * (k_cnt -1 ) + 2 * kline->kdata.close_item.price) / (k_cnt +1);
		m_tag->base._value_arr[1] = (m_tag->base._value_arr[1] * (k_cnt -1 ) + 2 * kline->kdata.max_item.price) / (k_cnt +1);
		m_tag->base._value_arr[2] = (m_tag->base._value_arr[2] * (k_cnt -1 ) + 2 * kline->kdata.min_item.price) / (k_cnt +1);
	}

	m_tag->base.uuid = kline->base.uuid;
	TrigerNotify(driver,m_tag,1);

	return 0;
}


E_AverageHandler::E_AverageHandler()
{
	m_tag = new EAverageTag();

	m_tag->base._seq = -1;
	m_tag->base._date = 0;
	m_tag->base._state = 2;
	m_tag->base.uuid = 0;
	k_cnt = 24;
}

E_AverageHandler::~E_AverageHandler()
{
	delete m_tag;
}

void E_AverageHandler::Reset()
{
	m_tag->base._seq = -1;
	m_tag->base._date = 0;
	m_tag->base._state = 2;
	m_tag->base.uuid = 0;
}

DiaHandler * CreateDiaHandler()
{
    return new E_AverageHandler;
}

