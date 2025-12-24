#include "kline_trend.h"


class KlineTrendInfo : public E15_Object
{
public:
	long long top;
	long long bottom;

public:
	KlineTrendInfo(){};
	virtual ~KlineTrendInfo(){};

};


KlineTrend::KlineTrend()
{
	price_left = 0;
	price_right = 0;

	left_high = 0;
	right_high = 0;

}

KlineTrend::~KlineTrend()
{
	left.Clear();
	right.Clear();

	index = 0;
}


void KlineTrend::Init(int l,int r)
{
	left.Init(l);
	right.Init(r);

	index = 0;
}

long long KlineTrend::GetProfitBackLimit()
{
	if( right_high != 0 )
		return right_high;

	return left_high;
}

long long KlineTrend::GetStopPrice()
{
	if( right.IsFull() )
		return price_right;

	return price_left;
}

long long KlineTrend::Top()
{
	if( !left.IsFull() )
		return 0;

	KlineTrendInfo * tail = (KlineTrendInfo * )left.Head();
	return tail->top;
}

long long KlineTrend::Bottom()
{
	if( !left.IsFull() )
		return 0;

	KlineTrendInfo * tail = (KlineTrendInfo * )left.Head();
	return tail->bottom;
}

long long KlineTrend::UpdateUp(long long top,long long bottom)
{
	if( right.IsFull() )
	{
		if( bottom < price_right )
		{
			//趋势被破坏，重新计数
			right.Clear();
			left.Clear();

			index = 0;

			left_high = 0;
			right_high = 0;
		}
	}

	KlineTrendInfo * tail = (KlineTrendInfo * )left.Head();

	if( !tail )
	{
		tail = new KlineTrendInfo;
		tail->top = top;
		tail->bottom = bottom;

		left.Put(tail);

		index++;

		price_left = bottom;
		price_right = bottom;

		return 0;
	}

	if( bottom < price_left )
	{
		right.Clear();
		left.Clear();

		index = 0;

		left_high = 0;
		right_high = 0;

		tail = new KlineTrendInfo;
		tail->top = top;
		tail->bottom = bottom;

		left.Put(tail);
		index++;

		price_left = bottom;
		price_right = bottom;

		return 0;
	}

	if( bottom == tail->bottom )
	{
		if( top < tail->top )
			return 0;
		right.Clear();
		right_high = 0;
		return 0;
	}

	if( bottom > tail->bottom )
	{
		right.Clear();
		right_high = 0;

		if( top < tail->top )
			top = tail->top;

		tail = new KlineTrendInfo;
		tail->top = top;
		tail->bottom = bottom;

		KlineTrendInfo * head = (KlineTrendInfo * )left.Put(tail);

		index++;

		if( !head)
			return 0;

		price_left = head->bottom;
		left_high = tail->top - price_left;

		delete head;
		return price_left;
	}

	tail = (KlineTrendInfo * )right.Head();
	if( right.IsFull() )
	{
		price_right = tail->bottom;

		KlineTrendInfo * x = (KlineTrendInfo * )left.Head();
		if( !right_high)
			right_high = x->top - price_right;

		return price_right;
	}


	if( !tail )
	{
		tail = new KlineTrendInfo;
		tail->top = top;
		tail->bottom = bottom;

		right.Put(tail);

		return 0;
	}

	if( bottom >= tail->bottom )
		return 0;

	tail = new KlineTrendInfo;
	tail->top = top;
	tail->bottom = bottom;

	right.Put(tail);

	if( !right.IsFull() )
		return 0;
	price_right = bottom;

	KlineTrendInfo * x = (KlineTrendInfo * )left.Head();
	if( !right_high)
		right_high = x->top - price_right;

	return price_right;
}


long long KlineTrend::UpdateDown(long long top,long long bottom)
{
	if( right.IsFull() )
	{
		if( top > price_right )
		{
			//趋势被破坏，重新计数
			right.Clear();
			left.Clear();

			index = 0;

			left_high = 0;
			right_high = 0;
		}
	}

	KlineTrendInfo * tail = (KlineTrendInfo * )left.Head();

	if( !tail )
	{
		tail = new KlineTrendInfo;
		tail->top = top;
		tail->bottom = bottom;

		left.Put(tail);
		index++;

		price_left = top;
		price_right = top;

		return 0;
	}

	if( top > price_left )
	{
		right.Clear();
		left.Clear();

		left_high = 0;
		right_high = 0;

		tail = new KlineTrendInfo;
		tail->top = top;
		tail->bottom = bottom;

		left.Put(tail);
		index = 1;

		price_left = top;
		price_right = top;

		return 0;
	}

	if( top == tail->top )
	{
		if( bottom > tail->bottom )
			return 0;
		right.Clear();

		right_high = 0;
		return 0;
	}

	if( top < tail->top )
	{
		right.Clear();
		right_high = 0;
		if( bottom > tail->bottom )
			bottom = tail->bottom;

		tail = new KlineTrendInfo;
		tail->top = top;
		tail->bottom = bottom;

		KlineTrendInfo * head = (KlineTrendInfo * )left.Put(tail);
		index++;

		if( !head)
			return 0;
		price_left = head->top;

		left_high = price_left - bottom;

		delete head;
		return price_left;
	}

	tail = (KlineTrendInfo * )right.Head();
	if( right.IsFull() )
	{
		price_right = tail->top;

		KlineTrendInfo * x = (KlineTrendInfo * )left.Head();
		if( !right_high)
			right_high = price_right - x->bottom ;

		return price_right;
	}


	if( !tail )
	{
		tail = new KlineTrendInfo;
		tail->top = top;
		tail->bottom = bottom;

		right.Put(tail);

		return 0;
	}

	if( top <= tail->top )
		return 0;

	tail = new KlineTrendInfo;
	tail->top = top;
	tail->bottom = bottom;

	right.Put(tail);

	if( !right.IsFull() )
		return 0;
	price_right = top;

	KlineTrendInfo * x = (KlineTrendInfo * )left.Head();
	if( !right_high)
		right_high = price_right - x->bottom ;

	return price_right;
}


int KlineTrend::CheckUpBreak(long long price)
{
	if( right.IsFull() )
	{
		if( price < price_right )
		{
			//趋势被破坏，重新计数
			right.Clear();
			left.Clear();

			return 1;
		}
	}

	if( left.IsFull() )
	{
		if( price < price_left )
		{
			right.Clear();
			left.Clear();
			return 1;
		}
	}

	return 0;
}

int KlineTrend::CheckDownBreak(long long price)
{
	if( right.IsFull() )
	{
		if( price > price_right )
		{
			//趋势被破坏，重新计数
			right.Clear();
			left.Clear();

			return 1;
		}
	}

	if( left.IsFull() )
	{
		if( price > price_left )
		{
			right.Clear();
			left.Clear();
			return 1;
		}
	}

	return 0;
}

