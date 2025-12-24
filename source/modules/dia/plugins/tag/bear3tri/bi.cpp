#include <string.h>
#include "bear3tri.h"


E15_K_TopBottom * Bear3TriHandler::CheckTopBottom(DiaDriverData * driver)
{
	DiaKlineData * kline = (DiaKlineData *)driver->data;
	if( kline->base._state != 2 )
		return 0;

	k_tail = new E15_K_Item;
	k_tail->base = kline->base;
	k_tail->kline = kline->kdata;
	k_tail->kindex = k_seq++;
	kline_list->PutTail(k_tail);

	if( kline_list->Count() > 32 )
		delete kline_list->Head(0);

	do
	{
		if( kline_h_avg == 0 )
		{
			kline_h_avg = k_tail->kline.max_item.price - k_tail->kline.min_item.price;
			break;
		}
		long long h = k_tail->kline.max_item.price - k_tail->kline.min_item.price;
		if( h > 2*kline_h_avg )
			h = 2* kline_h_avg;
		if( kline_list->Count() >= 32 )
		{
			if( h > 2*kline_h_avg )
				h = 2* kline_h_avg;
		}

		kline_h_avg = 2*h + 62 * kline_h_avg;
		kline_h_avg >>= 6;
	}while(0);

/*
 * //每次切换参考点时再删除前面的K线，方便计算位置
	if( kline_list->Count() > 16 )
		delete kline_list->Head(0);
*/
	do
	{
		if( !tb_current )
			break;
		if( tb_current->type > 0 )
		{
			if( k_tail->kline.max_item.price < tb_current->value )
				break;
			tb_current->value = k_tail->kline.max_item.price;
			ref_type = 1;
			ref_k = k_tail;
			return 0;
		}

		if( k_tail->kline.min_item.price > tb_current->value )
			break;
		tb_current->value = k_tail->kline.min_item.price;
		ref_type = -1;
		ref_k = k_tail;
		return 0;
	}while(0);

	if( !ref_k )
	{
		ref_k = k_tail;
		if( !tb_current )
			return 0;
		if( tb_current->type > 0 )
		{
			if( k_tail->kline.min_item.price >= tb_current->ref_val )
			{
				tb_current->ref_val =  k_tail->kline.min_item.price;
				return 0;
			}
			ref_type = -1;
		}
		else
		{
			if( k_tail->kline.max_item.price <= tb_current->ref_val )
			{
				tb_current->ref_val =  k_tail->kline.max_item.price;
				return 0;
			}
			ref_type = 1;
		}
	}

	if( ref_type == 0 )
	{
		if( k_tail->kline.max_item.price > ref_k->kline.max_item.price )
			ref_type = 1;
		else if( k_tail->kline.min_item.price < ref_k->kline.min_item.price )
			ref_type = -1;
		ref_k = k_tail;
		if( !tb_current )
			return 0;
		if( tb_current->type != ref_type )
			return 0;
		ref_type = 0;
		return 0;
	}

	if( ref_type > 0 )
	{
		if( k_tail->kline.max_item.price >= ref_k->kline.max_item.price )
		{
			ref_k = k_tail;
			return 0;
		}
		if( !tb_current )
		{
			tb_current = new E15_K_TopBottom;
			tb_current->type = 1;

			tb_list->PutTail( tb_current );
			tb_cnt = tb_list->Count();

			tb_current->kindex = ref_k->kindex;
			tb_current->uuid.uuid = ref_k->base.uuid;
			tb_current->value = ref_k->kline.max_item.price;
			tb_current->ref_val = k_tail->kline.min_item.price;
			ref_type = 0;
			ref_k = 0;
			return tb_current;
		}
		//形成一个临时的高点
		if( tb_current->type > 0 )
		{
			//只能是更高的点，进行替换
			//先删除
			tb_current->kindex = ref_k->kindex;
			tb_current->uuid.uuid = ref_k->base.uuid;

			tb_current->value = ref_k->kline.max_item.price;
			tb_current->ref_val = k_tail->kline.min_item.price;
			ref_type = 0;
			ref_k = 0;

			return tb_current;
		}
		//新的高点
		tb_current = new E15_K_TopBottom;
		tb_list->PutTail( tb_current );
		tb_current->kindex = ref_k->kindex;

		tb_cnt = tb_list->Count();
		tb_current->type = 1;
		tb_current->uuid.uuid = ref_k->base.uuid;

		tb_current->value = ref_k->kline.max_item.price;
		tb_current->ref_val = k_tail->kline.min_item.price;
		ref_type = 0;
		ref_k = 0;
		return tb_current;
	}
	else
	{
		if( k_tail->kline.min_item.price <= ref_k->kline.min_item.price )
		{
			ref_k = k_tail;
			return 0;
		}
		if( !tb_current )
		{
			tb_current = new E15_K_TopBottom;

			tb_list->PutTail( tb_current );
			tb_cnt = tb_list->Count();
			tb_current->kindex = ref_k->kindex;
			tb_current->type = -1;
			tb_current->uuid.uuid = ref_k->base.uuid;

			tb_current->value = ref_k->kline.min_item.price;
			tb_current->ref_val = k_tail->kline.max_item.price;
			ref_type = 0;
			ref_k = 0;
			return tb_current;
		}
		//形成一个临时的高点
		if( tb_current->type < 0 )
		{
			//只能是更高的点，进行替换
			tb_current->kindex = ref_k->kindex;
			tb_current->uuid.uuid = ref_k->base.uuid;

			tb_current->value = ref_k->kline.min_item.price;
			ref_type = 0;
			ref_k = 0;
			tb_current->ref_val = k_tail->kline.max_item.price;
			return tb_current;
		}
		//形成新的低点
		tb_current = new E15_K_TopBottom;

		tb_list->PutTail( tb_current );
		tb_cnt = tb_list->Count();
		tb_current->kindex = ref_k->kindex;
		tb_current->type = -1;
		tb_current->uuid.uuid = ref_k->base.uuid;

		tb_current->value = ref_k->kline.min_item.price;
		tb_current->ref_val = k_tail->kline.max_item.price;

		ref_type = 0;
		ref_k = 0;
		return tb_current;
	}

	return 0;
}
