#include "E15_debug.h"
#include "kline_merge.h"

MergeKlineInfo::MergeKlineInfo()
{
	top = 0;
	bottom = 0;
	vol = 0;
	dir = 0;

	need_merge = 0;
	trend = 0;
	index = 0;
	twins = 0;
}

MergeKlineInfo::~MergeKlineInfo()
{

}


MergeKline::MergeKline()
{
	up.list = new E15_Queue(0,0);
	down.list = new E15_Queue(0,0);

	up.tail = 0;
	down.tail = 0;

	up.avg = 0;

	down.avg = 0;

	up.limit = 3;
	down.limit = 3;

	trend = 0;
	avg.Init(32);
}

MergeKline::~MergeKline()
{
	delete up.list;
	delete down.list;
}

void MergeKline::Init(int up_limit,int down_limit)
{
	up.limit = up_limit;
	down.limit = down_limit;

	if( up.limit < 3 )
		up.limit = 3;
	if( down.limit < 3 )
		down.limit = 3;
}

MergeKlineInfo * MergeKline::ResetUp(long long uuid,long long top,long long bottom,long vol)
{
	if( down.tail && bottom > down.tail->bottom )
	{
		uuid = down.tail->uuid.uuid;
		top = down.tail->top;
		bottom = down.tail->bottom;
		vol = down.tail->vol;
	}

	up.tail = new MergeKlineInfo() ;
	up.list->PutTail(up.tail);

	up.tail->index = 1;
	up.tail->dir = 1;

	up.tail->top = top;
	up.tail->bottom = bottom;
	up.tail->vol = vol;

	up.top = top;
	up.bottom = bottom;
	up.uuid.uuid = uuid;

	if( up.avg == 0 )
	{
		up.avg = top - bottom;
		return 0;
	}

	return up.tail;
}

MergeKlineInfo * MergeKline::ResetDown(long long uuid,long long top,long long bottom,long vol)
{
	if( up.tail && top < up.tail->top )
	{
		uuid = up.tail->uuid.uuid;
		top = up.tail->top;
		bottom = up.tail->bottom;
		vol = up.tail->vol;
	}


	down.tail = new MergeKlineInfo() ;
	down.list->PutTail(down.tail);

	down.tail->index = 1;
	down.tail->dir = -1;
	down.tail->top = top;
	down.tail->bottom = bottom;
	down.tail->vol = vol;

	down.tail->uuid.uuid = uuid;

	down.uuid.uuid = uuid;
	down.top = top;
	down.bottom = bottom;

	if( down.avg == 0 )
	{
		down.avg = top - bottom;
		return 0;
	}
	return down.tail;
}


