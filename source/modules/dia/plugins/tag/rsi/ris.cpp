#include "E15_debug.h"
#include "E15_system.h"

#include "rsi.h"

static DiaTypeInfo l_info = {DiaDrawType_Attach2,100,0,3,1};

E15_dia_plugin_API const DiaTypeInfo * GetDiaTypeInfo()
{
	return &l_info;
}

/*
相对强弱指标RSI是用以计测市场供需关系和买卖力道的方法及指标。
计算公式：
N日RSI =N日内收盘涨幅的平均值/(N日内收盘涨幅均值+N日内收盘跌幅均值) ×100

RSI=100-[100/(1+RS)]
其中 RS=14天内收市价bai上涨数之和的平du均值/14天内收市价下跌数之和的平均值
*/

class RSI_ValItem : public E15_Object
{
public:
	__int64 price;
	long long delta;
	int type;

};

void RsiHandler::Init(E15_ContractInfo *ins,DiaType * dt,DiaType * tt,DiaHistoryNeed * history)
{
	rsi_param = tt->param;
	if( rsi_param < 4 )
		rsi_param = 4;
}

DiaData * RsiHandler::OnData(DiaDriverData * driver)
{
	int mode = 1;
	int type = 0;
	long long delta = 0;
	DiaKlineData * kline = (DiaKlineData *)driver->data;
	do
	{
		if( !m_last )
		{
			m_last = new RSI_ValItem();
			m_last->price = kline->kdata.close_item.price;
			m_last->delta = delta;
			m_last->type = type;
			return 0;
		}
		if( kline->kdata.close_item.price >= m_last->price )
		{
			type = 1;
			delta = kline->kdata.close_item.price - m_last->price;
			if( sum_red < 0 )
				sum_red = delta ;
			else
			{
				sum_red = (sum_red * (rsi_param - 1) + 2*delta)/(rsi_param + 1);
			}
		}
		else
		{
			type = -1;
			delta = m_last->price - kline->kdata.close_item.price;
			sum_red = (sum_red * (rsi_param - 1) )/(rsi_param + 1);
		}
		if( sum_total < 0 )
			sum_total = delta ;
		else
			sum_total = (sum_total * (rsi_param - 1) + 2*delta) / (rsi_param + 1);
	}while(0);

	m_last->price = kline->kdata.close_item.price;
	m_last->delta = delta;
	m_last->type = type;

	m_tag->base.uuid = driver->data->base.uuid;
	if( sum_total == 0 )
	{
		m_tag->base._value = 100;
	}
	else if( sum_red == 0 )
		m_tag->base._value = 0;
	else
	{
		m_tag->base._value = (100.0 * sum_red) / sum_total;
	}

	if( m_tag->base._value > 100 )
	{
		E15_Debug::Printf(0,"rsi error %d\n",m_tag->base._value);
	}
	TrigerNotify(driver,m_tag,mode);
	return 0;
}

RsiHandler::RsiHandler()
{
	pre_close = 0;
	m_last = 0;

	m_tag = new DiaTag();

	m_tag->base._seq = -1;
	m_tag->base._date = 0;
	m_tag->base._state = 2;

	rsi_param = 4;
	sum_red = -1;
	sum_total = -1;
}

RsiHandler::~RsiHandler()
{
	delete m_tag;
	delete m_last;
}

void RsiHandler::Reset()
{
	delete m_last;
    m_last = 0;
	sum_red = -1;
	sum_total = -1;

}

DiaHandler * CreateDiaHandler()
{
    return new RsiHandler;
}

