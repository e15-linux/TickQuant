#include <string.h>
#include "kavg_tri.h"

static DiaTypeInfo l_info = {DiaDrawType_Tag,0,0,3,1};

const DiaTypeInfo * GetDiaTypeInfo()
{
	return &l_info;
}

void KAvgTriangleTag::DumpPrivate(E15_String * buffer) const//继承对象的数据输出
{
	buffer->Memcat((const char *)&triangle,sizeof(triangle));
}

const char * KAvgTriangleTag::GetPrivate(long * len) const
{
	if( len )
		*len = sizeof(triangle);
	return (const char * )&triangle;
}

KAvgTriangleTag::KAvgTriangleTag()
{
	memset(&triangle,0,sizeof(triangle) );
}

KAvgTriangleTag::~KAvgTriangleTag()
{

}

void KAvgTriangleHandler::Init(E15_ContractInfo *ins,DiaType * driver,DiaType * self,DiaHistoryNeed * history) //初始化，加载历史数据等操作
{
	m_up->base._param = self->param;
}

void KAvgTriangleHandler::CheckUp(DiaDriverData * driver,DiaKlineData * kline,const DiaTag * tag)
{
	if ( !m_up->triangle.left.uuid )
	{
		if( (kline->kdata.max_item.price >= tag->base._value ) && (kline->kdata.min_item.price <= (tag->base._value+driver->ins->product->price_tick)) )
		{
			m_up->triangle.left.uuid = kline->base.uuid;
			m_up->triangle.left.avg = tag->base._value;
			m_up->triangle.left.dea = kline->kdata.dea;

			m_up->triangle.left.price_max = kline->kdata.max_item.price;
			m_up->triangle.left.price_min = kline->kdata.min_item.price;

			m_up->triangle.kline_max = kline->kdata.max_item.price - kline->kdata.min_item.price;
			m_up_total = m_up->triangle.kline_max;
			m_up->triangle.top = kline->kdata.max_item.price;
			m_up->triangle.bottom = kline->kdata.min_item.price;
		}
		return ;
	}

	if( kline->kdata.max_item.price > m_up->triangle.top )
		m_up->triangle.top = kline->kdata.max_item.price;
	if( kline->kdata.min_item.price < m_up->triangle.bottom )
		m_up->triangle.bottom = kline->kdata.min_item.price;

	if( !m_up->triangle.middle.uuid )
	{
		if( kline->kdata.max_item.price < tag->base._value )
		{
			m_up->triangle.left.uuid = 0;
			m_up->triangle.middle_left = 0;
			m_up->triangle.middle_right = 0;

			m_up->triangle.kline_max = 0;
			m_up_total = 0;
			return ;
		}
		if( kline->kdata.min_item.price > tag->base._value )
		{
			m_up->triangle.middle_left ++;
			m_up->triangle.middle.uuid = kline->base.uuid;
			m_up->triangle.middle.avg = tag->base._value;
			m_up->triangle.middle.dea = kline->kdata.dea;

			m_up->triangle.middle.price_max = kline->kdata.max_item.price;
			m_up->triangle.middle.price_min = kline->kdata.min_item.price;

			if( (kline->kdata.max_item.price - kline->kdata.min_item.price) > m_up->triangle.kline_max )
				m_up->triangle.kline_max = kline->kdata.max_item.price - kline->kdata.min_item.price;
			m_up_total += m_up->triangle.kline_max;

			return ;
		}

		m_up->triangle.left.uuid = kline->base.uuid;
		m_up->triangle.left.avg = tag->base._value;
		m_up->triangle.left.price_max = kline->kdata.max_item.price;
		m_up->triangle.left.price_min = kline->kdata.min_item.price;

		m_up->triangle.top = kline->kdata.max_item.price;
		m_up->triangle.bottom = kline->kdata.min_item.price;
		
		m_up->triangle.left.dea = kline->kdata.dea;

		m_up->triangle.middle_left = 0;
		m_up->triangle.middle_right = 0;

		m_up->triangle.kline_max = kline->kdata.max_item.price - kline->kdata.min_item.price;
		m_up_total = m_up->triangle.kline_max;


		return ;
	}

	if( kline->kdata.max_item.price < tag->base._value )
	{
		m_up->triangle.left.uuid = 0;
		m_up->triangle.middle.uuid = 0;
		m_up->triangle.middle_left = 0;
		m_up->triangle.middle_right = 0;

		m_up->triangle.kline_max = 0;
		m_up_total = 0;

		return ;
	}

	if( kline->kdata.min_item.price > (tag->base._value+driver->ins->product->price_tick) )
	{
		if( (m_up->triangle.middle.price_min  ) <= (kline->kdata.min_item.price ) )
		{
			m_up->triangle.middle_left += m_up->triangle.middle_right+1;
			m_up->triangle.middle_right = 0;

			m_up->triangle.middle.uuid = kline->base.uuid;

			m_up->triangle.middle.avg = tag->base._value;
			m_up->triangle.middle.dea = kline->kdata.dea;

			m_up->triangle.middle.price_max = kline->kdata.max_item.price;
			m_up->triangle.middle.price_min = kline->kdata.min_item.price;

		}
		else
		{
			m_up->triangle.middle_right ++;
		}
		if( (kline->kdata.max_item.price - kline->kdata.min_item.price) > m_up->triangle.kline_max )
			m_up->triangle.kline_max = kline->kdata.max_item.price - kline->kdata.min_item.price;
		m_up_total += m_up->triangle.kline_max;
		return ;
	}

	m_up->triangle.middle_right ++;
	m_up->triangle.right.uuid = kline->base.uuid;
	m_up->triangle.right.price_max = kline->kdata.max_item.price;
	m_up->triangle.right.price_min = kline->kdata.min_item.price;
	m_up->triangle.right.avg = tag->base._value;
	m_up->triangle.right.dea = kline->kdata.dea;

	if( (kline->kdata.max_item.price - kline->kdata.min_item.price) > m_up->triangle.kline_max )
		m_up->triangle.kline_max = kline->kdata.max_item.price - kline->kdata.min_item.price;
	m_up_total += m_up->triangle.kline_max;

	m_up->triangle.kline_avg = m_up_total/(m_up->triangle.middle_right + m_up->triangle.middle_left + 1);

	m_up->base.uuid = m_up->triangle.middle.uuid;
	m_up->base._value = m_up->triangle.middle.price_max;

	if( m_up->triangle.right.price_min < m_up->triangle.left.price_min )
		m_up->triangle.height = m_up->triangle.middle.price_max - m_up->triangle.right.price_min;
	else
		m_up->triangle.height = m_up->triangle.middle.price_max - m_up->triangle.left.price_min;

	m_up->triangle.height_left = m_up->triangle.middle.price_max -  m_up->triangle.left.price_min;
	m_up->triangle.height_right = m_up->triangle.middle.price_max -  m_up->triangle.right.price_min;

//	m_up->triangle.top = m_up->triangle.middle.price_max;
//	m_up->triangle.bottom = m_up->triangle.middle.price_max - m_up->triangle.height;

	do
	{
		if( (m_up->triangle.middle_left + m_up->triangle.middle_right) < 5 )
			break;
		// if( (m_up->triangle.middle_left + m_up->triangle.middle_right) > 24 )
		// 	break;
		if( m_up->triangle.height < k_height_avg  )
			break;
		if( m_up->triangle.height > k_height_avg * 5 )
			break;
		// if( m_up->triangle.height > (k_height_avg * (m_up->triangle.middle_left + m_up->triangle.middle_right) >> 2)  )
		// 	break;

		TrigerNotify(driver,m_up,1);
	} while (0);
	

	m_up->triangle.left.uuid = kline->base.uuid;
	m_up->triangle.left.avg = tag->base._value;
	m_up->triangle.left.dea = kline->kdata.dea;

	m_up->triangle.left.price_max = kline->kdata.max_item.price;
	m_up->triangle.left.price_min = kline->kdata.min_item.price;

	m_up->triangle.middle.uuid = 0;
	m_up->triangle.right.uuid = 0;
	m_up->triangle.middle_left = 0;
	m_up->triangle.middle_right = 0;

	m_up->triangle.kline_max = kline->kdata.max_item.price - kline->kdata.min_item.price;
	m_up_total = m_up->triangle.kline_max;

	m_up->triangle.top = kline->kdata.max_item.price;
	m_up->triangle.bottom = kline->kdata.min_item.price;

}