MergeKlineInfo * MergeKline::doUpdateUp(long long uuid,long long top,long long bottom,long vol)
{
	if( !up.tail )	//当没有数据时，任何一K线
		return ResetUp(uuid,top,bottom,vol);

	do
	{
		if( trend < 0 )
		{
			if ( bottom < up.bottom )
			{
				if( bottom > down.tail->bottom )
					return 0; //当前趋势为下行，则上行数据为子集，不用判断是否被打断,此时数据被丢弃即可
				up.list->RemoveAll();
				up.tail = 0;
				return ResetUp(uuid,top,bottom,vol);
			}
			break;
		}
		if( bottom >= up.bottom )
			break;

		//当前上升趋势被终结，重置上升数据
		trend = 0;
		up.list->RemoveAll();
		up.tail = 0;
		return ResetUp(uuid,top,bottom,vol);
	}while(0);

	if( top <= up.tail->top )
		return 0; //不需要

	up.top = top;

/*
	if( bottom > up.tail->top )
		bottom = up.tail->top; //跳开的数据
*/

	if( bottom < up.tail->bottom )
		bottom = up.tail->bottom;


	long long diff = top - up.tail->top;
	if( 2*diff < avg.latest.AvgA )
	{
		MergeKlineInfo * temp = (MergeKlineInfo *)up.tail->Pre();

		while( temp )
		{
			if( bottom > temp->bottom )
				break;

			up.tail->index = temp->index;
			MergeKlineInfo * del = temp;
			temp = (MergeKlineInfo *)temp->Pre();
			up.tail->vol += del->vol;
			delete del;
		}
	}

	//K线抬高，入队列
	if( up.tail->need_merge )
	{
		up.tail->top = top;
		up.tail->vol += vol;
		if( bottom < up.tail->bottom )
			up.tail->bottom = bottom;

		//检查是否还需要该标记
		MergeKlineInfo *temp = (MergeKlineInfo *)up.tail->Pre();
		if( !temp )
			return 0;

		do
		{
			long diff2 = top - temp->top;
			if (diff2 > (temp->top - temp->bottom) / 4 )
			{
				up.tail->need_merge = 0;
				break;
			}

		}while(0);


		if( up.tail->need_merge  )
			return up.tail;

		//新的K线彻底完成，可以判断是否数据超过限制
		if( (int)up.list->Count() > up.limit )
		{
			delete up.list->Head(0);
			MergeKlineInfo * temp = (MergeKlineInfo *)up.list->Head(0);
			up.uuid.uuid = temp->uuid.uuid;
			up.bottom = temp->bottom;
		}

		return up.tail;
	}

 	if( 2*diff < avg.latest.AvgA )
 	{
		if( bottom <= up.tail->bottom )
		{
			up.tail->top = top;
			up.tail->bottom = bottom;
			up.tail->vol += vol;

			up.tail->uuid.uuid = uuid;

			return up.tail; //前向包含，合并K线
		}
	}

	int merge_flag = 0;


	do
	{
		merge_flag = 1;
		long diff = top - up.tail->top;
		if( diff < (avg.latest.AvgA) / 4 )
			break;
		if( diff < (up.tail->top - up.tail->bottom) / 4 )
			break;
		merge_flag = 0;

/*		diff = bottom - up.tail->bottom;
		if( ( diff > (up.tail->top - up.tail->bottom) / 3 ) && ( diff > up.avg/2 ) )
			break;*/
	}while(0);

	unsigned int index = up.tail->index+1;
	up.tail = new MergeKlineInfo() ;
	up.list->PutTail(up.tail);

	up.tail->dir = 1;
	up.tail->index = index;

	up.tail->top = top;
	up.tail->bottom = bottom;
	up.tail->vol = vol;
	up.tail->uuid.uuid = uuid;

	up.tail->need_merge = merge_flag;

	if( !merge_flag )
	{
		if( (int)up.list->Count() > up.limit )
		{
			delete up.list->Head(0);

			MergeKlineInfo * temp = (MergeKlineInfo *)up.list->Head(0);
			up.uuid.uuid = temp->uuid.uuid;
			up.bottom = temp->bottom;
		}
		return up.tail;
	}
	return up.tail;

}

