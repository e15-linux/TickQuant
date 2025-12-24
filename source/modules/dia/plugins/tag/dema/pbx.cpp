#include "pbx.h"

class EPBX_ValItem : public E15_Object
{
public:
	long long price;
};

EPBX_Item::EPBX_Item()
{
	Reset();
    pbx_param = 0;
}

EPBX_Item::~EPBX_Item()
{

}

void EPBX_Item::Reset()
{
	ema = 0;
    sum_ma2 = 0;
    sum_ma4 = 0;
    m_cache.Clear();
    m_cache2.Clear();
    m_cache4.Clear();
}


/*
(1).公式:
//EMA(N)=2*X/(N+1)+(N-1)*EMA(N-1)/(N+1) //指数移动平均
 *
 *
　　1.EPBX1=(收盘价的M1日指数移动平均+收盘价的M1*2日简单移动平均+收盘价的M1*4日简单移动平均)/3;
　　2.EPBX2=(收盘价的M2日指数移动平均+收盘价的M2*2日简单移动平均+收盘价的M2*4日简单移动平均)/3;
　　3.EPBX3=(收盘价的M3日指数移动平均+收盘价的M3*2日简单移动平均+收盘价的M3*4日简单移动平均)/3;
　　4.EPBX4=(收盘价的M4日指数移动平均+收盘价的M4*2日简单移动平均+收盘价的M4*4日简单移动平均)/3;
　　5.EPBX5=(收盘价的M5日指数移动平均+收盘价的M5*2日简单移动平均+收盘价的M5*4日简单移动平均)/3;
　　6.EPBX6=(收盘价的M6日指数移动平均+收盘价的M6*2日简单移动平均+收盘价的M6*4日简单移动平均)/3.
　　(2).参数:
　　M1=4,M2=6,M3=9,M4=13,M5=18,M6=24.
　　(3).原理：
　　瀑布线是用于判断股价运行趋势的技术指标，因运行时呈瀑布状而得名，属于均线类指标。瀑布线的真正名称叫做非线性加权移动平均线，是由均线系统优化而来。瀑布线由六条非线性加权移动平均线组成，每条平均线分别代表着不同时间周期的股价成本状况，方便进行对比分析。
　　瀑布线是一种中线指标,一般用来研究股价的中期走势,与普通均线系统相比,它具有反应速度快,给出的买卖点明确的特点,并能过滤掉盘中主力震仓洗盘或下跌行情中的小幅反弹,可直观有效地把握住大盘和个股的运动趋势,是判断大势和个股运行趋势颇为有效的均线系统.
　　瀑布线的优点还在于其不会类似其他指标那样频繁发出信号.瀑布线的买卖信号出现并不多,如果瀑布线给出了买入或卖出信号,只要按照其应用原则去做,就一定 会取得较好的投资收益.在趋势明显的上涨或下跌趋势中,瀑布线能给出明确的买卖点和持仓信号,是把握波段行情的利器.它不仅适用于平衡市的操作,更适用于 趋势明显中应用.
*/


long long EPBX_Item::OnClosePrice(long long value)
{
	int mode = 1;
	EPBX_ValItem * del = 0;
	//首先计算ma2
	//再计算ma4
	//计算ema
	//计算pbx
	sum_ma2 += value;
    EPBX_ValItem * v = new EPBX_ValItem;
    v->price = value;

	del = (EPBX_ValItem *)m_cache2.Put(v);
	do
	{
		if( !del )
			break;
		sum_ma2 -= del->price;
		//传递到ma4
		sum_ma4 += del->price;
		del = (EPBX_ValItem *)m_cache4.Put(del);
		if( !del )
			break;
		sum_ma4 -= del->price;
		delete del;
	}while(0);

	if( ema == 0 )
		ema = value;

	double avg_ma2 = sum_ma2;
	avg_ma2 /= m_cache2.Count();

	double avg_ma4 = sum_ma2 + sum_ma4;
	avg_ma4 /= (m_cache2.Count() + m_cache4.Count() );

	ema = 2*value + (pbx_param -1)*ema;
	ema /= (pbx_param+1);

	pbx = (ema + avg_ma2 + avg_ma4 ) / 3;

    return pbx;
}

void EPBX_Item::Init(long param)
{
    pbx_param = param;
	m_cache.Init( pbx_param );
	m_cache2.Init(pbx_param * 2);
	m_cache4.Init(pbx_param * 2);
}