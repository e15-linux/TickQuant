#include "E15_debug.h"

#include "quick_ref.h"
#include "kline_data.h"

#define QuickClose_RefCnt 3
#define QuickReOpen_RefCnt 4

QuickRef::QuickRef()
{
	dir = 0;
	up = new E15_Queue(0,0);
	down = new E15_Queue(0,0);
}

QuickRef::~QuickRef()
{
	delete up;
	delete down;
}


void QuickRef::Reset(int _dir)
{
	dir = _dir;
	up->RemoveAll();
	down->RemoveAll();
}

void QuickRef::Update(DiaKline * kline)
{
	if( !dir )
		return ;

	if( dir > 0 )
		UpdateBuy(kline->max_item.price,kline->min_item.price);

	else
		UpdateSell(kline->max_item.price,kline->min_item.price);
}

void QuickRef::Update(long long max_item,long long min_item)
{
	if( !dir )
		return ;

	if( dir > 0 )
		UpdateBuy(max_item,min_item);

	else
		UpdateSell(max_item,min_item);
}

void QuickRef::UpdateBuyDown(long long max_item,long long min_item)
{
	StrategyKlineInfo * temp ;
	if( down->Count() == 0 )
	{
		temp = new StrategyKlineInfo;
		temp->top = 	max_item;
		temp->bottom = 	min_item;

		reopen_price = temp->top;
		bottom = temp->bottom;

		down->PutTail(temp);

		return ;
	}

	if( min_item <= bottom )
	{
		//新增的下降线
		temp = (StrategyKlineInfo*)down->Head(0);
		if( !temp )
		{
			E15_Debug::Printf(0,"########## error 2\n");
		}
		while( temp )
		{
			temp->type = 0;
			temp = (StrategyKlineInfo*)temp->Next();
		}

		temp = new StrategyKlineInfo;
		temp->top = 		max_item;
		temp->bottom = 	min_item;

		temp->type = 1;
		bottom = temp->bottom;
		down->PutTail(temp);

		if( down->Count() > QuickReOpen_RefCnt )
			delete down->Head(0);

		temp = (StrategyKlineInfo * )down->Head(0);
		reopen_price = bottom;

		while(temp )
		{
			if( temp->top > reopen_price )
				reopen_price = temp->top;

			temp = (StrategyKlineInfo * )temp->Next();
		}

		return ;
	}

	if( down->Count() < QuickReOpen_RefCnt )
	{
		temp = new StrategyKlineInfo;
		temp->top = 		max_item;
		temp->bottom = 	min_item;
		down->PutTail(temp);

		if( temp->top > reopen_price )
			reopen_price = temp->top;

		return ;
	}

	temp = (StrategyKlineInfo * )down->Head(0);
	if( temp->type )
		return ;

	delete temp;

	temp = new StrategyKlineInfo;
	temp->top = 		max_item;
	temp->bottom = 	min_item;
	down->PutTail(temp);

	temp = (StrategyKlineInfo * )down->Head(0);
	reopen_price = bottom;


	while(temp )
	{
		if( temp->top > reopen_price )
			reopen_price = temp->top;

		temp = (StrategyKlineInfo * )temp->Next();
	}

}