MergeKlineInfo * MergeKline::doUpdateDown(long long uuid,long long top,long long bottom,long vol)
{
	if( !down.tail )	//当没有数据时，任何一K线
		return ResetDown(uuid,top,bottom,vol);

	do
	{
		if( trend > 0 )
		{
			if ( top > down.top )
			{
				if( top < up.tail->top )
					return 0; //当前趋势为上行，则下行数据为子集，不用判断是否被打断,此时数据被丢弃即可
				//上升趋势创新高，重置下行数据初始值
				down.list->RemoveAll();
				down.tail = 0;
				return ResetDown(uuid,top,bottom,vol);
			}
			break;
		}
		if( top <= down.top )
			break;

		//当前下降趋势被终结，重置上升数据
		trend = 0;
		down.list->RemoveAll();
		down.tail = 0;
		return ResetDown(uuid,top,bottom,vol);
	}while(0);


	if( bottom >= down.tail->bottom )
		return 0; //不需要

/*	if( top < down.tail->bottom )
		top = down.tail->bottom;*/

	if( top > down.tail->top )
		top = down.tail->top;


	down.bottom = bottom;


	if( top > down.tail->top )
	{
		top = down.tail->top;
	}

	long long diff = down.tail->bottom - bottom ;
	if( 2*diff < avg.latest.AvgA )
	{
		MergeKlineInfo * temp = (MergeKlineInfo *)down.tail->Pre();

		while( temp )
		{
			if( top < temp->top )
				break;
			down.tail->index = temp->index;
			MergeKlineInfo * del = temp;
			temp = (MergeKlineInfo *)temp->Pre();
			down.tail->vol += del->vol;
			delete del;
		}
	}

	if( down.tail->need_merge )
	{
		down.tail->bottom = bottom;

		down.tail->vol += vol;
		if( top > down.tail->top )
			down.tail->top = top;

		//检查是否还需要该标记
		MergeKlineInfo *temp = (MergeKlineInfo *)down.tail->Pre();
		if( !temp )
			return down.tail;

		do
		{
			long diff = temp->bottom - bottom;
			if( diff > (temp->top - temp->bottom) / 4 )
			{
				down.tail->need_merge = 0;
				break;
			}

		}while(0);

		if( down.tail->need_merge )
			return down.tail;

		if( (int)down.list->Count() > down.limit )
		{
			delete down.list->Head(0);
			MergeKlineInfo * temp = (MergeKlineInfo *)down.list->Head(0);
			down.uuid.uuid = temp->uuid.uuid;
			down.top = temp->top;
		}
		return down.tail;
	}

	if( top >= down.tail->top )
	{
		//合并
		if( 2*diff < avg.latest.AvgA )
		{
			down.tail->top = top;
			down.tail->bottom = bottom;
			down.tail->vol += vol;

			down.tail->uuid.uuid = uuid;

			return down.tail;
		}
	}

	//K线下降，入队列
	int merge_flag = 0;

	do
	{
		merge_flag = 1;
		long diff = down.tail->bottom - bottom;

		if( diff < (down.tail->top - down.tail->bottom) / 4 )
			break;
		if( diff < avg.latest.AvgA / 4 )
			break;

		merge_flag = 0;
	}while(0);

	unsigned int index = down.tail->index + 1;
	down.tail = new MergeKlineInfo() ;
	down.list->PutTail(down.tail);
	down.tail->dir = -1;
	down.tail->top = top;
	down.tail->bottom = bottom;
	down.tail->vol = vol;
	down.tail->index = index;

	down.tail->need_merge = merge_flag;
	down.tail->uuid.uuid = uuid;

	if( !merge_flag )
	{
		if( (int)down.list->Count() > down.limit )
		{
			delete down.list->Head(0);
			MergeKlineInfo * temp = (MergeKlineInfo *)down.list->Head(0);
			down.uuid.uuid = temp->uuid.uuid;
			down.top = temp->top;
		}

		return down.tail;
	}
	return down.tail;
}

void MergeKline::doSpliteUp(MergeKlineInfo * temp_up)
{
	if ( (up.tail->top - up.tail->bottom) < 3*avg.latest.AvgA)
		return;

	long long v = up.tail->top - (up.tail->top - up.tail->bottom)/2;

	MergeKlineInfo * temp = (MergeKlineInfo*)temp_up->Pre();

	do
	{
		if( !temp )
			break;
		if( v > (temp->top + avg.latest.AvgA/4 ) )
		{
			temp = 0;
			break;
		}
		//此时，只要保留最后一根，调整低值即可
		temp_up->bottom = v;

//		E15_Debug::PrintfNT(0,"******** 上升K被拆分 [%lld,%lld] --> [%lld,%lld]\n",temp->bottom,temp->top,up.tail->bottom,up.tail->top);
		return ;
	}while(0);


	temp = new MergeKlineInfo;
	temp->index = up.tail->index + 1;
	temp->trend = trend;
	temp->uuid.uuid = up.tail->uuid.uuid;
	temp->top = up.tail->top;
	temp->bottom = v;
	temp->dir = 1;
	temp->vol = up.tail->vol /2 ;

	up.tail->top = temp->bottom;
	up.tail->vol = temp->vol;

	temp_up = temp;
	temp = up.tail;
	up.list->PutTail(temp_up);
	up.tail = temp_up;

	up.tail->twins = 1;
//	E15_Debug::PrintfNT(0,"******** 上升K被拆分 [%lld,%lld] --> [%lld,%lld]\n",temp->bottom,temp->top,up.tail->bottom,up.tail->top);


	if( (int)up.list->Count() > up.limit )
	{
		delete up.list->Head(0);

		MergeKlineInfo * temp = (MergeKlineInfo *)up.list->Head(0);
		up.uuid.uuid = temp->uuid.uuid;
		up.bottom = temp->bottom;
	}

}

