#include <string.h>

#include "E15_queue.h"
#include "E15_debug.h"

#include "draw_control.h"
#include "data_mgr.h"
#include "dia_cairo.h"

void draw_kline_graph(DiaEngine_Cairo * image,DiaDrawControl * dc,DrawShareData * ds,DiaItem * first);
void do_draw_mark(DiaEngine_Cairo * image,DiaDrawControl * dc,DrawShareData * ds,DiaItem * first);

void draw_callback_kline(DiaDrawControl * dc,DrawShareData * ds)		//绘制主图
{
	//首先自动滚动到最新的显示tick
	DiaItem * node;
	if( !dc->data )
		return ;
	node = (DiaItem *)dc->data->At(dc->ddc->offset,0);
	if (!node)
		return;

	DiaKline * kdata = (DiaKline*) node->ext;
	//计算最大值和最小值
	dc->value_max = kdata->max_item.price ;
	dc->value_min = kdata->min_item.price;
	DiaItem * first = node;

	node = (DiaItem *) node->Next();
	int c = 1;
	while (node)
	{
		kdata = (DiaKline*) node->ext;

		if (kdata->max_item.price > dc->value_max)
			dc->value_max = kdata->max_item.price;
		if (kdata->min_item.price < dc->value_min)
			dc->value_min = kdata->min_item.price;
		c++;
		if (((c * (ds->item_width << dc->ddc->zoom_in)) >> dc->ddc->zoom_out) > (int) dc->image->buffer->info.w)
			break;

		node = (DiaItem *) node->Next();
	}
	dc->value_max += dc->bind->ins->info->product->price_tick*2;
	dc->value_min -= dc->bind->ins->info->product->price_tick*2;

	DiaEngine_Cairo * image = (DiaEngine_Cairo*)dc->image->engine;
	cairo_new_path(image->cr);
//	E15_Debug::Printf(0,"draw_kline_graph first=%p\n",first);
	draw_kline_graph(image,dc, ds,first);
	do_draw_mark(image,dc, ds,first);
}

// void draw_kline_info(DiaDrawControl * dc,DrawShareData * ds, DiaItem * node);

// void kline_draw_focus_info(DiaDrawControl * dc,DrawShareData * ds)		//绘制鼠标所在位置的元素信息
// {
// 	if (!dc->mouse->is_in)
// 		return;

// 	DiaItem *node = (DiaItem *)dc->data->At(dc->ddc->focus,0);
// 	if (!node)
// 		return;
// 	draw_kline_info(dc, ds, node);
// }

// void draw_kline_info(DiaDrawControl * dc,DrawShareData * ds, DiaItem * node)
// {
// 	DiaKline * kdata = (DiaKline*) node->ext;
// 	E15_String str;

// 	E15_String max_price_str;
// 	E15_String min_price_str;
// 	E15_String open_price_str;
// 	E15_String close_price_str;

// 	E15_String bid_str;
// 	E15_String ask_str;

// 	max_price_str.FormatPrice(kdata->max_item.price,dc->bind->ins->info->product->magnification, dc->bind->ins->info->product->rounded);
// 	min_price_str.FormatPrice(kdata->min_item.price, dc->bind->ins->info->product->magnification, dc->bind->ins->info->product->rounded);
// 	open_price_str.FormatPrice(kdata->open_item.price, dc->bind->ins->info->product->magnification, dc->bind->ins->info->product->rounded);
// 	close_price_str.FormatPrice(kdata->close_item.price, dc->bind->ins->info->product->magnification, dc->bind->ins->info->product->rounded);

// 	str.Sprintf("%u:%u [%06u-%06u] 开盘%s 收盘%s 最高%s 最低%s state=%d", kdata->open_item.date, node->data->_seq, kdata->open_item.time / 1000, kdata->close_item.time / 1000, open_price_str.c_str(), close_price_str.c_str(), max_price_str.c_str(), min_price_str.c_str(),node->data->_state);

