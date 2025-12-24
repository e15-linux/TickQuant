#include "cpoint.h"

#define c_on_same_top_val_index 2
E15_K_Item * Bear3Cpoint::CheckTop(E15_K_Item * k)
{
	E15_K_Item * ret = 0;
	if( !top.ref )
	{
		//初始化参考点
		top.ref = k;
		return 0;
	}

	if( top.ref->kline.max_item.price == k->kline.max_item.price )
	{
		//当前K最高点与前K最高点相等
		top.ref = k;
		top.equal++;
		if( top.equal < (c_on_same_top_val_index -1) )
			return 0;
		//至少有3个相等了
		if( top.ack )
			return 0; //已经确定为C点了
		//3个相等，确定为C点
		top.ack = 1;
		return top.ref;
	}

	if( top.ref->kline.max_item.price < k->kline.max_item.price )
	{
		//当前K最高点比前K最高点大,重新定参考点
		top.equal = 0;
		top.ref = k;
		top.left = 1; //前参考点有效
		top.ack = 0;
		return 0;
	}

	do
	{
		if( top.ack )
			break;
		if( !top.left )
			break;
		ret = top.ref;
	}while(0);

	//当前K最高点比前K最高点小
	top.equal = 0;
	top.left = 0;
	top.ack = 0;
	top.ref = k;

	return ret;
}


E15_K_Item * Bear3Cpoint::CheckBottom(E15_K_Item * k)
{
	E15_K_Item * ret = 0;
	if( !bottom.ref )
	{
		//初始化参考点
		bottom.ref = k;
		return 0;
	}

	if( bottom.ref->kline.min_item.price == k->kline.min_item.price )
	{
		//当前K最低点与前K最低点相等
		bottom.ref = k;
		bottom.equal++;
		if( bottom.equal < (c_on_same_top_val_index -1) )
			return 0;
		//至少有3个相等了
		if( bottom.ack )
			return 0; //已经确定为C点了
		//3个相等，确定为C点
		bottom.ack = 1;
		return bottom.ref;
	}

	if( bottom.ref->kline.min_item.price > k->kline.min_item.price )
	{
		//当前K最低点比前K最低点小,重新定参考点
		bottom.ack = 0;
		bottom.equal = 0;
		bottom.ref = k;
		bottom.left = 1; //前参考点有效
		return 0;
	}

	do
	{
		if( bottom.ack )
			break;
		if( !bottom.left )
			break;
		ret = bottom.ref;
	}while(0);


	//当前K最高点比前K最高点小
	bottom.equal = 0;
	bottom.left = 0;
	bottom.ack = 0;
	bottom.ref = k;

	return ret;
}


Bear3Cpoint::Bear3Cpoint()
{
	top.ref = 0;
	top.left = 0;
	top.equal = 0;
	top.ack = 0;

	bottom.ref = 0;
	bottom.equal = 0;
	bottom.left = 0;
	bottom.ack = 0;
}

Bear3Cpoint::~Bear3Cpoint()
{
}

void Bear3Cpoint::Reset()
{
	top.ref = 0;
	top.left = 0;
	top.equal = 0;
	top.ack = 0;

	bottom.ref = 0;
	bottom.equal = 0;
	bottom.left = 0;
	bottom.ack = 0;
}

//为了及时做回踩信号，需要在C点左侧满足的情况下发出信号

E15_K_Item * Bear3Cpoint::CheckTopRef(E15_K_Item * k)
{
	E15_K_Item * ret = 0;
	if( !top.ref )
	{
		//初始化参考点
		top.ref = k;
		return 0;
	}

	if( top.ref->kline.max_item.price == k->kline.max_item.price )
	{
		//当前K最高点与前K最高点相等
		top.ref = k;
		top.equal++;
		if( top.equal < (c_on_same_top_val_index -1) )
		{
			if( top.left > 0 )
				return top.ref;
			return 0;
		}
		//至少有3个相等了
		if( top.ack )
			return 0; //已经确定为C点了
		//3个相等，确定为C点
		top.ack = 1;
		return top.ref;
	}

	if( top.ref->kline.max_item.price < k->kline.max_item.price )
	{
		//当前K最高点比前K最高点大,重新定参考点
		top.equal = 0;
		top.ref = k;
		top.left = 1; //前参考点有效
		top.ack = 0;
		return top.ref;
	}

	do
	{
		if( top.ack )
			break;
		if( !top.left )
			break;
		ret = top.ref;
	}while(0);

	//当前K最高点比前K最高点小
	top.equal = 0;
	top.left = 0;
	top.ack = 0;
	top.ref = k;

	return ret;
}

E15_K_Item * Bear3Cpoint::CheckBottomRef(E15_K_Item * k)
{
	E15_K_Item * ret = 0;
	if( !bottom.ref )
	{
		//初始化参考点
		bottom.ref = k;
		return 0;
	}

	if( bottom.ref->kline.min_item.price == k->kline.min_item.price )
	{
		//当前K最低点与前K最低点相等
		bottom.ref = k;
		bottom.equal++;
		if( bottom.equal < (c_on_same_top_val_index -1) )
		{
			if( bottom.left )
				return bottom.ref;
			return 0;
		}
		//至少有3个相等了
		if( bottom.ack )
			return 0; //已经确定为C点了
		//3个相等，确定为C点
		bottom.ack = 1;
		return bottom.ref;
	}

	if( bottom.ref->kline.min_item.price > k->kline.min_item.price )
	{
		//当前K最低点比前K最低点小,重新定参考点
		bottom.ack = 0;
		bottom.equal = 0;
		bottom.ref = k;
		bottom.left = 1; //前参考点有效
		return k;
	}

	do
	{
		if( bottom.ack )
			break;
		if( !bottom.left )
			break;
		ret = bottom.ref;
	}while(0);


	//当前K最高点比前K最高点小
	bottom.equal = 0;
	bottom.left = 0;
	bottom.ack = 0;
	bottom.ref = k;

	return ret;
}


void Bear3Cpoint::ResetTopAck()
{
	top.ack = 0;
}

void Bear3Cpoint::ResetBottomAck()
{
	bottom.ack = 0;
}
