#include <stdio.h>

#include "segments_handler.h"

static DiaTypeInfo l_info = {DiaDrawType_Tag,0,0,-1,1};

E15_dia_plugin_API const DiaTypeInfo * GetDiaTypeInfo()
{
	return &l_info;
}

TwistBi::TwistBi()
{

	type = 0;
	date = 0;
	seq = 0;
	price = 0;
	top_bottom = 0;
}

TwistBi::~TwistBi()
{
}

// ----------------------------------------------------------
SegmentsKline::SegmentsKline()
{
	raw.high = 0;
	raw.low = 0;

	standar.high = 0;
	standar.low = 0;

}

SegmentsKline::~SegmentsKline()
{
}

int SegmentsKline::CalcContain(SegmentsKline * raw,int direct)
{
	if( standar.high > raw->raw.high )
	{
		if( standar.low > raw->raw.low )
			return 0;
		//后向包含,this 包含了raw
		b2 = raw->b2;
		if( direct > 0 ) //向上包含
			standar.low = raw->raw.low;
		else
			standar.high = raw->raw.high;
		return 1;
	}

	if(standar.low < raw->raw.low  )
	{
		if( standar.high < raw->raw.high )
			return 0; //非包含关系

		standar.high = raw->raw.high;
		if( direct > 0 )
			standar.low = raw->raw.low;
		else
			standar.high = raw->raw.high;
		return 1;
	}

	//raw 包含了 this	//前向包含
	b1 = raw->b1;
	b2 = raw->b2;
	if( direct > 0 )
		standar.high = raw->raw.high;
	else
		standar.low = raw->raw.low;

	//应该对两根原始K线的显示做处理 后续再说

	return -1;
}


void TwistSegmentsHandler::Init(E15_ContractInfo *ins,DiaType * driver,DiaType * self,DiaHistoryNeed * history) //初始化，加载历史数据等操作
{

}


TwistBi * TwistSegmentsHandler::FindStart(const DiaData * data)
{
	if( m_segments_s )
		return m_segments_s;

	int cnt = m_bi_list->Count();
	if (cnt < 5 )
		return 0;

	TwistBi * bi1 = 0;
	TwistBi * bi2 = 0;
	TwistBi * bi3 = 0;
	TwistBi * bi4 = 0;

	bi1 = (TwistBi*)m_bi_list->Head(0);
	bi2 = (TwistBi*)bi1->Next();
	bi3 = (TwistBi*)bi2->Next();
	bi4 = (TwistBi*)bi3->Next();

	if( bi1->type < 0 ) //底分型，向上笔的起点
	{
		if( bi3->price < bi1->price )
		{
			delete bi1;
			return 0;
		}

		if( bi4->price >= bi2->price)
			m_segments_p = bi4;
		else
			m_segments_p = bi2;
	}
	else
	{
		if( bi3->price > bi1->price ) //顶分型
		{
			delete bi1;
			return 0;
		}
		if( bi4->price <= bi2->price)
			m_segments_p = bi4;
		else
			m_segments_p = bi2;
	}

	m_segments_s = bi1;

	m_segments_s->top_bottom = 0;

	//E15_Debug::Printf(0,"线段起点:%u\n",m_segments_s->seq);

	if( m_segments_p == bi2)
	{//比较特殊，生成标准序列2
		//3,4
		Normalizing2(bi4);
	}

	return m_segments_s;
}

int   TwistSegmentsHandler::Normalizing2(TwistBi * bi2)
{
	if( bi2->type != m_segments_p->type )
		return 0;

	TwistBi * bi1 = (TwistBi *)bi2->Pre();
	if( !bi2 )
		return 0;

	SegmentsKline * kline = new SegmentsKline;
	m_kline_list2->PutTail(kline);

	kline->b1 = bi1;
	kline->b2 = bi2;

	if( bi1->type > 0 )
	{
		kline->raw.high = bi1->price;
		kline->raw.low = bi2->price;
	}
	else
	{
		kline->raw.high = bi2->price;
		kline->raw.low = bi1->price;
	}

	kline->standar.high = kline->raw.high;
	kline->standar.low = kline->raw.low;

	SegmentsKline * pre = (SegmentsKline *)kline->Pre();

	if( !pre )
		return 1;

	if( pre->CalcContain(kline,m_segments_p->type < 0 ) )
	{
		delete kline;
		return 0;
	}
	return 1;//产生了新的K线
}