// 	DiaEngine_Cairo * image = (DiaEngine_Cairo*)dc->image->engine;
// 	cairo_show_text(image->cr, str.c_str());
// }

int calc_y_pos(long long vmax,long long vmin,int height,int reserve,int margin,long long price);

void draw_k_star(DiaEngine_Cairo * draw,DiaDrawControl * dc,DrawShareData * ds, DiaItem * node,int x)
{
	int y = 0;

	int y_min;
	int y_max;

	DiaKline * kdata = (DiaKline*) node->ext;
	//计算最大值和最小值
	y = calc_y_pos( dc->value_max,dc->value_min,dc->image->buffer->info.height,dc->title_h,ds->font.tip.Size,kdata->open_item.price);
	cairo_set_source_rgba(draw->cr, ds->dia.w.red, ds->dia.w.green, ds->dia.w.blue, ds->dia.w.alpha);

	cairo_move_to(draw->cr, (x >> dc->ddc->zoom_out), y);
	cairo_line_to(draw->cr, (x + (ds->item_width << dc->ddc->zoom_in) - 1) >> dc->ddc->zoom_out, y);

	cairo_stroke(draw->cr);


	y_max = calc_y_pos( dc->value_max,dc->value_min,dc->image->buffer->info.height,dc->title_h,ds->font.tip.Size,kdata->max_item.price);
	y_min = calc_y_pos( dc->value_max,dc->value_min,dc->image->buffer->info.height,dc->title_h,ds->font.tip.Size,kdata->min_item.price);

	cairo_stroke(draw->cr);
	cairo_move_to(draw->cr, (x + (ds->item_width << dc->ddc->zoom_in) / 2) >> dc->ddc->zoom_out, y_max);
	cairo_line_to(draw->cr, (x + (ds->item_width << dc->ddc->zoom_in) / 2) >> dc->ddc->zoom_out, y_min);

	cairo_stroke(draw->cr);

}

void draw_k_positively(DiaEngine_Cairo * draw,DiaDrawControl * dc,DrawShareData * ds, DiaItem * node,int x)
{ //阳线
	int y_open;
	int y_close;
	int y_min;
	int y_max;

	double dy = 0;
	int delta;

	DiaKline * kdata = (DiaKline*) node->ext;

	cairo_set_source_rgba(draw->cr, ds->dia.r.red, ds->dia.r.green, ds->dia.r.blue, ds->dia.r.alpha);

	y_open = calc_y_pos( dc->value_max,dc->value_min,dc->image->buffer->info.height,dc->title_h,ds->font.tip.Size,kdata->open_item.price);
	y_close = calc_y_pos( dc->value_max,dc->value_min,dc->image->buffer->info.height,dc->title_h,ds->font.tip.Size,kdata->close_item.price);
	y_max = calc_y_pos( dc->value_max,dc->value_min,dc->image->buffer->info.height,dc->title_h,ds->font.tip.Size,kdata->max_item.price);
	y_min = calc_y_pos( dc->value_max,dc->value_min,dc->image->buffer->info.height,dc->title_h,ds->font.tip.Size,kdata->min_item.price);

	//首先是矩形框
	cairo_rectangle(draw->cr, x >> dc->ddc->zoom_out, y_close, ((ds->item_width << dc->ddc->zoom_in) - 1) >> dc->ddc->zoom_out, y_open - y_close);
	cairo_stroke(draw->cr);
	//下影线
	if (y_min != y_open)
	{
		cairo_move_to(draw->cr, (x + (ds->item_width << dc->ddc->zoom_in) / 2) >> dc->ddc->zoom_out, y_open);
		cairo_line_to(draw->cr, (x + (ds->item_width << dc->ddc->zoom_in) / 2) >> dc->ddc->zoom_out, y_min);
		cairo_stroke(draw->cr);
	}
	//上影线
	if (y_max != y_close)
	{
		cairo_move_to(draw->cr, (x + (ds->item_width << dc->ddc->zoom_in) / 2) >> dc->ddc->zoom_out, y_close);
		cairo_line_to(draw->cr, (x + (ds->item_width << dc->ddc->zoom_in) / 2) >> dc->ddc->zoom_out, y_max);
	}
	cairo_stroke(draw->cr);
}