void KAvgTriangleHandler::CheckDown(DiaDriverData * driver,DiaKlineData * kline,const DiaTag * tag)
{
	if ( !m_down->triangle.left.uuid )
	{
		if( ( (kline->kdata.max_item.price+driver->ins->product->price_tick) >= tag->base._value ) && (kline->kdata.min_item.price <= tag->base._value) )
		{
			m_down->triangle.left.uuid = kline->base.uuid;
			m_down->triangle.left.avg = tag->base._value;
			m_down->triangle.left.dea = kline->kdata.dea;

			m_down->triangle.left.price_max = kline->kdata.max_item.price;
			m_down->triangle.left.price_min = kline->kdata.min_item.price;

			m_down->triangle.kline_max = kline->kdata.max_item.price - kline->kdata.min_item.price;
			m_down_total = m_down->triangle.kline_max;

			m_down->triangle.top = kline->kdata.max_item.price;
			m_down->triangle.bottom = kline->kdata.min_item.price;
		}
		return ;
	}

	if( kline->kdata.max_item.price > m_down->triangle.top )
		m_down->triangle.top = kline->kdata.max_item.price;
	if( kline->kdata.min_item.price < m_down->triangle.bottom )
		m_down->triangle.bottom = kline->kdata.min_item.price;	

	if( !m_down->triangle.middle.uuid )
	{
		if( kline->kdata.min_item.price > tag->base._value )
		{
			m_down->triangle.left.uuid = 0;
			m_down->triangle.middle_left = 0;
			m_down->triangle.middle_right = 0;

			m_down->triangle.kline_max = 0;
			m_down_total = 0;
			return ;
		}
		if( kline->kdata.max_item.price < tag->base._value )
		{
			m_down->triangle.middle_left ++;
			m_down->triangle.middle.uuid = kline->base.uuid;
			m_down->triangle.middle.avg = tag->base._value;
			m_down->triangle.middle.dea = kline->kdata.dea;

			m_down->triangle.middle.price_max = kline->kdata.max_item.price;
			m_down->triangle.middle.price_min = kline->kdata.min_item.price;

			if( (kline->kdata.max_item.price - kline->kdata.min_item.price) > m_down->triangle.kline_max )
				m_down->triangle.kline_max = kline->kdata.max_item.price - kline->kdata.min_item.price;

			m_down_total += kline->kdata.max_item.price - kline->kdata.min_item.price;

			return ;
		}

		m_down->triangle.left.uuid = kline->base.uuid;
		m_down->triangle.left.avg = tag->base._value;
		m_down->triangle.left.dea = kline->kdata.dea;
		m_down->triangle.left.price_max = kline->kdata.max_item.price;
		m_down->triangle.left.price_min = kline->kdata.min_item.price;

		m_down->triangle.top = kline->kdata.max_item.price;
		m_down->triangle.bottom = kline->kdata.min_item.price;

		m_down->triangle.middle_left = 0;
		m_down->triangle.middle_right = 0;

		m_down->triangle.kline_max = kline->kdata.max_item.price - kline->kdata.min_item.price;
		m_down_total = m_down->triangle.kline_max;

		return ;
	}

	if( kline->kdata.min_item.price > tag->base._value )
	{
		m_down->triangle.left.uuid = 0;
		m_down->triangle.middle.uuid = 0;
		m_down->triangle.middle_left = 0;
		m_down->triangle.middle_right = 0;

		m_down->triangle.kline_max = 0;
		m_down_total = 0;
		return ;
	}

	if( (kline->kdata.max_item.price+driver->ins->product->price_tick) < tag->base._value )
	{
		if( (m_down->triangle.middle.price_max ) >= (kline->kdata.max_item.price ) )
		{
			m_down->triangle.middle_left += m_down->triangle.middle_right + 1;

			m_down->triangle.middle_right = 0;
			m_down->triangle.middle.uuid = kline->base.uuid;

			m_down->triangle.middle.avg = tag->base._value;
			m_down->triangle.middle.dea = kline->kdata.dea;

			m_down->triangle.middle.price_max = kline->kdata.max_item.price;
			m_down->triangle.middle.price_min = kline->kdata.min_item.price;
		}
		else
		{
			m_down->triangle.middle_right ++;
		}

		if( (kline->kdata.max_item.price - kline->kdata.min_item.price) > m_down->triangle.kline_max )
			m_down->triangle.kline_max = kline->kdata.max_item.price - kline->kdata.min_item.price;

		m_down_total += kline->kdata.max_item.price - kline->kdata.min_item.price;


		return ;
	}

	if( (kline->kdata.max_item.price - kline->kdata.min_item.price) > m_down->triangle.kline_max )
		m_down->triangle.kline_max = kline->kdata.max_item.price - kline->kdata.min_item.price;

	m_down_total += kline->kdata.max_item.price - kline->kdata.min_item.price;

	m_down->triangle.middle_right ++;
	m_down->triangle.kline_avg = m_down_total / (m_down->triangle.middle_right + m_down->triangle.middle_left + 1);


	m_down->triangle.right.uuid = kline->base.uuid;
	m_down->triangle.right.price_max = kline->kdata.max_item.price;
	m_down->triangle.right.price_min = kline->kdata.min_item.price;
	m_down->triangle.right.avg = tag->base._value;
	m_down->triangle.right.dea = kline->kdata.dea;

	m_down->base.uuid = m_down->triangle.middle.uuid;
	m_down->base._value = m_down->triangle.middle.price_min;

	if( m_down->triangle.right.price_max > m_down->triangle.left.price_max )
		m_down->triangle.height = m_down->triangle.right.price_max - m_down->triangle.middle.price_min ;
	else
		m_down->triangle.height = m_down->triangle.left.price_max - m_down->triangle.middle.price_min ;

	m_down->triangle.height_left  = m_down->triangle.left.price_max - m_down->triangle.middle.price_min ;
	m_down->triangle.height_right = m_down->triangle.right.price_max - m_down->triangle.middle.price_min ;


	do
	{
		if( (m_down->triangle.middle_left + m_down->triangle.middle_right) < 5 )
			break;
		// if( (m_down->triangle.middle_left + m_down->triangle.middle_right) > 24 )
		// 	break;
		if( m_down->triangle.height < k_height_avg  )
			break;
		if( m_down->triangle.height > k_height_avg * 5 )
			break;
		// if( m_down->triangle.height > (k_height_avg * (m_down->triangle.middle_left + m_down->triangle.middle_right) >> 2)  )
		// 	break;

		TrigerNotify(driver,m_down,1);
	} while (0);

	m_down->triangle.left.uuid = kline->base.uuid;
	m_down->triangle.left.avg = tag->base._value;
	m_down->triangle.left.dea = kline->kdata.dea;

	m_down->triangle.left.price_max = kline->kdata.max_item.price;
	m_down->triangle.left.price_min = kline->kdata.min_item.price;

	m_down->triangle.kline_max = kline->kdata.max_item.price - kline->kdata.min_item.price;
	m_down_total = m_down->triangle.kline_max;

	m_down->triangle.middle.uuid = 0;
	m_down->triangle.right.uuid = 0;
	m_down->triangle.middle_left = 0;
	m_down->triangle.middle_right = 0;

	m_down->triangle.top = kline->kdata.max_item.price;
	m_down->triangle.bottom = kline->kdata.min_item.price;	

}

