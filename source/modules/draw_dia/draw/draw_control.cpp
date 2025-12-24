
#include "draw_control.h"


int calc_y_pos(long long vmax,long long vmin,int height,int reserve,int margin, long long price)
{
	if( vmax <= vmin )
		return 0;
	if ( height <= (reserve + 2* margin) )
		return 0;

	int h_ref = height - margin;
	int delta = price -vmin;
	double dy = delta;
	dy *= (int) (height - (reserve + 2* margin) );
	dy /= (int) (vmax - vmin);
	return  h_ref - (int)dy ;
}

//有0轴的情况
int calc_y_pos_middle(long long vmax,long long vmin,int height,int reserve,int margin, long long price)
{
	if( vmax <= vmin )
		return 0;
	if ( height <= (reserve + 2* margin) )
		return 0;

	int range = (height - (reserve + 2* margin)) >> 1;
	int ref_y = (height - reserve) >> 1;

	int delta = price - vmin;
	double dy = delta;
	dy *= (int) (height - (reserve + 2* margin) );
	dy /= (int) (vmax - vmin);
	return (int) ref_y - dy ;
}

long long calc_pos_value(int y,long long vmax,long long vmin,int height,int reserve,int margin,long long price_tick)
{
	if( vmax <= vmin )
		return vmin;
	if ( height < (reserve + 2* margin) )
		return 0;
	if( y < (reserve + margin) )
	{
		y = reserve + margin;
	}
	int h = height - (reserve + 2* margin);

	if( h < 1 )
		return vmin;

	if( price_tick < 1)
		price_tick = 1;
	double adjust = vmax - vmin;
	adjust /= price_tick;

	adjust = (h >> 1) / adjust;

	long long ret = (vmax - vmin)*(h - (y - reserve - margin) + adjust);
	ret /= h;
	ret += vmin;
	ret -= (ret % price_tick);
	return ret;
}

long long calc_pos_value_middle(int y,long long vmax,long long vmin,int height,int reserve,int margin)
{
	if( vmax <= vmin )
		return vmin;
	if ( height < (reserve + 2* margin) )
		return 0;
	if( y < (reserve + margin) )
	{
		y = reserve + margin;
	}
	int h = (height - (reserve + 2* margin)) >> 1;
	int ref = h + reserve;

	long long ret = (vmax - vmin)*(ref - y);
	ret /= h;
	ret += vmin;
	return ret;
}