void draw_k_negative(DiaEngine_Cairo * draw,DiaDrawControl * dc,DrawShareData * ds, DiaItem * node,int x)
{ //阴线
	int y_open;
	int y_close;
	int y_min;
	int y_max;

	DiaKline * kdata = (DiaKline*) node->ext;
	//计算最大值和最小值
	cairo_set_source_rgba(draw->cr, ds->dia.g.red, ds->dia.g.green, ds->dia.g.blue, ds->dia.g.alpha);

	y_open = calc_y_pos( dc->value_max,dc->value_min,dc->image->buffer->info.height,dc->title_h,ds->font.tip.Size,kdata->open_item.price);
	y_close = calc_y_pos( dc->value_max,dc->value_min,dc->image->buffer->info.height,dc->title_h,ds->font.tip.Size,kdata->close_item.price);
	y_max = calc_y_pos( dc->value_max,dc->value_min,dc->image->buffer->info.height,dc->title_h,ds->font.tip.Size,kdata->max_item.price);
	y_min = calc_y_pos( dc->value_max,dc->value_min,dc->image->buffer->info.height,dc->title_h,ds->font.tip.Size,kdata->min_item.price);

	//首先是矩形框
	cairo_rectangle(draw->cr, (x >> dc->ddc->zoom_out), y_open, ((ds->item_width << dc->ddc->zoom_in) - 1) >> dc->ddc->zoom_out, y_close - y_open);
	cairo_fill(draw->cr);

	//下影线
	if (y_min != y_close)
	{
		cairo_move_to(draw->cr, (x + (ds->item_width << dc->ddc->zoom_in) / 2) >> dc->ddc->zoom_out, y_close);
		cairo_line_to(draw->cr, (x + (ds->item_width << dc->ddc->zoom_in) / 2) >> dc->ddc->zoom_out, y_min);
		cairo_stroke(draw->cr);
	}
	//上影线
	if (y_max != y_open)
	{
		cairo_move_to(draw->cr, (x + (ds->item_width << dc->ddc->zoom_in) / 2) >> dc->ddc->zoom_out, y_open);
		cairo_line_to(draw->cr, (x + (ds->item_width << dc->ddc->zoom_in) / 2) >> dc->ddc->zoom_out, y_max);
	}

	cairo_stroke(draw->cr);
}

