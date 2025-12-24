#include "dpo_handler.h"

static DiaTypeInfo l_info = {DiaDrawType_Tag,0,0,-1,1};

E15_dia_plugin_API const DiaTypeInfo * GetDiaTypeInfo()
{
	return &l_info;
}

// ----------------------------------------------------------
TwistDpoItem::TwistDpoItem()
{
	dir = 0;
	s.date = 0;
	s.seq = 0;
	e.date = 0;
	e.seq = 0;

	top = 0;
	bottom = 0;

}
TwistDpoItem::~TwistDpoItem()
{

}


void TwistDpoHandler::Init(E15_ContractInfo *ins,DiaType * driver,DiaType * self,DiaHistoryNeed * history) //初始化，加载历史数据等操作
{
	m_cache = new TwistBi;
	m_cache->date = 0;
	m_cache->seq = 0;
	m_cache->type = 0;
}


//MarketDataItem * TwistDpoHandler::OnParams(MarketDataItem * data, MarketDataTag * tag, int index, int tag_mod)
DiaData * TwistDpoHandler::OnTag(DiaDriverData * driver)
{
	TwistBi * bi = 0;
	if( m_cache  )
	{
		if( m_cache->type == driver->tag->base._type)
		{
			m_cache->date = driver->tag->base._date;
			m_cache->seq = driver->tag->base._seq;
			m_cache->price = driver->tag->base._value;
			m_cache->type = driver->tag->base._type;
			return 0 ;
		}

		m_cache->type = -driver->tag->base._type;
		bi = m_cache;

		m_cache = new TwistBi;

		m_cache->date = driver->tag->base._date;
		m_cache->seq = driver->tag->base._seq;
		m_cache->price = driver->tag->base._value;
		m_cache->type = driver->tag->base._type;
	}
	else
	{
		bi = new TwistBi;
		bi->date = driver->tag->base._date;
		bi->seq = driver->tag->base._seq;
		bi->price = driver->tag->base._value;
		bi->type = driver->tag->base._type;
	}

	if( !bi )
		return 0 ;

	m_latest_bi_10->PutTail(bi); //新的端点产生

	//E15_Debug::Printf(0,"TwistDpoHandler::OnParams  %u:%u@%u:%u\n",bi->date,bi->seq,data->base._date,data->base._seq);
	//计算生成中枢
	CalcDpo(driver);

	if( m_latest_bi_10->Count() > 10 )
		delete m_latest_bi_10->Head(0);

	return 0;
}


int TwistDpoHandler::check_dpo_break( TwistBi * bi)
{
	if( (bi->type > 0 ) && (bi->price < dpo_current->bottom ) )
	{
		if(dpo_current->dir < 0 )
			return 1;//中枢走势新生
		return -1;//中枢走势反转
	}
	if( (bi->type < 0) && (bi->price > dpo_current->top ) )
	{
		if(dpo_current->dir > 0 )
			return 1;//中枢走势新生
		return -1;//中枢走势反转
	}
	return 0;
}