void QuickRef::UpdateBuy(long long max_item,long long min_item)
{
	StrategyKlineInfo * temp = 0;
	if( up->Count() == 0 )
	{
		UpdateBuyDown(max_item,min_item);

		temp = new StrategyKlineInfo;
		temp->top = 		max_item;
		temp->bottom = 	min_item;

		temp->type = 1;
		close_price = temp->bottom;

		top = temp->top;
		bottom = temp->bottom;

		up->PutTail(temp);

		return ;
	}

	do
	{
		//检查包含关系
		temp = (StrategyKlineInfo*)up->Tail(0);

		if( temp->top >= max_item && temp->bottom <= min_item)
			return ; //后向包含，则忽略该最新的数据
		if( temp->top >= max_item )
			break;
		if( temp->bottom <= min_item)
			break;

		//前向包含
		down->Clear();
		UpdateBuyDown(max_item,min_item);

		temp->top = max_item;
		temp->bottom = min_item;

		if(  min_item < close_price )
			close_price = min_item;
		return ;
	}while(0);


	if( max_item >= top )
	{
		down->Clear();
		UpdateBuyDown(max_item,min_item);

		temp = (StrategyKlineInfo*)up->Head(0);
		if( !temp )
		{
			E15_Debug::Printf(0,"########## error 4\n");
		}
		while( temp )
		{
			temp->type = 0;
			temp = (StrategyKlineInfo*)temp->Next();
		}

		temp = new StrategyKlineInfo;
		temp->top = 		max_item;
		temp->bottom = 	min_item;

		top = temp->top;
		temp->type = 1; //最大值

		up->PutTail(temp);

		if( up->Count() > QuickClose_RefCnt )
			delete up->Head(0); //删除多余数据

		temp = (StrategyKlineInfo * )up->Head(0);
		close_price = top;

		while(temp )
		{
			if( temp->bottom < close_price )
				close_price = temp->bottom;

			temp = (StrategyKlineInfo * )temp->Next();
		}

		return ;
	}

	//处理down(reopen的价格参考线)
	UpdateBuyDown(max_item,min_item);

	if( up->Count() < QuickClose_RefCnt )
	{
		if( min_item < close_price )
			close_price = min_item;

		temp = new StrategyKlineInfo;
		temp->top = 	max_item;
		temp->bottom = 	min_item;

		up->PutTail(temp);

		return ;
	}

	temp = (StrategyKlineInfo * )up->Head(0);
	if( temp->type )
		return ;


	delete temp;

	temp = new StrategyKlineInfo;
	temp->top = 		max_item;
	temp->bottom = 	min_item;

	up->PutTail(temp);

	temp = (StrategyKlineInfo * )up->Head(0);
	close_price = top;

	while(temp )
	{
		if( temp->bottom < close_price )
			close_price = temp->bottom;

		temp = (StrategyKlineInfo * )temp->Next();
	}

}

void QuickRef::UpdateSellUp(long long max_item,long long min_item)
{
	StrategyKlineInfo * temp ;
	if( up->Count() == 0 )
	{
		temp = new StrategyKlineInfo;
		temp->top = 		max_item;
		temp->bottom = 	min_item;

		reopen_price = temp->bottom;
		top = temp->top;

		up->PutTail(temp);

		return ;
	}

	if( max_item >= top )
	{
		//新增的下降线

		temp = (StrategyKlineInfo*)up->Head(0);
		if( !temp )
		{
			E15_Debug::Printf(0,"########## error 1\n");
		}
		while( temp )
		{
			temp->type = 0;
			temp = (StrategyKlineInfo*)temp->Next();
		}

		temp = new StrategyKlineInfo;
		temp->top = 		max_item;
		temp->bottom = 	min_item;

		temp->type = 1;
		top = temp->top;
		up->PutTail(temp);

		if( up->Count() > QuickReOpen_RefCnt )
			delete up->Head(0);

		temp = (StrategyKlineInfo * )up->Head(0);
		reopen_price = top;

		while(temp )
		{
			if( temp->bottom < reopen_price )
				reopen_price = temp->bottom;

			temp = (StrategyKlineInfo * )temp->Next();
		}

		return ;
	}

	if( up->Count() < QuickReOpen_RefCnt )
	{
		temp = new StrategyKlineInfo;
		temp->top = 	max_item;
		temp->bottom = 	min_item;
		up->PutTail(temp);

		if( temp->bottom < reopen_price )
			reopen_price = temp->bottom;

		return ;
	}

	temp = (StrategyKlineInfo * )up->Head(0);
	if( temp->type )
		return ;

	delete temp;

	temp = new StrategyKlineInfo;
	temp->top = 	max_item;
	temp->bottom = 	min_item;
	up->PutTail(temp);

	temp = (StrategyKlineInfo * )up->Head(0);
	reopen_price = top;

	while(temp )
	{
		if( temp->bottom < reopen_price )
			reopen_price = temp->bottom;

		temp = (StrategyKlineInfo * )temp->Next();
	}
}

