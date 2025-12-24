#include <string.h>
#include "bi.h"
#include "cpoint.h"

E15_K_Item * Bear3Bi::trigerBi(E15_K_Item * c,int type,void * cb)
{
	E15_K_Item * ret = doTriger(c,type,cb);
	if( !ret )
		return ret;

	// if( pre_tb[0].id.uuid == tb_current->uuid.uuid )
	// 	return ret;

	if( pre_tb[0].type == tb_current->type )
	{
		pre_tb[0].id.uuid =  tb_current->uuid.uuid ;
		pre_tb[0].type =  tb_current->type ;
		pre_tb[0].val =  tb_current->value ;		
		return ret;
	}
	pre_tb[1].id.uuid =  pre_tb[0].id.uuid ;
	pre_tb[1].type =  pre_tb[0].type ;
	pre_tb[1].val =  pre_tb[0].val ;

	pre_tb[0].id.uuid =  tb_current->uuid.uuid ;
	pre_tb[0].type =  tb_current->type ;
	pre_tb[0].val =  tb_current->value ;
	return ret;
}

E15_K_Item * Bear3Bi::doTriger(E15_K_Item * c,int type,void * cb)
{
	if( !tb_current )
	{
		tb_current = new E15_K_TopBottom;
		if( type > 0 )
		{
			tb_current->type = 1;
			tb_current->uuid.uuid = c->base.uuid;
			tb_current->right = 1;
			tb_current->value = c->kline.max_item.price;
		}
		else
		{
			tb_current->type = -1;
			tb_current->uuid.uuid = c->base.uuid;
			tb_current->right = 1;
			tb_current->value = c->kline.min_item.price;
		}
		tb_current->kindex = c->kindex;
		triger.func(tb_current,1,cb);
		return c;
	}

	if( c->base.uuid <= tb_current->uuid.uuid )
		return 0;

	if( type > 0 )
	{
		if( tb_current->type > 0 )
		{
			if( c->kline.max_item.price < tb_current->value )
				return 0;
			//替换模式
			triger.func(tb_current,0,cb);
			tb_current->type = 1;
			tb_current->uuid.uuid = c->base.uuid;
			tb_current->right = 1;
			tb_current->value = c->kline.max_item.price;
			tb_current->kindex = c->kindex;
			triger.func(tb_current,1,cb);
			return c;
		}

		if( c->kline.max_item.price <= tb_current->value )
			return 0;
		do
		{
			//break;
			if( !pre_tb[1].id.uuid )
				break;
			if( pre_tb[1].type <= 0 )
				break;
			if( c->kline.max_item.price > pre_tb[1].val )
				break;
			if( c->kline.min_item.price < tb_current->value )
				return 0;
		}while(0);

		tb_current->type = 1;
		tb_current->uuid.uuid = c->base.uuid;
		tb_current->right = 1;
		tb_current->value = c->kline.max_item.price;

		tb_current->kindex = c->kindex;
		triger.func(tb_current,1,cb);
		return c;
	}

	//低点
	if( tb_current->type < 0 )
	{
		if( c->kline.min_item.price > tb_current->value )
			return 0;
		//替换模式
		triger.func(tb_current,0,cb);

		tb_current->type = -1;
		tb_current->uuid.uuid = c->base.uuid;
		tb_current->right = 1;
		tb_current->value = c->kline.min_item.price;
		tb_current->kindex = c->kindex;
		triger.func(tb_current,1,cb);
		return c;
	}

	if( c->kline.min_item.price >= tb_current->value )
		return 0;
	do
	{
		//break;
		if( !pre_tb[1].id.uuid )
			break;
		if( pre_tb[1].type >= 0 )
			break;
		if( c->kline.min_item.price < pre_tb[1].val )
			break;
		if( c->kline.max_item.price > tb_current->value )
			return 0;
	}while(0);

	tb_current->type = -1;
	tb_current->uuid.uuid = c->base.uuid;
	tb_current->right = 1;
	tb_current->value = c->kline.min_item.price;
	tb_current->kindex = c->kindex;
	triger.func(tb_current,1,cb);
	return c;
}