void TwistDpoHandler::CalcDpo(DiaDriverData * driver)
{
	//新产生一个dpo
	int bi_count = m_latest_bi_10->Count();


	TwistBi * b1 = 0;
	TwistBi * b2 = 0;

	TwistBi * b3 = 0;
	TwistBi * b4 = 0;
	TwistBi * b5 = 0;

	if (!dpo_current)
	{
		if (bi_count < 5)
			return;

		b1 = (TwistBi *) m_latest_bi_10->Head(0);
		b2 = (TwistBi *) b1->Next();
		b3 = (TwistBi *) b2->Next();
		b4 = (TwistBi *) b3->Next();
		b5 = (TwistBi *) b4->Next();


		if( b1->type < 0 )
		{//上升趋势
			if( b5->price > b2->price)
			{
				delete b1;
				//delete b2;
				return ;//不产生中枢
			}
			if( b4->price < b1->price)
			{
				delete b1;
				//delete b2;
				return ;//不产生中枢
			}
		}

		else if( b1->type > 0 )
		{//下降趋势
			if( b5->price < b2->price)
			{
				delete b1;
				//delete b2;
				return ;//不产生中枢
			}
			if( b4->price > b1->price)
			{
				delete b1;
				//delete b2;
				return ;//不产生中枢
			}
		}

		//产生新的中枢了
		dpo_current = new TwistDpoItem;
		m_dpo->PutTail(dpo_current);

		if( m_dpo->Count() > 5 )
		{
			delete m_dpo->Head(0);
		}

		dpo_current->s.date = b2->date;
		dpo_current->s.seq = b2->seq;

		dpo_current->e.date = b5->date;
		dpo_current->e.seq = b5->seq;


		if (b1->type > 0)
		{//下降趋势

			if( b5->price < b3->price)
				dpo_current->top = b5->price;
			else
				dpo_current->top = b3->price;

			if( b2->price > b4->price )
				dpo_current->bottom = b2->price;
			else
				dpo_current->bottom = b4->price;
			dpo_current->dir = -1;
		}
		else
		{//上升趋势
			if( b5->price > b3->price)
				dpo_current->bottom = b5->price;
			else
				dpo_current->bottom = b3->price;

			if( b2->price < b4->price )
				dpo_current->top = b2->price;
			else
				dpo_current->top = b4->price;
			dpo_current->dir = 1;
		}

		//需要发送新数据通知
		m_tag->base._date = dpo_current->s.date;
		m_tag->base._seq = dpo_current->s.seq;
		m_tag->base._state = 1;
		m_tag->base._type = dpo_current->dir;
		m_tag->base._value = dpo_current->top;

		m_tag->dpo.date = dpo_current->e.date;
		m_tag->dpo.seq = dpo_current->e.seq;
		m_tag->dpo.price = dpo_current->bottom;

		TrigerNotify(driver,m_tag,1);

		//E15_Debug::Printf(0,"TwistDpoHandler::TrigerNotify  %u:%u <-->%u:%u\n",m_tag->base._date,m_tag->base._seq,m_tag->dpo.date,m_tag->dpo.seq);

		return ;
	}

	b5 = (TwistBi *) m_latest_bi_10->Tail(0);

	if( check_dpo_break(b5) )
	{
		//中枢被破坏
		while(bi_count > 3)
		{
			b1 = (TwistBi *) m_latest_bi_10->Head(0);
			delete b1;
			bi_count--;
		}

		dpo_current = 0;
		return ;
	}


	do
	{
		if( b5->type < 0 )
		{
			if( b5->price >= dpo_current->bottom)
				break;
		}
		else
		{
			if( b5->price <= dpo_current->top)
				break;
		}
		//不能确定b5是否在中枢内，但能确定b4
		b4 = (TwistBi *)b5->Pre();
		if( !b4)
			return ;

		if( (b4->date ==m_tag->dpo.date) && (b4->seq== m_tag->dpo.seq) )
			return;

		dpo_current->e.date = b4->date;
		dpo_current->e.seq = b4->seq;

		m_tag->dpo.date = dpo_current->e.date;
		m_tag->dpo.seq = dpo_current->e.seq;

		TrigerNotify(driver,m_tag,2);
		return ;
	}while(0);

	//中枢延伸

	if( dpo_current->e.date >= b5->date )
		return;
	if( dpo_current->e.date == b5->date )
	{
		if(dpo_current->e.seq >= b5->seq )
			return;
	}

	dpo_current->e.date = b5->date;
	dpo_current->e.seq = b5->seq;

	//需要发送新数据通知
	m_tag->dpo.date = dpo_current->e.date;
	m_tag->dpo.seq = dpo_current->e.seq;
	m_tag->base._state = 0;//已完成
	TrigerNotify(driver,m_tag,2);
	//E15_Debug::Printf(0,"TwistDpoHandler::TrigerNotify(2)  %u:%u <-->%u:%u\n",m_tag->base._date,m_tag->base._seq,m_tag->dpo.date,m_tag->dpo.seq);

}

TwistDpoHandler::TwistDpoHandler()
{
	m_dpo = new E15_Queue(0, 0);
	m_latest_bi_10 = new E15_Queue(0, 0);
	dpo_current = 0;

	m_cache = 0;

	m_tag = new TwistDpoTag();

}

TwistDpoHandler::~TwistDpoHandler()
{
	delete m_dpo;
	delete m_latest_bi_10;
	delete m_tag;
	delete m_cache;
}

DiaHandler * CreateDiaHandler()
{
	return new TwistDpoHandler;
}



void TwistDpoHandler::Reset()
{
	m_dpo->RemoveAll();
	m_latest_bi_10->RemoveAll();

	dpo_current = 0;
	delete m_cache;
	m_cache = 0;

}



/////////////////////////////

void TwistDpoTag::DumpPrivate(E15_String * buffer) const//继承对象的数据输出
{
	buffer->Memcat((char *)&dpo,sizeof(dpo));
}

const char * TwistDpoTag::GetPrivate(long * len) const
{
	if( len )
		*len = sizeof(dpo);
	return (const char * )&dpo;
}

TwistDpoTag::TwistDpoTag()
{

}

TwistDpoTag::~TwistDpoTag()
{

}