void draw_k_trade(DiaEngine_Cairo * draw,DiaDrawControl * dc,DrawShareData * ds, DiaItem * node,int x)
{
	if( !node->trade )
		return;

	DiaTradeItem * trade = (DiaTradeItem *)node->trade->Head(0);
	if( !trade )
		return ;
	int y;
	E15_String s;
	const char * price;
	cairo_set_font_size(draw->cr, ds->font.open_buy.Size);	
	while( trade )
	{
		price = trade->price->c_str();
		if( !ds->show_trade_price)
		{
			s.Strcpy(price,strlen("↘"));
			price = s.c_str();
		}
		y = calc_y_pos( dc->value_max,dc->value_min,dc->image->buffer->info.height,dc->title_h,ds->font.tip.Size,trade->info.price);

		cairo_move_to(draw->cr, (x + (ds->item_width << dc->ddc->zoom_in) / 2) >> dc->ddc->zoom_out, y);
		int len = trade->price->Length();

		if( trade->info.direct > 0 )
		{
			cairo_set_source_rgba(draw->cr, ds->dia.r.red, ds->dia.r.green, ds->dia.r.blue, ds->dia.r.alpha);
			//cairo_line_to(draw->cr, x+ 2*((ds->item_width << dc->ddc->zoom_in) - 1) >> dc->ddc->zoom_out, y);
	
			if( trade->info.open_close )
			{

				cairo_line_to(draw->cr, x - 2*((ds->font.open_buy.Size << dc->ddc->zoom_in) - 1) >> dc->ddc->zoom_out, y - ((ds->font.open_buy.Size ) - 1));
				cairo_line_to(draw->cr, x - (2+len)*(( (ds->font.open_buy.Size) << dc->ddc->zoom_in) - 1) >> dc->ddc->zoom_out, y - ((ds->font.open_buy.Size ) - 1));
				cairo_show_text(draw->cr, price );
			}
			else
			{
				// << dc->ddc->zoom_in
				cairo_line_to(draw->cr, x - 2*(( ds->font.open_buy.Size << dc->ddc->zoom_in) - 1) >> dc->ddc->zoom_out, y + ((ds->font.open_buy.Size ) - 1));
				cairo_line_to(draw->cr, x - (2+len)*(( (ds->font.open_buy.Size) << dc->ddc->zoom_in) - 1) >> dc->ddc->zoom_out, y + ((ds->font.open_buy.Size) - 1));
				cairo_show_text(draw->cr, price );
			}
		}
		else
		{
			cairo_set_source_rgba(draw->cr, ds->dia.g.red, ds->dia.g.green, ds->dia.g.blue, ds->dia.g.alpha);
			//cairo_line_to(draw->cr, x + 2*((ds->item_width << dc->ddc->zoom_in) - 1) >> dc->ddc->zoom_out, y);
			if( trade->info.open_close )
			{
				cairo_line_to(draw->cr, x - 2*((ds->font.open_buy.Size << dc->ddc->zoom_in) - 1) >> dc->ddc->zoom_out, y + ((ds->font.open_buy.Size ) - 1));
				cairo_line_to(draw->cr, x - (2+len)*(( (ds->font.open_buy.Size) << dc->ddc->zoom_in) - 1) >> dc->ddc->zoom_out, y + ((ds->font.open_buy.Size ) - 1));
				cairo_move_to(draw->cr, x - (2+len)*(( (ds->font.open_buy.Size) << dc->ddc->zoom_in) - 1) >> dc->ddc->zoom_out, y + ((2*ds->font.open_buy.Size ) - 2));
				cairo_show_text(draw->cr, price );
			}
			else
			{
				cairo_line_to(draw->cr, x - 2*((ds->font.open_buy.Size << dc->ddc->zoom_in) - 1) >> dc->ddc->zoom_out, y - ((ds->font.open_buy.Size ) - 1));
				cairo_line_to(draw->cr, x - (2+len)*(( (ds->font.open_buy.Size) << dc->ddc->zoom_in) - 1) >> dc->ddc->zoom_out, y - ((ds->font.open_buy.Size ) - 1));
				cairo_move_to(draw->cr, x - (2+len)*(( (ds->font.open_buy.Size) << dc->ddc->zoom_in) - 1) >> dc->ddc->zoom_out, y  - 2);
				cairo_show_text(draw->cr, price );
			}
		}
		
		trade = (DiaTradeItem *)trade->Next();
	}
	cairo_stroke(draw->cr);
	cairo_set_font_size(draw->cr, ds->font.tip.Size);
}


	//MarkInfo的json格式：
	/*
	[
		{
			color:rgb,
			hide:0,是否显示
			//data可以是数组，也可以是单个元素
			data:
			{
				msg:str,
				hide:true?false,
				x:offset,
				y:value
				r:半径，当该值存在且大于0，则绘制一个圆
			},
			data: //多个点连线组成的图像,当type == path时,
			[
				{
					msg:str,
					hide:true?false,
					x:offset,
					y:value
					r:半径，当该值存在且大于0，则绘制一个圆
				}，
				//元素之间连线
				。。。。。。
				{
					msg:str,
					hide:true?false,
					x:offset,
					y:value,
					r:半径，当该值存在且大于0，则绘制一个圆
					color:rgb,
					dash:是否虚线
				}
			]
		}，
		{
			//每个元素都是独立，无绘图上的关联
		}
	]
	*/

