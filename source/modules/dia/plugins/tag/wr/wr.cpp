#include "E15_debug.h"
#include "E15_system.h"

#include "wr.h"

static DiaTypeInfo l_info = {DiaDrawType_Attach2,100,0,3,1};

E15_dia_plugin_API const DiaTypeInfo * GetDiaTypeInfo()
{
	return &l_info;
}

/*
WR指标的计算主要是利用分析周期内的最高价、最低价及周期结束的收盘价等
　　三者之间的关系展开的。以日威廉指标为例，其计算公式为：
　　W%R=（Hn—C）÷（Hn—Ln）×100
　　其中：C为计算日的收盘价，Ln为N周期内的最低价，Hn为N周期内的最高价，
　　公式中的N为选定的计算时间参数，一般为4或14。
　　以计算周期为14日为例，其计算过程如下：
　　W%R（14日）=（H14—C）÷（H14—L14）×100
　　其中，C为第14天的收盘价，H14为14日内的最高价，L14为14日内的最低价。
　　威廉指标是表示当天的收盘价在过去一段时间里的全部价格范围内所处的相对
　　位置，因此，计算出的W%R值位于0——100之间。越接近0值，表明目前的价
　　位越接近过去14日内的最高价；越接近100值，表明目前的价位越接近过去14
　　日内的最高低，从这点出发，对于威廉指标的研判可能比较更容易理解。
　　由于计算方法的不同，威廉指标的刻度在有些书中与随机指标W%R和相对强弱指
　　标RSI一样，顺序是一样的，即上界为100、下界为0。而在我国沪深股市通用
　　的股市分析软件（钱龙、分析家等分析软件系统）中，W%R的刻度与RSI的刻度
　　相反。为方便投资者，这里介绍的W%R的刻度与钱龙（分析家）软件相一致，即
　　上界为0、下界为100。
　　另外，和其他指标的计算一样，由于选用的计算周期的不同，W%R指标也包括日
　　W%R指标、周W%R指标、月W%R指标和年W%R指标以及分钟W%R指标等各种类型。
　　经常被用于股市研判的是日W%R指标和周W%R指标。虽然它们的计算时的取值有
　　所不同，但基本的计算方法一样。
*/

class WR_ValItem : public E15_Object
{
public:
	long long top;
	long long bottom;
};

void WR_Handler::Init(E15_ContractInfo *ins,DiaType * dt,DiaType * tt,DiaHistoryNeed * history)
{
	wr_param = tt->param;
	if( wr_param < 4 )
		wr_param = 4;
	m_cache.Init( wr_param );

}

DiaData * WR_Handler::OnData(DiaDriverData * driver)
{
	DiaKlineData * kline = (DiaKlineData *)driver->data;
	int mode = 1;
	WR_ValItem * del = 0;

	do
	{
		if( !m_last )
		{
			top = kline->kdata.max_item.price;
			bottom = kline->kdata.min_item.price;
			break;
		}
		if( kline->kdata.max_item.price > top  )
			top = kline->kdata.max_item.price;
		if( kline->kdata.min_item.price < bottom  )
			bottom = kline->kdata.min_item.price;

	}while(0);

	m_last = new WR_ValItem();
	m_last->top = kline->kdata.max_item.price;
	m_last->bottom = kline->kdata.min_item.price;

	del = (WR_ValItem *)m_cache.Put(m_last);
	do
	{
		if( !del )
			break;
		if( del->top < top && del->bottom > bottom )
			break;
		//需要重新计算最大最小值
		top = kline->kdata.max_item.price;
		bottom = kline->kdata.min_item.price;
		int i;
		for( i=0; i< wr_param; i++ )
		{
			WR_ValItem * item = (WR_ValItem *)m_cache.Peek(i);
			if( item )
			{
				if( item->top > top )
					top = item->top;
				if( item->bottom < bottom )
					bottom = item->bottom;
			}
		}
	}while(0);

	delete del;

	if( top <= bottom )
		return 0;

	m_tag->base.uuid = driver->data->base.uuid;
	//m_tag->base._value = 100.0 *(top - kline->kdata.close_item.price ) / (top - bottom);
	m_tag->base._value = 100.0 *(kline->kdata.close_item.price - bottom) / (top - bottom); //保持与文华一致
	TrigerNotify(driver,m_tag,mode);
	return 0;
}


WR_Handler::WR_Handler()
{
	pre_close = 0;
	m_last = 0;

	m_tag = new DiaTag();

	m_tag->base._seq = -1;
	m_tag->base._date = 0;
	m_tag->base._state = 2;
	m_tag->base._state = 2;

	wr_param = 4;
	top = 0;
	bottom = 0;
}

WR_Handler::~WR_Handler()
{
	delete m_tag;
}

void WR_Handler::Reset()
{
    m_last = 0;
    m_cache.Clear();
	top = 0;
	bottom = 0;

}

DiaHandler * CreateDiaHandler()
{
    return new WR_Handler;
}

