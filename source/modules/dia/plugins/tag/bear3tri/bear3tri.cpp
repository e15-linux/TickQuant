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
	E15_K_TopBottom * tb = CheckTopBottom(driver);
	if( !tb )
		return 0;
	do
	{
		//计算笔的大小
		E15_K_TopBottom * pre = (E15_K_TopBottom *)tb->Pre();
		if( !pre )
			break;

		if( pre->value > tb->value )
			pre->height = pre->value - tb->value;
		else
			pre->height = tb->value - pre->value;
		if( pre->height < kline_h_avg*4 )
			break;

		tb->Remove();
		tb_list->RemoveAll();
		tb_list->PutTail(tb);

		tb_tri[0] = (E15_K_TopBottom *)tb_current->Pre();
		tb_tri[1] = 0;
		tb_tri[2] = 0;
		tb_tri[3] = 0;

		tb_cnt = tb_list->Count();

		return 0;
	}while(0);

	OnTopBottom(driver,tb);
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

int Bear3TriHandler::OnTopBottom(DiaDriverData * driver,E15_K_TopBottom * tb)
{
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



Bear3TriHandler::Bear3TriHandler()
{
	tb_list = new E15_Queue(0,0);

	tb_current = 0;
	in_triangle = 0;

	kline_h_avg = 0;

	tb_cnt = 0;
	tri_uuid.uuid = 0;
	tb_tri[0] = 0;
	tb_tri[1] = 0;
	tb_tri[2] = 0;
	tb_tri[3] = 0;

//笔相关的
	kline_list = new E15_Queue(0,0);	// 需要记录的K线列表
	ref_k = 0;
	k_tail = 0;
	ref_type = 0;
	tb_current = 0;
	last_bi_type = 0;

	k_seq = 0;

}

Bear3TriHandler::~Bear3TriHandler()
{
	delete tb_list ;
	delete kline_list ;	// 需要记录的K线列表
}

void Bear3TriHandler::Reset()
{
}


DiaHandler * CreateDiaHandler()
{
    return new Bear3TriHandler;
}


