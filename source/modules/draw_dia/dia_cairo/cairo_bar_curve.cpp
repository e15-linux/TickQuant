#include <string.h>
#include <math.h>

#include "E15_queue.h"
#include "E15_debug.h"

#include "draw_control.h"
#include "data_mgr.h"
#include "dia_cairo.h"


double get_bar_curve_value(DiaItem * node,Bar_Curve_Type type )
{
	switch( type )
	{
	case Bar_Curve_TypeK:
		return ((DiaKline*) node->ext)->money_flow;
	case Bar_Curve_TypeMACD_Bar:
		return ((DiaKline*) node->ext)->bar;
	case Bar_Curve_TypeMACD_Diff:
		return ((DiaKline*) node->ext)->diff;
	case Bar_Curve_TypeMACD_Dea:
		return ((DiaKline*) node->ext)->dea;
	case Bar_Curve_TypeTick:
		return ((DiaKline*) node->ext)->tick;
	case Bar_Curve_TypeV:	//成交量
		return node->data->_volume_tick;
	case Bar_Curve_TypeV_Avg://平均成交量(vol/tick)
		return ((DiaKline*) node->ext)->av_tick;
	case Bar_Curve_TypeV_Pos://持仓量
		return node->data->OpenInterest;
	// case Bar_Curve_TypeD_Pos:
	// 	return ((DiaKline*) node->ext)->dp;
	case Bar_Curve_TypeTag:
		return node->tag->_value;
	default:
		return 0;
	}
	return 0;
}

int calc_y_pos_middle(long long vmax,long long vmin,int height,int reserve,int margin, long long price);

void draw_bar(DiaDrawControl * dc,DrawShareData * ds, DiaItem * node_k, double value_max,double value_min,Bar_Curve_Type type,DrawRGBA & r,DrawRGBA & g,int middle)
{
	if( value_max <= value_min )
		return ;

	if( !((DiaEngine_Cairo*)dc->image->engine)->cr )
		return ;
	cairo_set_line_width(((DiaEngine_Cairo*)dc->image->engine)->cr, 2.0);
	int x = 0;
	int h = dc->image->buffer->info.h - dc->title_h ;
	int ref_y = dc->image->buffer->info.h;
	if( middle )
	{
		h = (dc->image->buffer->info.h - dc->title_h)/2;
		ref_y = (dc->image->buffer->info.h + dc->title_h)/2;
	}
	double diff;
	while (node_k)
	{
		diff = get_bar_curve_value(node_k,type ) - value_min;

		diff *= h;
		diff /= (value_max - value_min);


		if (diff > 0)
		{
			cairo_set_source_rgba(((DiaEngine_Cairo*)dc->image->engine)->cr, r.red, r.green, r.blue, r.alpha);
		}
		else
		{
			cairo_set_source_rgba(((DiaEngine_Cairo*)dc->image->engine)->cr, g.red, g.green, g.blue, g.alpha);
		}
		cairo_move_to(((DiaEngine_Cairo*)dc->image->engine)->cr, (x +  (ds->item_width << dc->ddc->zoom_in) / 2) >> dc->ddc->zoom_out, ref_y );
		cairo_line_to(((DiaEngine_Cairo*)dc->image->engine)->cr, (x +  (ds->item_width << dc->ddc->zoom_in) / 2) >> dc->ddc->zoom_out, ref_y - diff);
		cairo_stroke(((DiaEngine_Cairo*)dc->image->engine)->cr);

		node_k = (DiaItem *) node_k->Next();
		if (!node_k)
			break;
		x += ((ds->item_width+ ds->item_space) << dc->ddc->zoom_in);
		if ((x >> dc->ddc->zoom_out) > dc->image->buffer->info.width)
			break;

	}
	cairo_stroke(((DiaEngine_Cairo*)dc->image->engine)->cr);
}

void draw_curve(DiaDrawControl * dc,DrawShareData * ds,DiaItem * node_k, double value_max,double value_min,Bar_Curve_Type type,DrawRGBA & color,int middle)
{
	if( value_max == 0 )
		return ;
	if( value_max <= value_min )
		return ;
	if (!node_k)
		return;
	cairo_set_line_width(((DiaEngine_Cairo*)dc->image->engine)->cr, 2.0);
	double diff;
	int x = 0;
	int h = dc->image->buffer->info.h - dc->title_h ;
	int ref_y = dc->image->buffer->info.h;
	if( middle )
	{
		h = (dc->image->buffer->info.h - dc->title_h)/2;
		ref_y = (dc->image->buffer->info.h + dc->title_h)/2;
	}
	cairo_set_source_rgba(((DiaEngine_Cairo*)dc->image->engine)->cr, color.red, color.green, color.blue, color.alpha);
	while (node_k)
	{
		diff = get_bar_curve_value(node_k,type ) - value_min;

		diff *= h;
		diff /= (value_max - value_min);

		cairo_line_to( ((DiaEngine_Cairo*)dc->image->engine)->cr, (x + ( ds->item_width << dc->ddc->zoom_in) / 2) >> dc->ddc->zoom_out, ref_y - diff);
		node_k = (DiaItem *) node_k->Next();
		if (!node_k)
			break;
		x += ((ds->item_width+ ds->item_space) << dc->ddc->zoom_in);
		if ((x >> dc->ddc->zoom_out) > dc->image->buffer->info.width)
			break;
	}
	cairo_stroke( ((DiaEngine_Cairo*)dc->image->engine)->cr);
}


