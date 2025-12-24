#include <stdio.h>

#include "bi_handler.h"

static DiaTypeInfo l_info = {DiaDrawType_Tag,0,0,-1,1};
E15_dia_plugin_API const DiaTypeInfo * GetDiaTypeInfo()
{
	return &l_info;
}


class E15_TwistUUIDNode : public E15_QueueItem
{
public:
	union
	{
		struct
		{
			unsigned int seq;
			unsigned int date;
		};
		long long uuid;
	};
};


// ----------------------------------------------------------1
TwistKline::TwistKline()
{
	price_max = 0;
	price_min = 0;
	red_blue = 0;
	diff = 0;
	dea = 0;

	raw_max = 0;
	raw_min = 0x7fffffffffffffffl;
}

TwistKline::~TwistKline()
{
}

int TwistKline::CalcContain(DiaKlineData * raw,int direct)
{
	if( price_max > raw->kdata.max_item.price )
	{
		if( price_min > raw->kdata.min_item.price )
			return 0;
		//后向包含
		if( direct > 0 )
			price_min = raw->kdata.min_item.price ;
		else
			price_max = raw->kdata.max_item.price;
		return 1;
	}
	if(price_min < raw->kdata.min_item.price   )
	{
		if( price_max < raw->kdata.max_item.price )
			return 0; //非包含关系
		if( direct > 0 )
			price_min = raw->kdata.min_item.price ;
		else
			price_max = raw->kdata.max_item.price;
		return 1;
	}
	//前向包含
	if( direct > 0 )
		price_max = raw->kdata.max_item.price;
	else
		price_min = raw->kdata.min_item.price ;

	//应该对两根原始K线的显示做处理 后续再说

	return -1;
}


void TwistBiHandler::Init(E15_ContractInfo *ins,DiaType * driver,DiaType * self,DiaHistoryNeed * history) //初始化，加载历史数据等操作
{
	history->data_cnt = 20;
}

