#include <string.h>

#include "E15_queue.h"
#include "E15_debug.h"

#include "draw_control.h"
#include "data_mgr.h"
#include "dia_cairo.h"

void draw_Tick_graph(DiaEngine_Cairo * image,DiaDrawControl * dc,DrawShareData * ds,DiaItem * first);
void do_draw_mark(DiaEngine_Cairo * image,DiaDrawControl * dc,DrawShareData * ds,DiaItem * first);

void draw_callback_Tick(DiaDrawControl * dc,DrawShareData * ds)		//绘制主图
{
	//首先自动滚动到最新的显示tick
	DiaItem * node;
	if( !dc->data )
		return ;
	node = (DiaItem *)dc->data->At(dc->ddc->offset,0);
	if (!node)
		return;

	DiaTick * kdata = (DiaTick*) node->ext;
	//计算最大值和最小值
	dc->value_max = kdata->depth.base.nPrice;
	dc->value_min = kdata->depth.base.nPrice; // dc->bind->ins->info->product->price_tick*10;
	DiaItem * first = node;

	node = (DiaItem *) node->Next();
	int c = 1;
	while (node)
	{
		kdata = (DiaTick*) node->ext;

		if (kdata->depth.base.nPrice > dc->value_max)
			dc->value_max = kdata->depth.base.nPrice;
		else if (kdata->depth.base.nPrice < dc->value_min)
			dc->value_min = kdata->depth.base.nPrice;

		if (kdata->depth.base.bid_ask.Ask > dc->value_max)
			dc->value_max = kdata->depth.base.bid_ask.Ask;
		if (kdata->depth.base.bid_ask.Bid < dc->value_min)
			dc->value_min = kdata->depth.base.bid_ask.Bid;
		
		c++;
		if (((c * (ds->item_width << dc->ddc->zoom_in)) >> dc->ddc->zoom_out) > (int) dc->image->buffer->info.w)
			break;

		node = (DiaItem *) node->Next();
	}

	dc->value_max += dc->bind->ins->info->product->price_tick*2;
	dc->value_min -= dc->bind->ins->info->product->price_tick*2;

	DiaEngine_Cairo * image = (DiaEngine_Cairo*)dc->image->engine;
	cairo_new_path(image->cr);
	draw_Tick_graph(image,dc, ds,first);
	do_draw_mark(image,dc, ds,first);
}

extern double dashed2[];
int calc_y_pos(long long vmax,long long vmin,int height,int reserve,int margin,long long price);

void draw_Tick_graph(DiaEngine_Cairo * draw,DiaDrawControl * dc,DrawShareData * ds, DiaItem * node_k)
{
	int x = 0;
	DiaTick * tick;
	int y_p;
	int y_ask;
	int y_bid;

	while (node_k)
	{
		cairo_set_line_width(draw->cr, 3.0);
		tick = (DiaTick*) node_k->ext;
		//首先绘制价格
		//再绘制卖1
		//再绘制买1
		int x_left = (x >> dc->ddc->zoom_out);
		int x_middle = (x + ( (ds->item_width/2) << dc->ddc->zoom_in)) >> dc->ddc->zoom_out;
		int x_right = (x + ( ds->item_width << dc->ddc->zoom_in) - 1) >> dc->ddc->zoom_out;
		
		y_p = calc_y_pos( dc->value_max,dc->value_min,dc->image->buffer->info.height,dc->title_h,ds->font.tip.Size,tick->depth.base.nPrice);
		cairo_set_source_rgba(draw->cr, ds->dia.w.red, ds->dia.w.green, ds->dia.w.blue, ds->dia.w.alpha);

		cairo_move_to(draw->cr, x_left, y_p);
		cairo_line_to(draw->cr, x_middle, y_p);
		cairo_stroke(draw->cr);

		long long p = tick->depth.base.bid_ask.Ask;
		if( p == 0 )
			p = tick->depth.base.nPrice;
		y_ask = calc_y_pos( dc->value_max,dc->value_min,dc->image->buffer->info.height,dc->title_h,ds->font.tip.Size,p);

		p = tick->depth.base.bid_ask.Bid;
		if( p == 0 )
			p = tick->depth.base.nPrice;
		y_bid = calc_y_pos( dc->value_max,dc->value_min,dc->image->buffer->info.height,dc->title_h,ds->font.tip.Size,p);

		cairo_set_source_rgba(draw->cr, ds->dia.g.red, ds->dia.g.green, ds->dia.g.blue, ds->dia.g.alpha);
		cairo_move_to(draw->cr, x_middle, y_ask);
		cairo_line_to(draw->cr, x_right, y_ask);
		cairo_stroke(draw->cr);

		cairo_set_source_rgba(draw->cr, ds->dia.r.red, ds->dia.r.green, ds->dia.r.blue, ds->dia.r.alpha);
		cairo_move_to(draw->cr, x_middle, y_bid);
		cairo_line_to(draw->cr, x_right, y_bid);
		cairo_stroke(draw->cr);

		cairo_set_dash(draw->cr, dashed2, 5, 2);
		cairo_set_source_rgba(draw->cr, ds->dia.w.red, ds->dia.w.green, ds->dia.w.blue, ds->dia.w.alpha);
		cairo_set_line_width(draw->cr, 0.8);

		if( y_p < y_ask )
			y_ask = y_p;
		else if( y_p > y_bid )
			y_bid = y_p;
		cairo_move_to(draw->cr, x_middle, y_ask);
		cairo_line_to(draw->cr, x_middle, y_bid);
		cairo_stroke(draw->cr);
		
		cairo_set_dash(draw->cr, dashed2, 0, 0);

		node_k = (DiaItem *) node_k->Next();
		if (!node_k)
			break;

		x += (ds->item_width+ ds->item_space) << dc->ddc->zoom_in;
		if ((x >> dc->ddc->zoom_out) > (int) dc->image->buffer->info.width)
			break;

	}
}