DiaData * KAvgTriangleHandler::OnTag(DiaDriverData * driver)
{
	DiaKlineData * kline = (DiaKlineData *)driver->data;
	do
	{
		long long h = kline->kdata.max_item.price - kline->kdata.min_item.price;
		if( h == 0 )
			break;
		if( k_height_avg == 0 )
		{
			k_height_avg = h;
			break;
		}
		k_height_avg = ((14*k_height_avg) + 2*h) >> 4;
	} while (0);
	
	CheckUp(driver,kline,driver->tag);
	CheckDown(driver,kline,driver->tag);
	return 0;
}


KAvgTriangleHandler::KAvgTriangleHandler()
{
	m_up_total = 0;
	m_down_total = 0;
	m_up = new KAvgTriangleTag();
	m_down = new KAvgTriangleTag();

	m_up->triangle.kline_max = 0;
	m_up->triangle.kline_avg = 0;

	m_down->triangle.kline_max = 0;
	m_down->triangle.kline_avg = 0;

	m_up->base._state = 2;
	m_up->base._type = 1;
	m_down->base._state = 2;
	m_down->base._type = -1;

	k_height_avg = 0;
}

KAvgTriangleHandler::~KAvgTriangleHandler()
{
	delete m_up;
	delete m_down;
}

void KAvgTriangleHandler::Reset()
{
}


DiaHandler * CreateDiaHandler()
{
    return new KAvgTriangleHandler;
}