DiaData * TwistBiHandler::OnData(DiaDriverData * driver)
{
	DiaKlineData * raw_kline = (DiaKlineData *)driver->data;

	if( raw_kline->kdata.max_item.price >= m_tag->price_h )
	{
		m_tag->price_h = raw_kline->kdata.max_item.price;
		m_tag->uuid_h = raw_kline->base.uuid;
	}
	if( raw_kline->kdata.min_item.price <= m_tag->price_l )
	{
		m_tag->price_l = raw_kline->kdata.min_item.price;
		m_tag->uuid_l = raw_kline->base.uuid;
	}
	if( raw_kline->base.uuid > m_latest_uuid )
	{
		m_latest_uuid = raw_kline->base.uuid;
		E15_TwistUUIDNode * uuid = new E15_TwistUUIDNode;
		uuid->uuid = raw_kline->base.uuid;
		m_uuid_list->PutTail(uuid);

		if( m_uuid_list->Count()  >  5 )
		{
			delete m_uuid_list->Head(0);
		}
	}

	E15_TwistUUIDNode * uuid = (E15_TwistUUIDNode*)m_uuid_list->Head(0);
	if( !uuid )
		return 0;

	int cnt = m_klines->Count();
	if( !right )
	{

		right = new TwistKline();
		right->price_max = raw_kline->kdata.max_item.price;
		right->price_min = raw_kline->kdata.min_item.price;

		right->raw_max = raw_kline->kdata.max_item.price;
		right->raw_min = raw_kline->kdata.min_item.price;

		right->base.uuid = raw_kline->base.uuid;

		right->diff = raw_kline->kdata.diff;
		right->dea = raw_kline->kdata.dea;

		right->m_pre4_uuid = uuid->uuid;
		right->red_blue = raw_kline->kdata.close_item.price -  raw_kline->kdata.open_item.price;

		m_klines->PutTail(right);


		return 0;
	}
	//计算一个合并方向

	if( cnt == 1)
	{
		//无前K线参考方向时
		if( raw_kline->kdata.close_item.price >= raw_kline->kdata.open_item.price)
			m_direct = 1;//向上
		else
			m_direct = -1;
	}

	int contain = right->CalcContain(raw_kline,m_direct);


	if( contain != 0 )
	{
		if( contain < 0 )
		{
			right->base.uuid = raw_kline->base.uuid;

			right->diff = raw_kline->kdata.diff;
			right->dea = raw_kline->kdata.dea;

			right->m_pre4_uuid = uuid->uuid;

			right->red_blue = raw_kline->kdata.close_item.price -  raw_kline->kdata.open_item.price;
		}//前向包含


		if( m_tag->base._type > 0 )
		{
			//前一笔为顶
			if(  (raw_kline->kdata.max_item.price >= m_tag->base._value ) )
			{
				m_tag->base._value = raw_kline->kdata.max_item.price;

				right->price_max = raw_kline->kdata.max_item.price;
				right->price_min = right->price_max;
			}
		}
		else if( m_tag->base._type < 0 )
		{
			//前一笔为底
			if( (raw_kline->kdata.min_item.price <= m_tag->base._value ) )
			{
				m_tag->base._value = raw_kline->kdata.min_item.price;
				right->price_min = raw_kline->kdata.min_item.price;
				right->price_max = right->price_min;

			}
		}
		return 0;
	}


	if( m_tag->base._type > 0 )
	{
		//前一笔为顶
		if(  (raw_kline->kdata.max_item.price >= m_tag->base._value ) )
		{
			m_tag->base._value = raw_kline->kdata.max_item.price;

		}
	}
	else if( m_tag->base._type < 0 )
	{
		//前一笔为底
		if( (raw_kline->kdata.min_item.price <= m_tag->base._value ) )
		{
			m_tag->base._value = raw_kline->kdata.min_item.price;

		}
	}

	//无包含关系，新增1K线
	right = new TwistKline();
	right->price_max = raw_kline->kdata.max_item.price;
	right->price_min = raw_kline->kdata.min_item.price;
	right->raw_max = raw_kline->kdata.max_item.price;
	right->raw_min = raw_kline->kdata.min_item.price;

	right->diff = raw_kline->kdata.diff;
	right->dea = raw_kline->kdata.dea;

	right->base.uuid = raw_kline->base.uuid;
	right->m_pre4_uuid = uuid->uuid;
	right->red_blue = raw_kline->kdata.close_item.price -  raw_kline->kdata.open_item.price;

	m_klines->PutTail(right);

	TwistKline * middle = (TwistKline*)right->Pre();

	while(m_klines->Count() > 3) //最多只需要保留3根k线
	{
		delete m_klines->Head(0);
	}


	if( right->price_max > middle->price_max )
		m_direct = 1;
	else if( right->price_min < middle->price_min )
		m_direct = -1;

	if( cnt < 2) //
		return 0;

	//可以查看是否生成笔了
	TwistKline * left = (TwistKline*)middle->Pre();

	int bi = is_top_point(left,middle,right);
	if( !bi )
		bi = is_bottom_point(left,middle,right);

	if( !bi )
		return 0;


	if( bi > 0 )
	{
		if( m_tag->base._type < 0 )
		{
			if(  right->price_min < m_tag->value_raw )
				return 0;
			if( middle->price_max < m_tag->value_raw2 )
				return 0;
		}
		if( m_tag->price_h > middle->price_max )
			return 0;
	}
	else
	{
		if( m_tag->base._type > 0 )
		{
			if( right->price_max > m_tag->value_raw )
				return 0;
			if( middle->price_min > m_tag->value_raw2 )
				return 0;
		}
		if( m_tag->price_l < middle->price_min )
			return 0;
	}

	do
	{
		if( m_tag->base._type == 0)
			break;
		if(m_tag->base._type == bi )
			break;
		if( left->base.uuid <= m_tag->base.uuid )
			return 0;
		if( left->base.uuid <= m_tag->uuid_r )
			return 0;
		if( middle->m_pre4_uuid >= m_tag->base.uuid )
			break;
		return 0;
	}while(0);


	if( bi == m_tag->base._type )
	{
		//同向笔，做取代处理
		if( bi < 0 ) //底
		{
			if( middle->price_min > m_tag->base._value)
				return 0;

			TrigerNotify(driver, m_tag, 0);
			m_tag->base._value = middle->price_min;
			m_tag->value_raw2 = middle->raw_max;
		}
		else //顶
		{
			if( middle->price_max < m_tag->base._value)
				return 0;
			TrigerNotify(driver, m_tag, 0);

			m_tag->base._value = middle->price_max;
			m_tag->value_raw2 = middle->raw_min;
		}

		//m_tag->base._type = 0;
	}
	else
	{ //非同向笔，过滤掉无效数据
		do
		{
			if( !m_tag->base._type  )
				break;
			if( bi > 0 )
			{
				if( middle->price_max <= m_tag->base._value)//作为顶，比上一个底还低，则无效
					return 0;
			}
			else
			{
				if( middle->price_min > m_tag->base._value) //作为底，比上一个顶还高，则无效
					return 0;
			}

		}while(0);
	}



	m_tag->base._type = bi;


	m_tag->bi.left.uuid = left->base.uuid;
	m_tag->bi.left.price_max = left->price_max;
	m_tag->bi.left.price_min = left->price_min;
	m_tag->bi.left.red_blue = left->base._type;

	m_tag->bi.middle.uuid = middle->base.uuid;
	m_tag->bi.middle.price_max = middle->price_max;
	m_tag->bi.middle.price_min = middle->price_min;
	m_tag->bi.middle.red_blue = middle->base._type;

	m_tag->bi.right.uuid = right->base.uuid;
	m_tag->bi.right.price_max = right->price_max;
	m_tag->bi.right.price_min = right->price_min;
	m_tag->bi.right.red_blue = right->base._type;

	m_tag->uuid_r = right->base.uuid;

	if( bi < 0 ) //底
	{
		 m_tag->base._value = middle->price_min;
		 m_tag->price_l = 0x7fffffffffffffff;
		 m_tag->uuid_l = 0;

		 m_tag->price_h = middle->price_max;
		 m_tag->uuid_h = middle->base.uuid;
		 if( right->price_max > m_tag->price_h)
		 {
			 m_tag->price_h = right->price_max;
			 m_tag->uuid_h = right->base.uuid;
		 }
		 m_tag->value_raw2 = middle->raw_max;
	}
	else //顶
	{
		 m_tag->base._value = middle->price_max;
		 m_tag->price_h =0;
		 m_tag->uuid_h = 0;

		 m_tag->price_l = middle->price_min;
		 m_tag->uuid_l = middle->base.uuid;

		 if( right->price_min < m_tag->price_l)
		 {
			 m_tag->price_l = right->price_min;
			 m_tag->uuid_l = right->base.uuid;
		 }
		 m_tag->value_raw2 = middle->raw_min;
	}
	m_tag->base.uuid = middle->base.uuid;
	m_tag->value_raw = m_tag->base._value;
	m_tag->base._state = 2;//已完成

	TrigerNotify(driver, m_tag,1);

	return 0;
}