typedef struct
{
	DiaEngine_Cairo * draw;
	DiaDrawControl * dc;
	DrawShareData * ds;
	int x;

	DrawRGBA color;
	DiaMarkInfoItem * item;
	E15_Value * v;
	DrawRGBA color_item;
}MarkInfoSubItem;

#ifndef M_PI
#define M_PI           3.14159265358979323846  /* pi */
#endif

double dashed2[] = { 5.0, 5.0 };

typedef struct 
{
	int index;
	int x;
	int y;
}MarkInfoPos;

void draw_k_mark_item(MarkInfoSubItem * info,E15_Value * item,MarkInfoPos * pos)
{
	int hide = item->BaseS("hide");
	if( hide )
		return;
	long color = item->BaseS("color");
	int dash = item->BaseS("dash");
	const char * msg = item->BytesS("msg",0);
	long long r = item->BaseS("r");

	if( color )
	{
		info->color_item.red = (float) ((color >> 24) & 0xff) / 0xff;
		info->color_item.green = (float) ((color >> 16) & 0xff) / 0xff;
		info->color_item.blue = (float) ((color >> 8) & 0xff) / 0xff;
		info->color_item.alpha = (float) ((color) & 0xff) / 0xff;
		cairo_set_source_rgba(info->draw->cr, info->color_item.red, info->color_item.green, info->color_item.blue, info->color_item.alpha);
	}
	else
	{
		cairo_set_source_rgba(info->draw->cr, info->color.red, info->color.green, info->color.blue, info->color.alpha);
	}
	int offset1 = item->BaseS("x");
	long long price1 = item->Int64S("y");

	int x1 = info->x;
	if( offset1 )
		x1 = info->x + offset1*((info->ds->item_width+ info->ds->item_space) << info->dc->ddc->zoom_in);
	
	int y1 = calc_y_pos( info->dc->value_max,info->dc->value_min,info->dc->image->buffer->info.height,info->dc->title_h,info->ds->font.tip.Size,price1);

	//(x1 + (info->ds->item_width << info->dc->ddc->zoom_in) - 1)
	if( dash )
	{
		cairo_set_dash(info->draw->cr, dashed2, 5, 2);
	}
	if( pos->index > 0 )
	{
		cairo_move_to(info->draw->cr, pos->x , pos->y);
	}

	pos->x = (x1 + (info->ds->item_width << info->dc->ddc->zoom_in)/2) >> info->dc->ddc->zoom_out;
	pos->y = y1;

	cairo_line_to(info->draw->cr, pos->x, y1);
	if( r > 0 )
	{
		cairo_arc(info->draw->cr, pos->x, y1, r / (1 << info->dc->ddc->zoom_out), 0, 2 * M_PI);
	}

	if( dash )
	{
		cairo_set_dash(info->draw->cr, dashed2, 0, 0);
	}

	if( msg )
	{
		cairo_show_text(info->draw->cr, msg);
		cairo_move_to(info->draw->cr, pos->x, y1);
	}

	if( pos->index > 0 )
	{
		cairo_stroke(info->draw->cr);
	}
	pos->index++;
}