int TwistSegmentsHandler::NeedCheck(const DiaTagBase * tag,int tag_mod)
{
	TwistBi * bi = 0;
	if( tag_mod == 0)
	{
		//删除
		bi = (TwistBi*)m_bi_list->Tail(0);
		if( !bi )
			return 0;

		while(bi)
		{
			if( bi->date < tag->_date)
				return 0;

			if( bi->date == tag->_date)
			{
				if( bi->seq < tag->_seq )
					return 0;

				if( bi->seq == tag->_seq )
				{
					delete bi;
					return 0;
				}
			}

			bi = (TwistBi*)bi->Pre();
		}

		return 0; //目前只可能删除最后一个
	}
	if( tag_mod != 1 )
		return 0; //目前不可能为别的

	//新增
	bi = new TwistBi;
	bi->date = tag->_date;
	bi->seq = tag->_seq;
	bi->price = tag->_value;
	bi->type = tag->_type;

	m_bi_list->PutTail(bi);
	bi = (TwistBi*)bi->Pre();
	if( bi == m_last_bi ) //避免不稳定的笔影响
		return 0;

	m_last_bi = bi;
	return 1;
}


//MarketDataItem * TwistSegmentsHandler::doParams(MarketDataItem * data,MarketAnalyseTagBase * tag,int tag_mod)
DiaData * TwistSegmentsHandler::OnTag(DiaDriverData * driver)
{
	//需要处理的是笔标签
	/*
	 1、确定一个起点
	 2、假设一个破坏点（线段终点）
	 3、初始化标准序列为K线，进行合并处理
	 4、在标准序列K线中找到顶底分型。
	 */

	if( !NeedCheck(&driver->tag->base,driver->mod) )
		return 0;

	TwistBi * bi = 0;
	if( !FindStart(driver->data) ) //确定第一笔位置
		return 0;

	//找到笔破坏点,并假定为可能的线段终点
	int c = m_bi_list->Count();
	if( c < 6 )
		return 0; //最后一个点为待定的笔，可能有笔的扩展，暂时不用，等新的反向笔出来了再用

	//从m_segments_s开始的标准序列
	//Normalizing( m_last_bi);

	if( IsPriceBreak() )
	{ //创新高/低，参考点后移，同时清空反向序列
		m_kline_list2->RemoveAll();
		return 0; //价格创新高/新低，参考点变动
	}

	//没有创新高/低

	//m_segments_p,m_segments_p->Next()有2种情况，1是发生了跳空，2是发生了笔破坏

	int type = 0;
	//if( !m_segments_s->top_bottom ) //起点未确认的情况下,默认假定为跳空情况。
	{
		//检查是否出现顶底分型
		if( !Normalizing2( m_last_bi) )
			return 0;

		type = IsTopBottom2();
		if( !type )
			return 0;

		//E15_Debug::Printf(0,"%u IsTopBottom :%d\n",m_segments_p->seq,type);

		if( type  == m_segments_p->type )
			return 0;

		//m_segments_s <-->m_segments_p 被确认
	}

	if( !m_segments_s->top_bottom )
	{
		m_tag->base._date = m_segments_s->date;
		m_tag->base._seq = m_segments_s->seq;
		m_tag->base._state = 0;
		m_tag->base._param = 0;
		m_tag->base._type = m_segments_s->type;
		m_tag->base._value = m_segments_s->price;
		m_tag->base._state = 2;//已完成
		TrigerNotify(driver,m_tag,1);//新增
		m_segments_s->top_bottom = 1;
	}

	m_tag->base._date = m_segments_p->date;
	m_tag->base._seq = m_segments_p->seq;
	m_tag->base._state = 0;
	m_tag->base._param = 0;
	m_tag->base._type = m_segments_p->type;
	m_tag->base._value = m_segments_p->price;

	m_tag->base._state = 2;//已完成
	TrigerNotify(driver,m_tag,1);//新增

	m_segments_s = m_segments_p;
	m_segments_p = m_segments_e;
	m_segments_s->top_bottom = 1;

	m_kline_list1->RemoveAll();
	m_kline_list2->RemoveAll();
	//从m_segments_p开始，重建特征序列2
	{
		bi = (TwistBi*)m_segments_p->Next();
		if( bi )
			bi = (TwistBi*)bi->Next();

		while(bi)
		{
			Normalizing2(bi);
			bi = (TwistBi*)bi->Next();
		}
	}

	//清理不需要的笔数据
	bi = (TwistBi*)m_bi_list->Head(0);
	while( bi != m_segments_s) //起点前的笔数据不在需要，清理内存
	{
		delete bi;
		bi = (TwistBi*)m_bi_list->Head(0);
		if( !bi )
			break;
	}

	return 0;
}