TwistBiHandler::TwistBiHandler()
{
	m_uuid_list = new E15_Queue(0, 0);
	m_klines = new E15_Queue(0, 0);
	m_tag = new TwistBiTag();
	right = 0;
	m_direct = 0;

	m_tag->base._type = 0;
	m_latest_uuid = 0;

}

TwistBiHandler::~TwistBiHandler()
{
	delete m_klines;
	delete m_tag;
	delete m_uuid_list;
}

void TwistBiHandler::Reset()
{
	m_klines->RemoveAll();
	m_uuid_list->RemoveAll();
	right = 0;
	m_direct = 0;

	m_tag->base._type = 0;
	m_latest_uuid = 0;
}


DiaHandler * CreateDiaHandler()
{
	return new TwistBiHandler;
}



// --------------------------------------------------------

int is_sub_item(TwistKline * item, TwistKline * sub)
{
	if (sub->price_max > item->price_max)
		return 0;
	if (sub->price_min < item->price_min)
		return 0;
	return 1;
}


int is_top_point(TwistKline * left, TwistKline *middle,TwistKline * right)
{
	if (middle->price_max <= left->price_max)
		return 0;
	if (middle->price_max <= right->price_max)
		return 0;

	if (middle->price_min <= left->price_min)
		return 0;
	if (middle->price_min <= right->price_min)
		return 0;

	return 1;
}

int is_bottom_point(TwistKline * left, TwistKline *middle,TwistKline * right)
{
	if (middle->price_max >= left->price_max)
		return 0;
	if (middle->price_max >= right->price_max)
		return 0;

	if (middle->price_min >= left->price_min)
		return 0;
	if (middle->price_min >= right->price_min)
		return 0;

	return -1;
}


void TwistBiTag::DumpPrivate(E15_String * buffer) const//继承对象的数据输出
{
	buffer->Memcat((char *)&bi,sizeof(bi));
}

TwistBiTag::TwistBiTag()
{
	price_h = 0;
	price_l = 0x7fffffffffffffff;
	uuid_h = 0;
	uuid_l = 0;
	uuid_r = 0;
	value_raw = 0;
	value_raw2 = 0;
}

TwistBiTag::~TwistBiTag()
{

}