E15_K_Item * Bear3Bi::CheckBi(E15_K_Item * ch,E15_K_Item * cl,void * cb,Bear3Cpoint * cpoint)
{
	do
	{
		if( ch )
			break;
		if( cl )
			break;
		return 0;
	}while(0);

	if( !tb_current )
	{
		if( ch )
			trigerBi(ch,1,cb);
		else
			trigerBi(cl,-1,cb);
		return 0;
	}
	E15_K_Item * ret = 0;
	if( tb_current->type > 0)
	{
		//前一C为高点，则先计算高点，再计算低点，这样可以先处理被替换的情况
		do
		{
			if( !ch )
				break;

			do
			{
				if( !cl )
					break;
				if( cl->base.uuid <= tb_current->uuid.uuid )
					break;

				do
				{
					if( cl->base.uuid < ch->base.uuid )
						break;
					if( pre_tb[1].id.uuid &&  cl->kline.min_item.price < pre_tb[1].val )
					{
						if( !trigerBi(cl,-1,cb) )
							cpoint->ResetBottomAck();
						cpoint->ResetTopAck();
						return 0;
					}
					if( ch->kline.max_item.price > tb_current->value )
					{//高点替换

						ret = trigerBi(ch,1,cb);
						if( !ret )
							cpoint->ResetTopAck();

						if( ch->base.uuid == cl->base.uuid )
						{
							cpoint->ResetBottomAck();
							return ret;
						}
					}

					ret = trigerBi(cl,-1,cb);
					cpoint->ResetTopAck();
					if( !ret )
						cpoint->ResetBottomAck();
					return ret;					
				} while (0);
				
				if( cl->kline.min_item.price < tb_current->value )
					trigerBi(cl,-1,cb);
				if( ch->kline.max_item.price > cl->kline.min_item.price  )			
				{
					if( !trigerBi(ch,1,cb) )
						cpoint->ResetTopAck();
				}
				//同时插入低点和高点
				return 0;
			}while(0);

			//检查是否被替代
			cpoint->ResetBottomAck();
			if( !trigerBi(ch,1,cb) )
				cpoint->ResetTopAck();
			return ch;
		}while(0);

		if( !cl )
			return 0;

		if( cl->kline.min_item.price >= tb_current->value )
			return 0;
		if( !trigerBi(cl,-1,cb) )
			cpoint->ResetBottomAck();
		else
			cpoint->ResetTopAck();
		return cl;
	}

	//前一C为低点，则先计算低点，再计算高点，这样可以先处理被替换的情况
	do
	{
		if( !cl )
			break;

		do
		{
			if( !ch )
				break;
			if( ch->base.uuid <= tb_current->uuid.uuid )
				break;

			do
			{
				if( ch->base.uuid < cl->base.uuid )
					break;
				if( pre_tb[1].id.uuid &&  ch->kline.max_item.price > pre_tb[1].val )
				{
					if( !trigerBi(ch,1,cb) )
						cpoint->ResetTopAck();
					cpoint->ResetBottomAck();
					return 0;
				}
				//首先看看是否需要替换
				if( cl->kline.min_item.price < tb_current->value )
				{
					//替换前低
					ret = trigerBi(cl,-1,cb);
					if( !ret )
						cpoint->ResetBottomAck();					
					if( ch->base.uuid == cl->base.uuid )
					{
						cpoint->ResetTopAck();
						return cl;
					}
				}

				cpoint->ResetBottomAck();			
				if( !trigerBi(ch,1,cb) )
					cpoint->ResetTopAck();
				return ch;				
			} while (0);
			
			if( ch->kline.max_item.price > cl->kline.min_item.price  )
				trigerBi(ch,1,cb);
			if( cl->kline.min_item.price  < ch->kline.max_item.price  )
			{
				if( !trigerBi(cl,-1,cb) )
					cpoint->ResetBottomAck();
			}
			//同时插入低点和高点
			return 0;
		}while(0);

		//检查是否被替代
		cpoint->ResetTopAck();
		if( !trigerBi(cl,-1,cb) )
			cpoint->ResetBottomAck();
		return cl;
	}while(0);

	if( !ch )
		return 0;
	if( ch->kline.max_item.price <= tb_current->value )
		return 0;
	if( !trigerBi(ch,1,cb) )
		cpoint->ResetTopAck();
	else
		cpoint->ResetBottomAck();	
	return ch;
}

static void l_Bear3BiTriger(E15_K_TopBottom * bi,int mode,void * cb)
{

}

Bear3Bi::Bear3Bi()
{
	triger.func = l_Bear3BiTriger;
	tb_current = 0;

	pre_tb[0].id.uuid = 0;
	pre_tb[0].val = 0;
	pre_tb[0].type = 0;

	pre_tb[1].id.uuid = 0;
	pre_tb[1].val = 0;
	pre_tb[1].type = 0;

}

Bear3Bi::~Bear3Bi()
{
}

void Bear3Bi::Reset()
{
	delete tb_current;
	tb_current = 0;

	pre_tb[0].id.uuid = 0;
	pre_tb[0].val = 0;
	pre_tb[0].type = 0;

	pre_tb[1].id.uuid = 0;
	pre_tb[1].val = 0;
	pre_tb[1].type = 0;
}

void Bear3Bi::SetTriger(Bear3BiTriger f)
{
	triger.func = f;
}