int TwistSegmentsHandler::IsTopBottom2()
{
	if( m_kline_list2->Count() < 3 )
		return 0;
	//需要生成底分型

	SegmentsKline * right = (SegmentsKline *)m_kline_list2->Tail(0);
	SegmentsKline * middle = (SegmentsKline *)right->Pre();
	SegmentsKline * left = (SegmentsKline *)middle->Pre();

	if( m_segments_p->type > 0 )
	{
		if( !is_bottom_point(left,middle,right))
			return 0;

		//形成底
		m_segments_e = middle->b1;
		m_segments_e->top_bottom = -1;
		return -1;

	}
	if( !is_top_point(left,middle,right))
		return 0;

	m_segments_e = middle->b1;
	m_segments_e->top_bottom = 1;


	return 1;
}

TwistSegmentsHandler::TwistSegmentsHandler()
{
	m_tag = new DiaTag();
	m_bi_list = new E15_Queue(0,0); //原始笔序列

	m_kline_list1 = new E15_Queue(0,0);
	m_kline_list2 = new E15_Queue(0,0);

	m_segments_s = 0; //线段起点
	m_segments_e = 0; //线段终点
	m_last_bi = 0;
	m_segments_p = 0;


}

TwistSegmentsHandler::~TwistSegmentsHandler()
{
	delete m_bi_list;
	delete m_kline_list1;
	delete m_kline_list2;
	delete m_tag ;
	m_last_bi = 0;
}

void TwistSegmentsHandler::Reset()
{
	m_bi_list->RemoveAll();
	m_segments_s = 0; //线段起点
	m_segments_e = 0; //线段终点
	m_last_bi = 0;

	m_segments_p = 0;

}


DiaHandler * CreateDiaHandler()
{
	return new TwistSegmentsHandler;
}


int is_top_point(SegmentsKline * left, SegmentsKline *middle,SegmentsKline * right)
{
	if (middle->standar.high <= left->standar.high)
		return 0;
	if (middle->standar.high <= right->standar.high)
		return 0;

	if (middle->standar.low <= left->standar.low)
		return 0;
	if (middle->standar.low <= right->standar.low)
		return 0;

	return 1;
}

int is_bottom_point(SegmentsKline * left, SegmentsKline *middle,SegmentsKline * right)
{
	if (middle->standar.high >= left->standar.high)
		return 0;
	if (middle->standar.high >= right->standar.high)
		return 0;

	if (middle->standar.low >= left->standar.low)
		return 0;
	if (middle->standar.low >= right->standar.low)
		return 0;

	return -1;
}




int TwistSegmentsHandler::IsPriceBreak() //价格创新高新低
{
	if( m_last_bi->type != m_segments_p->type )
		return 0;

	if( m_segments_p->type > 0 ) //下降趋势，看是否创新低
	{
		if ( m_last_bi->price < m_segments_p->price )
			return 0;
	}
	else
	{
		if ( m_last_bi->price > m_segments_p->price )
			return 0;
	}
	m_segments_p = m_last_bi;//参考点后移
	m_segments_p->top_bottom = 0;

	return 1;
}

