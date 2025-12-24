#include <string.h>
#include "bear3tri.h"

static DiaTypeInfo l_info = {DiaDrawType_Tag,0,0,-1,1};

E15_dia_plugin_API const DiaTypeInfo * GetDiaTypeInfo()
{
	return &l_info;
}

void Bear3Tag::DumpPrivate(E15_String * buffer) const//继承对象的数据输出
{
	buffer->Memcat((const char *)&triangle,sizeof(triangle));
}

const char * Bear3Tag::GetPrivate(long * len) const
{
	if( len )
		*len = sizeof(triangle);
	return (const char * )&triangle;
}

Bear3Tag::Bear3Tag()
{
	memset(&triangle,0,sizeof(triangle) );
}

Bear3Tag::~Bear3Tag()
{

}

void Bear3TriHandler::Init(E15_ContractInfo *ins,DiaType * driver,DiaType * self,DiaHistoryNeed * history) //初始化，加载历史数据等操作
{
}

DiaData * Bear3TriHandler::OnData(DiaDriverData * driver)
{
	DiaKlineData * kline = (DiaKlineData *)driver->data;
	if( kline->base._state != 2 )
		return 0;

	k_tail = new E15_K_Item;
	k_tail->base = kline->base;
	k_tail->kline = kline->kdata;
	k_tail->kindex = k_seq++;

	kline_list->PutTail(k_tail);

	if( kline_list->Count() > 16 )
		delete kline_list->Head(0);

	do
	{
		//计算K线平均振幅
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


	E15_K_Item * ch = 0;
	E15_K_Item * cl = 0;

	ch = cpoint.CheckTop(k_tail);
	cl = cpoint.CheckBottom(k_tail);

	cb.driver = driver;
	bi.CheckBi(ch, cl,&cb,&cpoint);
	return 0;
}

int Bear3TriHandler::InitFirstTopBottom(int one_flag)
{
	in_triangle = 0;

	tb_tri[0] = 0;
	tb_tri[1] = 0;
	tb_tri[2] = 0;
	tb_tri[3] = 0;

	E15_K_TopBottom * pre = (E15_K_TopBottom *)tb_current->Pre();

	tb_current->Remove();
	if( pre )
	{
		pre->Remove();
	}

	tb_list->RemoveAll();
	if( pre )
		tb_list->PutTail(pre);
	tb_list->PutTail(tb_current);

	tb_tri[0] = (E15_K_TopBottom *)tb_current->Pre();
	tb_cnt = tb_list->Count();
	return 1;
}

void Bear3TriHandler::CalcBiHeight()
{
	if( !tb_current )
		return ;
	if( !tb_current->type )
		return ;
	//计算笔的大小
	E15_K_TopBottom * pre = (E15_K_TopBottom *)tb_current->Pre();
	if( !pre )
		return;

	if( pre->value > tb_current->value )
		pre->height = pre->value - tb_current->value;
	else
		pre->height = tb_current->value - pre->value;
	if( pre->height < kline_h_avg*4 )
		return;

	tb_current->Remove();
	tb_list->RemoveAll();
	tb_list->PutTail(tb_current);

	tb_tri[0] = (E15_K_TopBottom *)tb_current->Pre();
	tb_tri[1] = 0;
	tb_tri[2] = 0;
	tb_tri[3] = 0;

}

int Bear3TriHandler::OnTopBottom(DiaDriverData * driver,E15_K_TopBottom * tb,int mode)
{
	if( mode == 0 )
	{
		if( !tb_current )
			return 0;
		tb_current->type = 0;
		return 0;
	}

	if( tb_current->type != 0 )
	{
		tb_current = new E15_K_TopBottom;
		tb_list->PutTail(tb_current);
	}

	tb_current->Copy( tb );
	CalcBiHeight();

	tb_cnt = tb_list->Count();

	if( tb_cnt < 2 )
		return 0;

	if( !tb_tri[0] )
		tb_tri[0] = (E15_K_TopBottom*)tb_list->Head(0);

	if( CheckBreak(tb_current) )
	{
		InitFirstTopBottom();
		return 0;
	}

	do
	{
		if( !in_triangle )
			break;
		if( tb_cnt < 16 )
			break;
		InitFirstTopBottom();
		return 0;
	}while(0);

	//检查是否形成有效三角形
	if( !CheckTriangle(driver) )
		return 0;

	return 0;
}

void BiHandler_Triger(E15_K_TopBottom * bi,int mode,TriTrigerCallback * cb)
{
	((Bear3TriHandler*)cb->h)->OnTopBottom(cb->driver,bi,mode);
}

Bear3TriHandler::Bear3TriHandler()
{
	tb_list = new E15_Queue(0,0);
	tb_current = new E15_K_TopBottom;

	tb_list->PutTail(tb_current);

	in_triangle = 0;
	kline_h_avg = 0;

	tb_cnt = 0;
	tri_uuid.uuid = 0;
	tb_tri[0] = 0;
	tb_tri[1] = 0;
	tb_tri[2] = 0;
	tb_tri[3] = 0;

	k_seq = 0;
//笔相关的
	kline_list = new E15_Queue(0,0);	// 需要记录的K线列表
	k_tail = 0;

	cb.h = this;
	cb.driver = 0;
	bi.SetTriger((Bear3BiTriger)BiHandler_Triger);
}

Bear3TriHandler::~Bear3TriHandler()
{
	delete tb_list ;
	delete kline_list ;	// 需要记录的K线列表
}

void Bear3TriHandler::Reset()
{
	tb_list->RemoveAll();
	kline_list->RemoveAll();
	tb_current = new E15_K_TopBottom;
	tb_list->PutTail(tb_current);
	k_tail = 0;
	in_triangle = 0;
	kline_h_avg = 0;

	tb_cnt = 0;
	tri_uuid.uuid = 0;
	tb_tri[0] = 0;
	tb_tri[1] = 0;
	tb_tri[2] = 0;
	tb_tri[3] = 0;

	k_seq = 0;

	cpoint.Reset();
	bi.Reset();
}


DiaHandler * CreateDiaHandler()
{
    return new Bear3TriHandler;
}


