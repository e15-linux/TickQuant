#include <string.h>
#include "bear3bi.h"

static DiaTypeInfo l_info = {DiaDrawType_Tag,0,0,-1,1};

E15_dia_plugin_API const DiaTypeInfo * GetDiaTypeInfo()
{
	return &l_info;
}

void Bear3BiHandler::Init(E15_ContractInfo *ins,DiaType * driver,DiaType * self,DiaHistoryNeed * history) //初始化，加载历史数据等操作
{
}


DiaData * Bear3BiHandler::OnData(DiaDriverData * driver)
{
	DiaKlineData * kline = (DiaKlineData *)driver->data;
	if( kline->base._state != 2 )
		return 0;

	k_tail = new E15_K_Item;
	k_tail->base = kline->base;
	k_tail->kline = kline->kdata;

	kline_list->PutTail(k_tail);
	if( k_tail->base.suid.day > 20200902 && k_tail->base.suid.seq > 98 )
	{
		int debug = 1;
	}

	if( kline_list->Count() > 16 )
		delete kline_list->Head(0);

	E15_K_Item * ch = 0;
	E15_K_Item * cl = 0;

	ch = cpoint.CheckTop(k_tail);
	cl = cpoint.CheckBottom(k_tail);

	cb.driver = driver;
	bi.CheckBi(ch, cl,&cb,&cpoint);
	return 0;
}

void BiHandler_Triger(E15_K_TopBottom * bi,int mode,BiTrigerCallback * cb)
{
    cb->tag.base.uuid = bi->uuid.uuid;
    cb->tag.base._type = bi->type;
    cb->tag.base._state = 2;
    cb->tag.base._value = bi->value;
    cb->tag.base._param = bi->right;
	cb->h->TrigerNotify(cb->driver, &cb->tag, mode);
}

Bear3BiHandler::Bear3BiHandler()
{
	kline_list = new E15_Queue(0,0);	// 需要记录的K线列表
	k_tail = 0;

	cb.h = this;
	cb.driver = 0;
	bi.SetTriger((Bear3BiTriger)BiHandler_Triger);
}



Bear3BiHandler::~Bear3BiHandler()
{
	delete kline_list ;	// 需要记录的K线列表
}

void Bear3BiHandler::Reset()
{
	cpoint.Reset();
	bi.Reset();
}


DiaHandler * CreateDiaHandler()
{
    return new Bear3BiHandler;
}