void MergeKline::doSpliteDown(MergeKlineInfo * temp_down)
{
	if ( (down.tail->top - down.tail->bottom) < 3*avg.latest.AvgA )
		return;

	long long v = down.tail->bottom + (down.tail->top - down.tail->bottom)/2;

	MergeKlineInfo * temp = (MergeKlineInfo*)temp_down->Pre();
	do
	{
		if( !temp )
			break;
		if( (v+ avg.latest.AvgA/4) < temp->bottom )
			break;

		//此时，只要保留最后一根，调整低值即可
		temp_down->top = v;
//		E15_Debug::PrintfNT(0,"----------下降K被拆分 [%lld,%lld]-->[%lld,%lld]\n",temp->top,temp->bottom,down.tail->top,down.tail->bottom);
		return;
	}while(0);

	temp = new MergeKlineInfo;
	temp->index = down.tail->index + 1;
	temp->trend = trend;
	temp->uuid.uuid = down.tail->uuid.uuid;
	temp->bottom = down.tail->bottom;
	temp->top = v;
	temp->dir = -1;
	temp->vol = down.tail->vol /2 ;

	down.tail->bottom = temp->top;
	down.tail->vol = temp->vol;

	temp_down = temp;
	temp = down.tail;
	down.list->PutTail(temp_down);
	down.tail = temp_down;

	down.tail->twins = 1;
//	E15_Debug::PrintfNT(0,"----------下降K被拆分 [%lld,%lld]-->[%lld,%lld]\n",temp->top,temp->bottom,down.tail->top,down.tail->bottom);
	//大K线拆分成2根K线
	if( (int)down.list->Count() > down.limit )
	{
		delete down.list->Head(0);
		MergeKlineInfo * temp = (MergeKlineInfo *)down.list->Head(0);
		down.uuid.uuid = temp->uuid.uuid;
		down.top = temp->top;
	}

}


void MergeKline::CheckSpliteUp(MergeKlineInfo * temp_up)
{
	if( !temp_up )
		return ;
	temp_up->trend = trend;
	if( temp_up->need_merge )
		return ;

	doSpliteUp(temp_up);

	if( up.avg == 0 )
		up.avg = up.tail->top - up.tail->bottom;
	else
		up.avg = (up.avg * 31 + up.tail->top - up.tail->bottom) / 32 ;

}

void MergeKline::CheckSpliteDown(MergeKlineInfo * temp_down)
{
	if( !temp_down )
		return ;

	temp_down->trend = trend;
	if( temp_down->need_merge )
		return;

	doSpliteDown(temp_down);

	if( down.avg == 0 )
		down.avg = down.tail->top - down.tail->bottom;
	else
		down.avg = (down.avg * 31 + down.tail->top - down.tail->bottom) / 32 ;

}

