#include "../kavg/kline_average.h"

#include "E15_debug.h"
#include "E15_system.h"

static DiaTypeInfo l_info = {DiaDrawType_Tag,0,0,3,1};

E15_dia_plugin_API const DiaTypeInfo * GetDiaTypeInfo()
{
	return &l_info;
}


void KAverageTag::DumpPrivate(E15_String * buffer) const//继承对象的数据输出
{
	buffer->Memcat((const char *)&trend,sizeof(trend));
}

KAverageTag::KAverageTag()
{
	trend.trend = 0;
	trend.accelerate = 0;	//加速度
	trend.gradient = 0; //斜率
	trend.top_value = 0;//极值（对于有0轴的数据）
	trend.area = 0; //面积
}

KAverageTag::~KAverageTag()
{

}

class KAV_HistoryItem : public E15_Object
{
public:
	__int64 price;

};

void K_AverageHandler::Init(E15_ContractInfo *ins,DiaType * dt,DiaType * tt,DiaHistoryNeed * history)
{
	history->data_cnt = tt->param+1;
	m_cache.Init(tt->param);
}

DiaData * K_AverageHandler::OnData(DiaDriverData * driver)
{
	int mode = 1;
//	MarketDataType * dt = DataType();
	KAV_HistoryItem * del = 0;
	if(m_last && m_tag->base.uuid == driver->data->base.uuid )
    {
		//修正上一个标记即可,最新K线节点还没完全到点,之前的价格无效
		total_price -= m_last->price;
		m_last->price = driver->data->base._value;
		mode = 2; //
    }
	else
    {
		m_tag->base.uuid = driver->data->base.uuid;

		m_last = new KAV_HistoryItem();
		m_last->price = driver->data->base._value;
		del = (KAV_HistoryItem *)m_cache.Put(m_last);

		if( del )
		{
			total_price -= del->price;
			delete del;
		}
    }

	m_tag->base._value = driver->data->base._value;
	total_price += driver->data->base._value;

	if( m_cache.Count() == 0 )
		return 0;

	double avg = total_price;
	avg /= m_cache.Count();

	if( mode == 1 )
	{
		m_tag3[0] = m_tag3[1];
		m_tag3[1] = m_tag3[2];

		m_trend = m_tag->trend;
	}
	m_tag3[2] = avg;

	if( m_tag3[2] == m_tag3[1] )
	{
		m_tag->trend.trend = m_trend.trend;
	}
	else if( m_tag3[2] > m_tag3[1] )
	{
		if( m_tag3[1] < m_tag3[0] )
			m_tag->trend.trend = 1;
		else
			m_tag->trend.trend = m_trend.trend+1;
	}
	else
	{
		if( m_tag3[1] > m_tag3[0] )
			m_tag->trend.trend = -1;
		else
			m_tag->trend.trend = m_trend.trend - 1;
	}

	m_tag->trend.accelerate = m_tag3[2] + m_tag3[0] - (m_tag3[1] << 1 );
	m_tag->trend.gradient =  ( m_tag3[2] - m_tag3[0] )/2;

	m_tag->base._value = avg;


	TrigerNotify(driver,m_tag,mode);

	return 0;
}


K_AverageHandler::K_AverageHandler()
{
	total_price = 0;
	m_last = 0;

	m_tag = new KAverageTag();

	m_tag->base._seq = -1;
	m_tag->base._date = 0;
	m_tag->base._state = 2;
	m_trend.trend = 0;
	m_trend.accelerate = 0;	//加速度
	m_trend.gradient = 0; //斜率
	m_trend.top_value = 0;//极值（对于有0轴的数据）
	m_trend.area = 0; //面积

	//m_cache = new E15_Queue(0,0);

	m_tag3[0] = 0;
	m_tag3[1] = 0;
	m_tag3[2] = 0;

}

K_AverageHandler::~K_AverageHandler()
{
	delete m_tag;
}

void K_AverageHandler::Reset()
{
    total_price = 0;
    m_last = 0;
    m_cache.Clear();
}

DiaHandler * CreateDiaHandler()
{
    return new K_AverageHandler;
}