void QuickRef::UpdateSell(long long max_item,long long min_item)
{
	StrategyKlineInfo * temp ;
	if( down->Count() == 0 )
	{
		UpdateSellUp(max_item,min_item);
		temp = new StrategyKlineInfo;
		temp->top = 	max_item;
		temp->bottom = 	min_item;

		temp->type = 1;
		close_price = temp->top;

		top = temp->top;
		bottom = temp->bottom;

		down->PutTail(temp);
		return ;
	}

	do
	{
		//检查包含关系
		temp = (StrategyKlineInfo*)down->Tail(0);

		if( temp->top >= max_item && temp->bottom <= min_item)
		{
			return ; //后向包含，则忽略该最新的数据
		}
		if( temp->top >= max_item )
			break;
		if( temp->bottom <= min_item)
			break;

		//前向包含
		up->Clear();
		UpdateSellUp(max_item,min_item);

		temp->top = max_item;
		temp->bottom = min_item;

		if(  max_item > close_price )
			close_price = max_item;

		return ;
	}while(0);

	if( min_item <= bottom )
	{
		up->Clear();
		UpdateSellUp(max_item,min_item);

		temp = (StrategyKlineInfo*)down->Head(0);
		if( !temp )
		{
			E15_Debug::Printf(0,"########## error 3\n");
		}
		while( temp )
		{
			temp->type = 0;
			temp = (StrategyKlineInfo*)temp->Next();
		}

		temp = new StrategyKlineInfo;
		temp->top = 	max_item;
		temp->bottom = 	min_item;

		bottom = temp->bottom;
		temp->type = 1; //最大值

		down->PutTail(temp);



		if( down->Count() > QuickClose_RefCnt )
			delete down->Head(0); //删除多余数据

		temp = (StrategyKlineInfo * )down->Head(0);
		close_price = bottom;

		while(temp )
		{
			if( temp->top > close_price )
				close_price = temp->top;

			temp = (StrategyKlineInfo * )temp->Next();
		}

		return ;
	}

	//处理down(reopen的价格参考线)
	UpdateSellUp(max_item,min_item);

	if( down->Count() < QuickClose_RefCnt )
	{
		if( max_item > close_price )
			close_price = max_item;

		temp = new StrategyKlineInfo;
		temp->top = 	max_item;
		temp->bottom = 	min_item;

		down->PutTail(temp);

		return ;
	}

	temp = (StrategyKlineInfo * )down->Head(0);
	if( temp->type )
		return ;

	delete temp;

	temp = new StrategyKlineInfo;
	temp->top = 	max_item;
	temp->bottom = 	min_item;

	down->PutTail(temp);

	temp = (StrategyKlineInfo * )down->Head(0);
	close_price = bottom;

	while(temp )
	{
		if( temp->top > close_price )
			close_price = temp->top;

		temp = (StrategyKlineInfo * )temp->Next();
	}

}


long long QuickRef::GetReOpenPrice()
{
	if( dir == 0 )
		return 0;
	if( dir > 0 )
	{
		if( down->Count() < QuickReOpen_RefCnt )
			return 0;
		return reopen_price;
	}

	if( up->Count() < QuickReOpen_RefCnt)
		return 0;

	return reopen_price;
}

long long QuickRef::GetClosePrice()
{
	if( dir == 0 )
		return 0;
	if( dir > 0 )
	{
		if( up->Count() < QuickClose_RefCnt )
			return 0;
		return close_price;
	}

	if( down->Count() < QuickClose_RefCnt)
		return 0;

	return close_price;
}