void draw_k_mark_node(MarkInfoSubItem * info,E15_Value * mark)
{
	if( mark->BaseS("hide") )
		return;
	E15_Value * data = mark->ValueS("data");
	if( !data )
		return;
	E15_Key * key = 0;
	E15_Value * item = data->First(&key);
	if( !item )
		return;

	long color = mark->BaseS("color");
	if( color )
	{
		info->color.red = (float) ((color >> 24) & 0xff) / 0xff;
		info->color.green = (float) ((color >> 16) & 0xff) / 0xff;
		info->color.blue = (float) ((color >> 8) & 0xff) / 0xff;
		info->color.alpha = (float) ((color) & 0xff) / 0xff;
	}
	else
	{
		info->color.red = 1 - info->ds->info.bg.red;
		info->color.green = 1 - info->ds->info.bg.green;
		info->color.blue = 1 - info->ds->info.bg.blue;
		info->color.alpha = info->ds->info.bg.alpha;
	}

	MarkInfoPos pos;
	pos.index = 0;
	pos.x = 0;
	pos.y = 0;
	if( key->GetS() )
	{
		//单独的节点
		draw_k_mark_item(info,data,&pos);
		cairo_stroke(info->draw->cr);
		return;
	}


	while( item )
	{
		//组元素
		draw_k_mark_item(info,item,&pos);
		item = data->Next(0);
	}
}

void draw_k_mark_once(DiaEngine_Cairo * draw,DiaDrawControl * dc,DrawShareData * ds, DiaMarkInfoItem * item,int x)
{
	if( !item->mark )
		return ;
	
	E15_Key * key = 0;
	E15_Value * mark = item->mark->First(&key);
	if( !mark )
		return;
	MarkInfoSubItem di;
	di.draw = draw;
	di.dc = dc;
	di.ds = ds;
	di.item = item;
	di.x = x;

	if( key->GetS() != 0 )
	{
		//非数组，单一 group
		draw_k_mark_node(&di,item->mark);
		return;
	}
	while( mark )
	{
		draw_k_mark_node(&di,mark);
		mark = item->mark->Next(0);
	}
}

void draw_k_mark(DiaEngine_Cairo * draw,DiaDrawControl * dc,DrawShareData * ds, DiaItem * node,int x)
{
	if( !node->mark )
		return;
	DiaMarkInfoItem * item = (DiaMarkInfoItem*)node->mark->Head(0);
	while( item )
	{
		draw_k_mark_once(draw,dc,ds,item,x);
		item = (DiaMarkInfoItem*)item->Next();
	}
}

void do_draw_mark(DiaEngine_Cairo * draw,DiaDrawControl * dc,DrawShareData * ds,DiaItem * node_k)
{
	int x = 0;
	cairo_set_line_width(draw->cr, 1.6);
	while (node_k)
	{
		if( node_k->mark )
		{
			draw_k_mark(draw,dc, ds, node_k, x);
		}

		node_k = (DiaItem *) node_k->Next();
		if (!node_k)
			break;

		x += (ds->item_width+ ds->item_space) << dc->ddc->zoom_in;
		if ((x >> dc->ddc->zoom_out) > (int) dc->image->buffer->info.width)
			break;
	}
}

void draw_kline_graph(DiaEngine_Cairo * draw,DiaDrawControl * dc,DrawShareData * ds, DiaItem * node_k)
{
	int x = 0;
	cairo_set_line_width(draw->cr, 0.8);

	DiaKline * kdata;
	while (node_k)
	{
		kdata = (DiaKline*) node_k->ext;

		if (kdata->close_item.price == kdata->open_item.price)
		{
			//平白线
			draw_k_star(draw, dc, ds,node_k, x);
		}
		else if (kdata->close_item.price > kdata->open_item.price)
		{ //阳线
			draw_k_positively(draw,dc, ds, node_k, x);
		}
		else
		{ //阴线
			draw_k_negative(draw,dc, ds, node_k, x);
		}

		if( node_k->trade )
		{
			draw_k_trade(draw,dc, ds, node_k, x);
		}
		// if( node_k->mark )
		// {
		// 	draw_k_mark(draw,dc, ds, node_k, x);
		// }

		node_k = (DiaItem *) node_k->Next();
		if (!node_k)
			break;

		x += (ds->item_width+ ds->item_space) << dc->ddc->zoom_in;
		if ((x >> dc->ddc->zoom_out) > (int) dc->image->buffer->info.width)
			break;

	}
}
