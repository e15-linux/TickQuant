#include <string.h>

#include "E15_debug.h"

#include "x3bs.h"


void Bear3BackStrokeHandler::Init(E15_ContractInfo *ins,DiaType * driver,DiaType * self,DiaHistoryNeed * history) //初始化，加载历史数据等操作
{
}


DiaData * Bear3BackStrokeHandler::OnData(DiaDriverData * driver)
{
	do
	{
		DiaKlineData * kline = (DiaKlineData *)driver->data;
		if( kline->base._state != 2 )
			break ;

		long long h = kline->kdata.max_item.price -kline->kdata.min_item.price;
		if( !kavg )
			kavg = h;
		else if( h > 0 )
		{
			kavg = (62*kavg + 2* h) >> 6;
		}
		k_tail = new E15_K_Item;
		k_tail->base = kline->base;
		k_tail->kline = kline->kdata;

		kline_list->PutTail(k_tail);
		cur_uuid.uuid = k_tail->base.uuid;

		if( kline_list->Count() > 16 )
			delete kline_list->Head(0);
	}while(0);

	if( pbx_dir < 0 )
		checkSellBackStroke(driver);
	else if( pbx_dir > 0 )
		checkBuyBackStroke(driver);

	return 0;
}

DiaData * Bear3BackStrokeHandler::OnTag(DiaDriverData * driver)
{
	if( cur_uuid.uuid != driver->tag->base.uuid )
	{
		pbx_init = 0;
		cur_uuid.uuid = driver->tag->base.uuid;
	}



	if( pbx_init < 3 )
	{
		pbx[pbx_init].param = driver->tt->param;
		pbx[pbx_init].value = driver->tag->base._value;
		pbx_init++;
		if( pbx_init < 3 )
			return 0;

		int pbx_64_old = pbx_6_14;
		if( pbx[1].value > pbx[2].value )
			pbx_6_14 = 1;
		else if( pbx[1].value < pbx[2].value )
			pbx_6_14 = -1;
		else
			pbx_6_14 = 0;
		if( pbx_64_old != pbx_6_14 )
		{
			pbx_cross = pbx[2].value;
			cross_index = 1;
		}
		else
			cross_index++;

		int direct = 0;
		if( pbx[0].value > pbx[1].value && pbx[1].value > pbx[2].value )
			direct = 1;
		else if( pbx[0].value < pbx[1].value && pbx[1].value < pbx[2].value )
			direct = -1;

		if( direct != pbx_dir )
		{
			pbx_dir = direct;
		}
	}
	k_tail->pbx4 = pbx[0].value;
	k_tail->pbx14 = pbx[2].value;
	checkKline(driver);
	pbx_init = 0;
	return 0;
}

void Bear3BackStrokeHandler::checkKline(DiaDriverData * driver)
{
	E15_K_Item * ch = cpoint.CheckTopRef(k_tail);
	E15_K_Item * cl = cpoint.CheckBottomRef(k_tail);

	if( ch )
	{
		sell.ref = 0;
	}
	if( cl )
		buy.ref = 0;
	do
	{
		if( !ch )
			break;
		if( pbx_dir >= 0 )
			break;
		if( cross_index < 3 )
			break;
		if( cross_index > 32 )
			break;

		if( ch->kline.max_item.price > pbx_cross )
			break;
		if( (pbx[2].value - pbx[1].value ) >  2*kavg )
			break;
/*
		if( ch->base.uuid < k_tail->base.uuid )
			break;
*/
		if( ch->kline.max_item.price < ch->pbx4 ) //pbx[0].value )
			break ;
/*		if( ch->kline.max_item.price > ch->pbx14 ) // pbx[2].value )
			break ;*/
		if( ch->kline.close_item.price >= ch->pbx4 ) //pbx[0].value )
			break ;
		if( ch->kline.open_item.price >= ch->pbx4 ) // pbx[0].value )
			break ;

		if( (pbx_cross - ch->kline.min_item.price ) > 8* kavg )
			break;

		sell.ref = ch;
	}while(0);



	do
	{
		if( !cl )
			break;
		if( pbx_dir <= 0 )
			break;
		if( cross_index < 3 )
			break;
		if( cross_index > 32 )
			break;

		if( cl->kline.min_item.price < pbx_cross )
			break;
		if( (pbx[1].value - pbx[2].value ) >  2*kavg )
			break;

/*		if( cl->base.uuid < k_tail->base.uuid )
			break;*/
		if( cl->kline.min_item.price > cl->pbx4) //pbx[0].value )
			break ;
/*		if( cl->kline.min_item.price < cl->pbx14 ) // pbx[2].value )
			break ;*/
		if( cl->kline.close_item.price <= cl->pbx4 ) //pbx[0].value )
			break ;
		if( cl->kline.open_item.price <= cl->pbx4 ) //pbx[0].value )
			break ;
		if( (cl->kline.max_item.price - pbx_cross) > 8*kavg )
			break;
		buy.ref = cl;
	}while(0);
}


