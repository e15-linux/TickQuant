#include "E15_debug.h"
#include "bear3tri.h"

//#define Bear3_X

int doCheckBreak(E15_K_TopBottom * top,E15_K_TopBottom * bottom,E15_K_TopBottom * c)
{
	if( c->value > top->value )
		return 1;
	if( c->value < bottom->value )
		return 1;
	return 0;
}

int Bear3TriHandler::CheckBreak(E15_K_TopBottom * tb_temp)
{
	if( !tb_tri[0] )
		tb_tri[0] = (E15_K_TopBottom *)tb_list->Head(0);
	tb_tri[1] = (E15_K_TopBottom *)tb_tri[0]->Next();
	if( tb_tri[0]->type > 0 )
	{
		return doCheckBreak(tb_tri[0],tb_tri[1],tb_temp);
	}
	return doCheckBreak(tb_tri[1],tb_tri[0],tb_temp);
}

//高地点必须交替
#define Bear3_X

int Bear3TriHandler::CheckTriangle(DiaDriverData * driver)
{
	if( tb_cnt < 5 )
		return 0;

	if( !tb_tri[0] )
		tb_tri[0] = (E15_K_TopBottom *)tb_list->Head(0);
	if( !tb_tri[1] )
		tb_tri[1] = (E15_K_TopBottom *)tb_tri[0]->Next();

	do
	{
		if(  driver->dt->param !=1 )
			break;
		if( driver->dt->bar_type != BarType_MinK )
			break;
		if( (k_seq - tb_tri[0]->kindex ) >= 24 )
			break;
		return 0;
	}while(0);

	int mode = 1;
	if( tri_uuid.uuid == tb_tri[0]->uuid.uuid )
		mode = 2;//该点已经确定为三角形了

	if( !tb_tri[2] )
	{
		tb_tri[2] = (E15_K_TopBottom *)tb_tri[1]->Next();
		if( !tb_tri[2] )
			return 0;
	}
	if( !tb_tri[3] )
	{
		tb_tri[3] = (E15_K_TopBottom *)tb_tri[2]->Next();
		if( !tb_tri[3] )
			return 0;
	}

	E15_K_TopBottom * tb3 = tb_tri[2];
	E15_K_TopBottom * tb4 = tb_tri[3];

	E15_K_TopBottom * tb_temp = (E15_K_TopBottom *)tb4->Next();

	while(tb_temp)
	{
		if( tb_temp->type > 0 )
		{
			if( tb_temp->value > tb3->value )
			{
				tb3 = tb_temp;
#ifdef Bear3_X
				tb4 = (E15_K_TopBottom *)tb3->Next();
				if( !tb4 )
					break;
				tb_temp = (E15_K_TopBottom *)tb4->Next();
				continue;
#endif
			}
		}
		else
		{
			if( tb_temp->value < tb3->value )
			{
				tb3 = tb_temp;
#ifdef Bear3_X
				tb4 = (E15_K_TopBottom *)tb3->Next();
				if( !tb4 )
					break;
				tb_temp = (E15_K_TopBottom *)tb4->Next();
				continue;
#endif
			}
		}

		tb_temp = (E15_K_TopBottom *)tb_temp->Next();
		if( !tb_temp )
			break;

		if( tb_temp->type > 0 )
		{
			if( tb_temp->value > tb4->value )
				tb4 = tb_temp;
		}
		else
		{
			if( tb_temp->value < tb4->value )
				tb4 = tb_temp;
		}
		tb_temp = (E15_K_TopBottom *)tb_temp->Next();
	}

#ifdef Bear3_X
	tb_tri[2] = tb3;
	tb_tri[3] = tb4;
#else
	if ( tb3 )
		tb_tri[2] = tb3;
	if( tb4 )
		tb_tri[3] = tb4;
#endif

	if( !tb3 )
		return 0;
	if( !tb4 )
		return 0;

	E15_K_TopBottom * tb5 = 0;
	if( tb4->uuid.uuid > tb3->uuid.uuid )
		tb5 = (E15_K_TopBottom *)tb4->Next();
	else
		tb5 = (E15_K_TopBottom *)tb3->Next();

	if( !tb5 )
		return 0;

	long long h12 = tb_tri[0]->value - tb_tri[1]->value;
	long long h34 = tb3->value -  tb4->value;

	if( h12 < 0 )
		h12 = -h12;
	if( h34 < 0 )
		h34 = -h34;

	do
	{
		break;
		if( h34 < 0.8*h12 ) //
			break;
		long long h45 = tb5->value -  tb4->value;
		if( h45 < 0 )
			h45 = - h45;
		if( h34 > 2*h45 )
			return 0;

//		InitFirstTopBottom();
		return 0;
	}while(0);

	// int distance34 = 0;

	// if( tb4->uuid.uuid > tb3->uuid.uuid  )
	// {
	// 	distance34 =  tb4->kindex - tb3->kindex;
	// }
	// else
	// {
	// 	distance34 =  tb3->kindex - tb4->kindex;
	// }
/*
	if( (h12 > 2*h34 ) )
	{
		if( tb_list->Count() < 6 )
			return 0;
	}
*/

	long long h13 = tb_tri[0]->value - tb3->value;
	long long h24 = tb4->value - tb_tri[1]->value;
	if( h13 < 0 )
	{
		h13 = -h13;
	}
	if( h24 < 0 )
	{
		h24 = -h24;
	}

	//h1～h4构成一个三角形
	m_tag.base._type = 1;
	m_tag.base.uuid = tb_tri[0]->uuid.uuid;
	m_tag.base._state = 2;
	m_tag.base._value = tb_tri[0]->value;

	m_tag.triangle.point[0].uuid = tb_tri[0]->uuid.uuid;
	m_tag.triangle.point[0].price = tb_tri[0]->value;
	m_tag.triangle.point[0].type = tb_tri[0]->type;

	m_tag.triangle.point[1].uuid = tb_tri[1]->uuid.uuid;
	m_tag.triangle.point[1].price = tb_tri[1]->value;
	m_tag.triangle.point[1].type = tb_tri[1]->type;

	m_tag.triangle.point[2].uuid = tb3->uuid.uuid;
	m_tag.triangle.point[2].price = tb3->value;
	m_tag.triangle.point[2].type = tb3->type;

	m_tag.triangle.point[3].uuid = tb4->uuid.uuid;
	m_tag.triangle.point[3].price = tb4->value;
	m_tag.triangle.point[3].type = tb4->type;

	m_tag.triangle.point[4].uuid = tb5->uuid.uuid;
	m_tag.triangle.point[4].price = tb5->value;
	m_tag.triangle.point[4].type = tb5->type;


	m_tag.triangle.point[0].distance = 0;
	m_tag.triangle.point[1].distance = tb_tri[1]->kindex - tb_tri[0]->kindex;
	m_tag.triangle.point[2].distance = tb3->kindex - tb_tri[0]->kindex;
	m_tag.triangle.point[3].distance = tb4->kindex - tb_tri[0]->kindex;
	m_tag.triangle.point[4].distance = tb5->kindex - tb_tri[0]->kindex;
	//计算最后参考点的距离和价格，方便做图

	long long delta1 = h13 / m_tag.triangle.point[2].distance;
	long long delta2 = h24 / (tb4->kindex - tb_tri[1]->kindex);

	if ( (delta1 + delta2 ) == 0 )
		return 0;

	int x = m_tag.triangle.point[4].distance;
/*
	int x = (h34 - distance34*delta1) / (delta1 + delta2 );

	if( x > 128 )
		x = 128;
*/
	m_tag.triangle.end[0].distance = x;//m_tag.triangle.point[3].distance + x;
	m_tag.triangle.end[1].distance = x;//m_tag.triangle.point[3].distance + x;

	if( tb_tri[0]->type < 0 )
	{
		m_tag.triangle.top = tb_tri[1]->value;
		m_tag.triangle.bottom = tb_tri[0]->value;

/*		m_tag.triangle.end[0].price = tb3->value + (x+ distance34)*delta1;
		m_tag.triangle.end[1].price = tb4->value - x* delta2;*/
		m_tag.triangle.end[0].price = tb3->value + (x - m_tag.triangle.point[2].distance)*delta1;
		m_tag.triangle.end[1].price = tb4->value - (x - m_tag.triangle.point[3].distance)* delta2;

		if( m_tag.triangle.end[0].price > m_tag.triangle.end[1].price )
		{
			return 0;
		}

	}
	else
	{
		m_tag.triangle.top = tb_tri[0]->value;
		m_tag.triangle.bottom = tb_tri[1]->value;

/*		m_tag.triangle.end[0].price = tb3->value - (x+ distance34)*delta1;
		m_tag.triangle.end[1].price = tb4->value + x* delta2;*/

		m_tag.triangle.end[0].price = tb3->value - (x - m_tag.triangle.point[2].distance)*delta1;
		m_tag.triangle.end[1].price = tb4->value + (x - m_tag.triangle.point[3].distance)* delta2;

		if( m_tag.triangle.end[0].price < m_tag.triangle.end[1].price )
		{
			return 0;
		}
	}
/*
	if( m_tag.triangle.end[0].distance < (2 * m_tag.triangle.point[2].distance ) )
	{
		return 0;
	}*/

	m_tag.triangle.top =
	tri_uuid.uuid = m_tag.base.uuid;
	TrigerNotify(driver,&m_tag,mode);
	E15_Debug::PrintfNT(0, "[%u:%u] 三角形 [%u:%u:%d] [%u:%u:%d] [%u:%u:%d] [%u:%d] [%u:%d]\n",
			m_tag.base._date,m_tag.base._seq,
			m_tag.triangle.point[1].date,m_tag.triangle.point[1].seq,m_tag.triangle.point[1].distance,
			m_tag.triangle.point[2].date,m_tag.triangle.point[2].seq,m_tag.triangle.point[2].distance,
			m_tag.triangle.point[3].date,m_tag.triangle.point[3].seq,m_tag.triangle.point[3].distance,
			m_tag.triangle.end[0].price,m_tag.triangle.end[0].distance,
			m_tag.triangle.end[1].price,m_tag.triangle.end[1].distance
			);

	in_triangle = 1;
	return 1;
}