MergeKlineInfo *  MergeKline::Update(long long uuid,long long top,long long bottom,long vol)
{
	MergeKlineInfo * k = realUpdate(uuid,top,bottom,vol);
	if( !k )
		return 0;

	MergeKlineInfo * temp = 0;
	if( k->dir < 0 )
		temp = (MergeKlineInfo *)down.tail->Pre();
	else
		temp = (MergeKlineInfo *)up.tail->Pre();

	if( !temp )
		return k;

#ifdef Merge_Kline_Print
	if( k->dir < 0 )
	{
		if( k->trend > 0  )
		{

			E15_Debug::PrintfNT(0, "上升趋势[%lld,%lld]::反向K线 [%u:%03u]/%02u [%lld,%lld]-->[%lld,%lld] ,avg = %lld\n",
					up.bottom,up.top,k->uuid.day,k->uuid.seq,k->index,
					temp->top,temp->bottom,k->top,k->bottom,
					avg.latest.AvgA);
		}
		else
		{
			E15_Debug::PrintfNT(0, "下降趋势[%lld,%lld]::顺势K线 [%u:%03u]/%02u [%lld,%lld]-->[%lld,%lld] ,avg = %lld\n",
					down.top,down.bottom,k->uuid.day,k->uuid.seq,k->index,
					temp->top,temp->bottom,k->top,k->bottom,
					avg.latest.AvgA);
		}
	}
	else
	{
		if( k->trend > 0 )
		{
			E15_Debug::PrintfNT(0, "上升趋势[%lld,%lld]::顺势K线 [%u:%03u]/%02u [%lld,%lld]-->[%lld,%lld] ,avg = %lld\n",
					up.bottom,up.top,k->uuid.day,k->uuid.seq,k->index,
					temp->bottom,temp->top,k->bottom,k->top,avg.latest.AvgA);
		}
		else
		{
			E15_Debug::PrintfNT(0, "下降趋势[%lld,%lld]::反向K线 [%u:%03u]/%02u [%lld,%lld]-->[%lld,%lld] ,avg = %lld\n",
					down.top,down.bottom,k->uuid.day,k->uuid.seq,k->index,
					temp->bottom,temp->top,k->bottom,k->top,avg.latest.AvgA);

		}
	}
#endif
	return k;

}

MergeKlineInfo *  MergeKline::realUpdate(long long uuid,long long top,long long bottom,long vol)
{
	MergeKlineInfo * temp_up = 0;
	MergeKlineInfo * temp_down = 0;
	if( trend >= 0  )
	{
		temp_up = doUpdateUp(uuid,top,bottom,vol);
		temp_down = doUpdateDown(uuid,top,bottom,vol);
	}
	else
	{
		temp_down = doUpdateDown(uuid,top,bottom,vol);
		temp_up = doUpdateUp(uuid,top,bottom,vol);
	}

	do
	{
		if( trend != 0 )
			break;
		//进行趋势判定
		long long a = up.top - up.bottom;
		long long b = down.top - down.bottom;
		if( a == b )
			break;

		if( a > b )
			trend = 1;
		else
			trend = -1;

		up.tail->trend = trend;
		down.tail->trend = trend;

	}while(0);

	CheckSpliteUp(temp_up);
	CheckSpliteDown(temp_down);

	if( trend == 0 )
		return 0;

	if( trend > 0 )
	{
		if( temp_up )
			return up.tail;
		if( temp_down )
			return down.tail;
	}
	if( temp_down )
		return down.tail;
	if( temp_up )
		return up.tail;

	return 0;
}

MergeKlineInfo *  MergeKline::Update(long long uuid,DiaKline * k,long vol)
{
	if( 5*(k->max_item.price - k->min_item.price) > avg.latest.AvgA )
	{
		StrategyKlineInfo * kline = new StrategyKlineInfo;
		kline->Amplitude = k->max_item.price - k->min_item.price;
		kline->top = k->max_item.price;
		kline->bottom = k->min_item.price;
		kline->vol = vol;
		kline->type = k->close_item.price > k->open_item.price ? 1 : -1;

		delete avg.Update(kline);
	}
	return Update(uuid,k->max_item.price,k->min_item.price,vol);
}

int MergeKline::CheckPrice(long long price)
{
	if( trend == 0 )
		return 0;

	if( trend > 0 )
	{
		if( price >= up.bottom )
			return trend;

		up.list->RemoveAll();
		up.tail = 0;

		trend = 0;
		if( down.list->Count() > 1 )
			trend = -1;

		up.bottom = price;
		up.top = price;

		return trend;
	}

	if( price <= down.top )
		return trend;

	down.list->RemoveAll();
	down.tail = 0;

	trend = 0;
	if( up.list->Count() > 1 )
		trend = 1;
	down.top = price;
	down.bottom = price;

	return trend;
}

int MergeKline::CheckPrice(MarketDepthData2 * depth) //检查当前趋势是否终结
{
	return CheckPrice( depth->base.nPrice);
}