void Bear3BackStrokeHandler::checkSellBackStroke(DiaDriverData * driver)
{
	if( !sell.ref )
		return ;
	if( pbx_dir >= 0 )
		return ;

	E15_K_Item * ch = sell.ref;
	DiaKlineData * kline = (DiaKlineData *)driver->data;

	if( sell.uuid.uuid == sell.ref->base.uuid)
	{
		if( sell.ref->base.uuid < cur_uuid.uuid )
			return ;

		if( kline->kdata.max_item.price >= ch->kline.max_item.price )
		{
		    tag.base.uuid = sell.uuid.uuid;
		    tag.base._type = -1;
		    tag.base._state = 2;
		    tag.base._value = ch->kline.min_item.price ;
		    tag.base._param = 0;
			TrigerNotify(driver, &tag, 0); //删除该信号
			sell.ref = 0;
		}
		return ;
	}

	if( driver->depth_info->tickdata->base->nPrice >= ch->kline.min_item.price )
		return ;
	if( kline->kdata.max_item.price >= ch->kline.max_item.price )
	{
		sell.ref = 0;
		return ;
	}

	sell.uuid.uuid = sell.ref->base.uuid;
	//产生一个卖信号
    tag.base.uuid = sell.uuid.uuid;
    tag.base._type = -1;
    tag.base._state = 2;
    tag.base._value = ch->kline.min_item.price ;
    tag.base._param = 0;
	TrigerNotify(driver, &tag, 1);

	E15_Debug::Printf(0, "[%u:%u] %ld %s BackStroke sell %lld \n",
			buy.uuid.day,buy.uuid.seq,
			driver->dt->param,driver->dt->name,
			tag.base._value);
}

void Bear3BackStrokeHandler::checkBuyBackStroke(DiaDriverData * driver)
{
	if( !buy.ref )
		return ;
	if( pbx_dir <= 0 )
		return ;


	E15_K_Item * ch = buy.ref;
	DiaKlineData * kline = (DiaKlineData *)driver->data;

	if( buy.uuid.uuid == buy.ref->base.uuid)
	{
		if( buy.ref->base.uuid < cur_uuid.uuid )
			return ;
		if( kline->kdata.min_item.price <= ch->kline.min_item.price )
		{
			//产生一个买信号
		    tag.base.uuid = buy.uuid.uuid;
		    tag.base._type = 1;
		    tag.base._state = 2;
		    tag.base._value = ch->kline.max_item.price ;
		    tag.base._param = 0;
			TrigerNotify(driver, &tag, 0); //删除该信号

			buy.ref = 0;
		}
		return ;//已经产生信号，需要消除无效信号
	}

	if( driver->depth_info->tickdata->base->nPrice <= ch->kline.max_item.price )
		return ;
	if( kline->kdata.min_item.price <= ch->kline.min_item.price )
	{
		buy.ref = 0;
		return ;
	}

	buy.uuid.uuid = buy.ref->base.uuid;
	//产生一个买信号
    tag.base.uuid = buy.uuid.uuid;
    tag.base._type = 1;
    tag.base._state = 2;
    tag.base._value = ch->kline.max_item.price ;
    tag.base._param = 0;
	TrigerNotify(driver, &tag, 1);

	E15_Debug::Printf(0, "[%u:%u] %ld %s BackStroke buy %lld \n",
			buy.uuid.day,buy.uuid.seq,
			driver->dt->param,driver->dt->name,
			tag.base._value);

}


Bear3BackStrokeHandler::Bear3BackStrokeHandler()
{
	kline_list = new E15_Queue(0,0);	// 需要记录的K线列表
	k_tail = 0;

	pbx_init = 0;
	for( int i=0; i< 3; i++ )
	{
		pbx[i].value = 0;
		pbx[i].param = 0;
	}
	cur_uuid.uuid = 0;

	pbx_dir = 0;
	pbx_cross = 0;

	sell.ref = 0;
	sell.uuid.uuid = 0;

	buy.ref = 0;
	buy.uuid.uuid = 0;
	kavg = 0;
	pbx_6_14 = 0;
	cross_index = 0;
}

Bear3BackStrokeHandler::~Bear3BackStrokeHandler()
{
	delete kline_list ;	// 需要记录的K线列表
}

void Bear3BackStrokeHandler::Reset()
{
	cpoint.Reset();
	pbx_init = 0;
	for( int i=0; i< 3; i++ )
	{
		pbx[i].value = 0;
		pbx[i].param = 0;
	}
	cur_uuid.uuid = 0;

	pbx_dir = 0;
	pbx_cross = 0;

	sell.ref = 0;
	sell.uuid.uuid = 0;

	buy.ref = 0;
	buy.uuid.uuid = 0;
	kavg = 0;

	pbx_6_14 = 0;
	cross_index = 0;

}


DiaHandler * CreateDiaHandler()
{
    return new Bear3BackStrokeHandler;
}


static DiaTypeInfo l_info = {DiaDrawType_Tag,0,0,-1,1};

E15_dia_plugin_API const DiaTypeInfo * GetDiaTypeInfo()
{
	return &l_info;
}
