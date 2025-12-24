#include <string.h>
#include "bear3C.h"

static DiaTypeInfo l_info = {DiaDrawType_Tag,0,0,-1,1};

E15_dia_plugin_API const DiaTypeInfo * GetDiaTypeInfo()
{
	return &l_info;
}

void Bear3CHandler::Init(E15_ContractInfo *ins,DiaType * driver,DiaType * self,DiaHistoryNeed * history) //初始化，加载历史数据等操作
{
	type = self->param;
}

DiaData * Bear3CHandler::OnData(DiaDriverData * driver)
{
	DiaKlineData * kline = (DiaKlineData *)driver->data;
	if( kline->base._state != 2 )
		return 0;

	k_tail = new E15_K_Item;
	k_tail->base = kline->base;
	k_tail->kline = kline->kdata;

	kline_list->PutTail(k_tail);

	if( kline_list->Count() > 16 )
		delete kline_list->Head(0);

	E15_K_Item * c = 0;
	do
	{
		if( type < 1 )
			break;
		c = cpoint.CheckTop(k_tail);
		if( !c )
			break;
		tb_tag.base.uuid = c->base.uuid;
		tb_tag.base._type = 1;
		tb_tag.base._state = 2;
		tb_tag.base._value = c->kline.max_item.price;
		tb_tag.base._param = 0;
		TrigerNotify(driver,&tb_tag,1);//增加新的
	}while(0);

	do
	{
		if( type > 0 )
			break;
		c = cpoint.CheckBottom(k_tail);
		if( !c )
			break;
		tb_tag.base.uuid = c->base.uuid;
		tb_tag.base._type = -1;
		tb_tag.base._state = 2;
		tb_tag.base._value = c->kline.min_item.price;
		tb_tag.base._param = 0;

		TrigerNotify(driver,&tb_tag,1);//增加新的
	}while(0);

	return 0;
}


Bear3CHandler::Bear3CHandler()
{
	kline_list = new E15_Queue(0,0);	// 需要记录的K线列表
	k_tail = 0;

}

Bear3CHandler::~Bear3CHandler()
{
	delete kline_list ;	// 需要记录的K线列表
}

void Bear3CHandler::Reset()
{
}


DiaHandler * CreateDiaHandler()
{
    return new Bear3CHandler;
}
