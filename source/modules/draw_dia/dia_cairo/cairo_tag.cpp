#include <string.h>
#include <math.h>

#include "E15_queue.h"
#include "E15_debug.h"

#include "draw_control.h"
#include "data_mgr.h"
#include "dia_cairo.h"


int calc_y_pos(long long vmax,long long vmin,int height,int reserve,int margin,long long price);
void draw_tag(DiaType * dt, DiaDrawControl * dc,DrawShareData * ds, DiaDraw_Config * draw_config, DiaDraw_Config * draw_color);

int do_draw_tag(DiaDrawControl * dc,DrawShareData * ds,DiaType * dt)
{
	DiaDraw_Config * draw_color = 0;
	E15_TreeCodeInfo ti_info[2];
	ti_info[0].code_len = strlen(dt->name);
	ti_info[0].ccode = dt->name;
	ti_info[1].code_len = sizeof(dt->param);
	ti_info[1].code = &dt->param;

	E15_TreeItem * ti =  ds->hash_map.PeekItemArrayKey(1,ti_info,2);
	DiaDraw_Config * tag_conf =  0;
	if( ti )
		tag_conf = (DiaDraw_Config * )ti->user_obj;

	draw_color = tag_conf;
	if (!tag_conf)
	{
		tag_conf = (DiaDraw_Config *) ds->config_list->Head(0);
		if( !tag_conf)
			return 0;
	}
	if (!tag_conf->show_hide)
		return 0;

	draw_tag( dt, dc,ds, tag_conf ,draw_color);
	return 1;
}

void draw_tag_up_arrow(cairo_t * cr, long x, long y,int margin);
void draw_tag_down_arrow(cairo_t * cr, long x, long y,int margin);
void draw_tag_rect(DiaItem * node, DiaItem * tag, DiaDrawControl * control,DrawShareData * ds, long x, long y,int margin);

void draw_tag_triangle1(DiaItem * node, DiaItem * tag, DiaDrawControl * control,DrawShareData * ds, long x, long y,int margin);
void draw_tag_triangle2(DiaItem * node, DiaItem * tag, DiaDrawControl * control,DrawShareData * ds, long x, long y,int margin);

extern void Price2Str(E15_String * str, long long price);

E15_String price_str;
//DiaEngine_Cairo *
void draw_attach_ref_line(DiaEngine_Cairo * draw,DiaDrawControl * dc,DrawShareData * ds,DiaDraw_Config * draw_config)
{
	//首先0轴
	if( !draw->cr )
		return;
	cairo_set_line_width(draw->cr, 0.6);
	double dashed1[] = { 1.0, 1.0 };

	cairo_set_dash(draw->cr, dashed1, 2, 1);
	DrawRGBA  color;
	color.red = 1.0;
	color.green = 0.0;
	color.blue = 0.0;
	color.alpha = 0.5;

	cairo_set_source_rgba(draw->cr, color.red, color.green, color.blue, color.alpha);

	long long val;
	for( int i=0; i< draw_config->range.ref_cnt; i++ )
	{
		val = draw_config->range.ref_val[i];
		if( val > draw_config->range.top )
			continue;
		if( val < draw_config->range.bottom )
			continue;
		long h = calc_y_pos(draw_config->range.top,draw_config->range.bottom,dc->image->buffer->info.height,dc->title_h,0, val);

		cairo_move_to(draw->cr, 0, h);
		cairo_line_to(draw->cr, dc->image->buffer->info.width, h);
		cairo_stroke(draw->cr);
	}
	cairo_set_dash(draw->cr, dashed1, 0, 0);
}


void draw_tag(DiaType * dt, DiaDrawControl * dc,DrawShareData * ds, DiaDraw_Config * draw_config, DiaDraw_Config * draw_color,int value_index)
{
	if( !((DiaEngine_Cairo*)dc->image->engine)->cr )
		return;
	if( value_index >= DiaTagBase_ValueMax )
		return ;
	DiaItem * node;
	if( !dc->data )
		return ;
	node = (DiaItem *)dc->data->At(dc->ddc->offset,0);
	if (!node)
		return;

	DiaItem * tag = 0;
	int view_height = 0;
	int value_range_init = 0;

	long long value_max = dc->value_max;
	long long value_min = dc->value_min;

	int margin = ds->font.id.Size;
	if( dt->draw_type >= DiaDrawType_Attach1 )
		margin = 0;

	double dashed1[] = { 5.0, 5.0 };

	draw_attach_ref_line((DiaEngine_Cairo*)dc->image->engine,dc,ds,draw_config);

	ItemBaseInfo_Config * config = &draw_config->values_info[value_index];

	DrawRGBA * color = &ds->tag_color[(dt->type_index + value_index) % 20];
	if( draw_color )
	{
		color = &config->color;
	}
	
	cairo_set_source_rgba(((DiaEngine_Cairo*)dc->image->engine)->cr, color->red, color->green, color->blue, color->alpha);
	cairo_set_line_width(((DiaEngine_Cairo*)dc->image->engine)->cr, config->line_width);

	long x = (ds->item_width << dc->ddc->zoom_in) / 2;
	long offset = 0;
	DiaItem * node2;

	if (draw_config->line)
	{
		//找到上一个连线点
		node2 = node;
		while (node2)
		{
			if (node2->PeekTag(dt->type_index))
			{
				node = node2;
				x -= offset;
				break;
			}
			node2 = (DiaItem *) node2->Pre();
			offset += (ds->item_width+ ds->item_space) << dc->ddc->zoom_in;
			if (!node2)
				break;
		}
	}

	cairo_new_path(((DiaEngine_Cairo*)dc->image->engine)->cr);

	long long y;

	if ( config->dash )
	{
		cairo_set_dash(((DiaEngine_Cairo*)dc->image->engine)->cr, dashed1, 5, 2);
	}
	while (node)
	{
		tag = node->PeekTag(dt->type_index);
		do
		{
			if (!tag)
				break;

			if (tag->tag->uuid == 0)
				break;

			y = calc_y_pos( value_max,value_min,dc->image->buffer->info.height,dc->title_h,margin,tag->tag->_value_arr[value_index]);

			if (draw_config->mode == 4)
			{
				draw_tag_rect(node, tag, dc, ds, x, y,margin);
				break;
			}

			if (draw_config->line)
			{
				if(draw_config->mode < 2 )
					cairo_line_to(((DiaEngine_Cairo*)dc->image->engine)->cr, (x >> dc->ddc->zoom_out), y);

			}

			if( draw_config->value )
			{
				//////↑↓⇑⇓⇧⇩⇅⇈⇉⇊
				price_str.FormatPrice(tag->tag->_value_arr[value_index], dc->bind->ins->info->product->magnification, dc->bind->ins->info->product->rounded);
				if( tag->tag->_type > 0 )
				{
					price_str.Append("[++]");
					cairo_move_to(((DiaEngine_Cairo*)dc->image->engine)->cr, (x >> dc->ddc->zoom_out)+draw_config->diameter / (1 << dc->ddc->zoom_out), y - 3);
				}
				else
				{
					price_str.Append("[--]");
					 cairo_move_to(((DiaEngine_Cairo*)dc->image->engine)->cr, (x >> dc->ddc->zoom_out)+draw_config->diameter / (1 << dc->ddc->zoom_out), y+13);
				}
				cairo_show_text(((DiaEngine_Cairo*)dc->image->engine)->cr, price_str.c_str());
			}

			switch (draw_config->mode)
			{
			case 1:
				if (dc->ddc->zoom_out < 2)
				{
                    cairo_move_to(((DiaEngine_Cairo*)dc->image->engine)->cr, (x >> dc->ddc->zoom_out)+draw_config->diameter / (1 << dc->ddc->zoom_out), y);
                    cairo_arc(((DiaEngine_Cairo*)dc->image->engine)->cr, x >> dc->ddc->zoom_out, y, draw_config->diameter / (1 << dc->ddc->zoom_out), 0, 2 * M_PI);
				}
				break;
			case 2:
				draw_tag_triangle2(node, tag, dc,  ds,  x, y,margin);
				break;
			case 3:
				if( tag->tag->_type < 0 )
					cairo_set_source_rgba(((DiaEngine_Cairo*)dc->image->engine)->cr, 1.0 - color->red, 1.0 - color->green, 1.0 - color->blue, color->alpha);
				else
					cairo_set_source_rgba(((DiaEngine_Cairo*)dc->image->engine)->cr, color->red, color->green, color->blue, color->alpha);
				draw_tag_triangle1(node, tag, dc,  ds,  x, y,margin);
				break;
			default:
				break;
			}
			cairo_move_to(((DiaEngine_Cairo*)dc->image->engine)->cr, x >> dc->ddc->zoom_out, y);
		} while (0);

		x += (ds->item_width + ds->item_space) << dc->ddc->zoom_in;
		if ((x >> dc->ddc->zoom_out) >= dc->image->buffer->info.width)
			break;

		node = (DiaItem *) node->Next();
	}

	if (draw_config->line && !tag && node)
	{
		//找到上一个连线点
		node2 = (DiaItem *) node->Next();

		while (node2)
		{
			x += (ds->item_width + ds->item_space) << dc->ddc->zoom_in;
			tag = node2->PeekTag(dt->type_index);
			if (!tag)
			{
				node2 = (DiaItem *) node2->Next();
				continue;
			}

			y = calc_y_pos( value_max,value_min,dc->image->buffer->info.height,dc->title_h,margin,tag->tag->_value_arr[value_index]);

			cairo_line_to(((DiaEngine_Cairo*)dc->image->engine)->cr, x >> dc->ddc->zoom_out, y);
			break;
		}
	}
	cairo_stroke(((DiaEngine_Cairo*)dc->image->engine)->cr);

	if ( config->dash )
	{
		cairo_set_dash(((DiaEngine_Cairo*)dc->image->engine)->cr, dashed1, 0, 0);
	}
}

void calc_tag_val_range(DiaType * dt, DiaDrawControl * dc,DrawShareData * ds)
{
	if( dt->draw_type ==  DiaDrawType_Attach2)
	{
		dc->value_max = dt->draw_max;
		dc->value_min = dt->draw_min;
		return;
	}
	if( dt->draw_type < DiaDrawType_Attach1 )
		return;

	if( !dc->data )
		return ;

	DiaItem * node = (DiaItem *)dc->data->At(dc->ddc->offset,0);
	if (!node)
		return;

	int i;
	DiaItem * tag = 0;
	int value_range_init = 0;

	long long value_max = dc->value_max;
	long long value_min = dc->value_min;
	//需要单独计算范围
	DiaItem * node2 = node;
	int val_cnt = dt->value_cnt;
	if( val_cnt < 1 )
		val_cnt = 1;
	else if( val_cnt > DiaTagBase_ValueMax ) 
		val_cnt = DiaTagBase_ValueMax;

	long x = (ds->item_width << dc->ddc->zoom_in) / 2;
	while (node2)
	{
		tag = node2->PeekTag(dt->type_index);
		do
		{
			if (!tag)
				break;
			if (tag->tag->uuid == 0)
				break;

			if( !value_range_init )
			{
				value_range_init = 1;
				value_max = tag->tag->_value_arr[0];
				value_min = tag->tag->_value_arr[0];
			}

			for( i=0 ; i< dt->value_cnt ; i++)
			{
				if( tag->tag->_value_arr[i] > value_max )
					value_max = tag->tag->_value_arr[i];
				if( tag->tag->_value_arr[i] < value_min )
					value_min = tag->tag->_value_arr[i];
			}

		} while (0);

		x += (ds->item_width + ds->item_space) << dc->ddc->zoom_in;
		if ((x >> dc->ddc->zoom_out) >= dc->image->buffer->info.width)
			break;
		node2 = (DiaItem *) node2->Next();
	}

	if( value_max <= value_min )
	{
		value_max = value_min + 1;
	}
	dc->value_max = value_max;
	dc->value_min = value_min;
	if( strcmp(dt->class_name,"vix") == 0 )
		dc->value_min = 0;
}

void draw_tag(DiaType * dt, DiaDrawControl * dc,DrawShareData * ds, DiaDraw_Config * draw_config,DiaDraw_Config * draw_color)
{
	if( !((DiaEngine_Cairo*)dc->image->engine)->cr )
		return;
	calc_tag_val_range(dt,dc,ds);
	if( dt->value_cnt < 2)
	{
		draw_tag(dt,dc,ds,draw_config,draw_color,0);
		return ;
	}
	int i = 0;
	int val_cnt = dt->value_cnt;
	if( val_cnt > DiaTagBase_ValueMax ) 
		val_cnt = DiaTagBase_ValueMax;
	for( i=0; i< val_cnt ; i++ )
		draw_tag(dt,dc,ds,draw_config,draw_color,i);
}


void draw_tag_rect(DiaItem * node, DiaItem * tag, DiaDrawControl * dc,DrawShareData * ds, long x, long y,int margin)
{
	if( !((DiaEngine_Cairo*)dc->image->engine)->cr )
		return;
	double dy;

	if (!tag->ext)
		return;

	if (tag->ext_len != sizeof(DiaDpo))
		return;
	//获得矩形的终止坐标
	DiaItem * node2 = (DiaItem *) node->Next();
	DiaDpo * dpo = (DiaDpo *) tag->ext;

	long long diff = 0;
	while (node2)
	{
		if (node2->tag->_date > dpo->date)
			break;
		if (node2->tag->_date == dpo->date)
		{
			if (node2->tag->_seq > dpo->seq)
				break;
		}
		diff++;
		node2 = (DiaItem *) node2->Next();

		if (((x + diff * ((ds->item_width + ds->item_space) << dc->ddc->zoom_in)) >> dc->ddc->zoom_out) >= dc->image->buffer->info.width)
			break;
	}

	long x2 = diff * ((ds->item_width + ds->item_space) << dc->ddc->zoom_in);
	long long y2 = calc_y_pos( dc->value_max,dc->value_min,dc->image->buffer->info.height,dc->title_h,margin,dpo->price);


	cairo_rectangle(((DiaEngine_Cairo*)dc->image->engine)->cr, x >> dc->ddc->zoom_out, y, (x2 >> dc->ddc->zoom_out), y2 - y);
	cairo_stroke(((DiaEngine_Cairo*)dc->image->engine)->cr);

}

void draw_tag_up_arrow(cairo_t * cr, long x, long y,int margin)
{
	//cairo_move_to(cr,x>>dc->ddc->zoom_out,y);
}

void draw_tag_down_arrow(cairo_t * cr, long x, long y,int margin)
{
	//cairo_move_to(cr,x>>dc->ddc->zoom_out,y);
}

//普通三角形
void draw_tag_triangle1(DiaItem * node, DiaItem * tag, DiaDrawControl * dc,DrawShareData * ds, long x, long y,int margin)
{
	if( !((DiaEngine_Cairo*)dc->image->engine)->cr )
		return;	
	double dy;
	if (!tag->ext)
	{
		return;
	}
	if (tag->ext_len != sizeof(DiaAvgTriangle))
	{
		return;
	}
	DiaAvgTriangle * triangle = (DiaAvgTriangle *) tag->ext;

	struct
	{
		long long x;	//x坐标
		long long y;	//y坐标
	}point[3];

	point[1].x = x;
	point[0].x = ( x - (triangle->middle_left )*((ds->item_width + ds->item_space) << dc->ddc->zoom_in) );
	point[2].x = ( x + (triangle->middle_right)*((ds->item_width + ds->item_space) << dc->ddc->zoom_in) );
	

	if( tag->tag->_type > 0 )
	{
		point[0].y = calc_y_pos( dc->value_max,dc->value_min,dc->image->buffer->info.h,dc->title_h,margin,triangle->left.price_min);
		point[1].y = calc_y_pos( dc->value_max,dc->value_min,dc->image->buffer->info.h,dc->title_h,margin,triangle->middle.price_max);
		point[2].y = calc_y_pos( dc->value_max,dc->value_min,dc->image->buffer->info.h,dc->title_h,margin,triangle->right.price_min);
	}
	else
	{
		point[0].y = calc_y_pos( dc->value_max,dc->value_min,dc->image->buffer->info.h,dc->title_h,margin,triangle->left.price_max);
		point[1].y = calc_y_pos( dc->value_max,dc->value_min,dc->image->buffer->info.h,dc->title_h,margin,triangle->middle.price_min);
		point[2].y = calc_y_pos( dc->value_max,dc->value_min,dc->image->buffer->info.h,dc->title_h,margin,triangle->right.price_max);
	}

	cairo_move_to(((DiaEngine_Cairo*)dc->image->engine)->cr,point[0].x >>dc->ddc->zoom_out,point[0].y);
	cairo_line_to(((DiaEngine_Cairo*)dc->image->engine)->cr, point[1].x >> dc->ddc->zoom_out, point[1].y);
	cairo_line_to(((DiaEngine_Cairo*)dc->image->engine)->cr, point[2].x >> dc->ddc->zoom_out, point[2].y);
	cairo_line_to(((DiaEngine_Cairo*)dc->image->engine)->cr, point[0].x >> dc->ddc->zoom_out, point[0].y);

	cairo_stroke(((DiaEngine_Cairo*)dc->image->engine)->cr);

}

void draw_tag_triangle2(DiaItem * node, DiaItem * tag, DiaDrawControl * dc,DrawShareData * ds, long x, long y,int margin)
{
	if( !((DiaEngine_Cairo*)dc->image->engine)->cr )
		return;	
	double dy;

	if (!tag->ext)
		return;
	if (tag->ext_len != sizeof(DiaTriangle))
		return;
	DiaTriangle * triangle = (DiaTriangle *) tag->ext;

	struct
	{
		long long x;	//x坐标
		long long y;	//y坐标
	}point[4],pointBi[3];

	point[0].x = x;
	point[0].y = calc_y_pos( dc->value_max,dc->value_min,dc->image->buffer->info.h,dc->title_h,margin,triangle->point[0].price);

	point[1].x = ( x + triangle->point[1].distance*((ds->item_width + ds->item_space) << dc->ddc->zoom_in) );
	point[1].y = calc_y_pos( dc->value_max,dc->value_min,dc->image->buffer->info.h,dc->title_h,margin,triangle->point[1].price);


	point[2].x = ( x + triangle->end[0].distance*((ds->item_width + ds->item_space) << dc->ddc->zoom_in) );
	point[2].y = calc_y_pos( dc->value_max,dc->value_min,dc->image->buffer->info.h,dc->title_h,margin,triangle->end[0].price);

	point[3].x = ( x + triangle->end[1].distance*((ds->item_width + ds->item_space) << dc->ddc->zoom_in) );
	point[3].y = calc_y_pos( dc->value_max,dc->value_min,dc->image->buffer->info.h,dc->title_h,margin,triangle->end[1].price);

	//绘制上下斜边
	cairo_set_line_width( ((DiaEngine_Cairo*)dc->image->engine)->cr, 1.2);

	cairo_move_to(((DiaEngine_Cairo*)dc->image->engine)->cr,x>>dc->ddc->zoom_out,point[0].y);
	cairo_line_to(((DiaEngine_Cairo*)dc->image->engine)->cr, point[2].x >> dc->ddc->zoom_out, point[2].y);

	cairo_stroke(((DiaEngine_Cairo*)dc->image->engine)->cr);

	cairo_move_to(((DiaEngine_Cairo*)dc->image->engine)->cr, point[3].x >> dc->ddc->zoom_out, point[3].y);
	cairo_line_to(((DiaEngine_Cairo*)dc->image->engine)->cr, point[1].x>>dc->ddc->zoom_out,point[1].y);

	cairo_stroke(((DiaEngine_Cairo*)dc->image->engine)->cr);

	//绘制5点连线
	double dashed1[] = { 4.0, 4.0 };
	cairo_set_dash(((DiaEngine_Cairo*)dc->image->engine)->cr, dashed1, 2, 1);
	cairo_move_to(((DiaEngine_Cairo*)dc->image->engine)->cr,x>>dc->ddc->zoom_out,point[0].y);
	cairo_line_to(((DiaEngine_Cairo*)dc->image->engine)->cr, point[1].x >> dc->ddc->zoom_out, point[1].y);

	pointBi[0].x = ( x + triangle->point[2].distance*((ds->item_width + ds->item_space) << dc->ddc->zoom_in) );
	pointBi[0].y = calc_y_pos(dc->value_max,dc->value_min,dc->image->buffer->info.h,dc->title_h,margin,triangle->point[2].price);

	cairo_line_to(((DiaEngine_Cairo*)dc->image->engine)->cr, pointBi[0].x >> dc->ddc->zoom_out, pointBi[0].y);

	pointBi[1].x = ( x + triangle->point[3].distance*( (ds->item_width + ds->item_space)<< dc->ddc->zoom_in) );
	pointBi[1].y = calc_y_pos( dc->value_max,dc->value_min,dc->image->buffer->info.h,dc->title_h,margin,triangle->point[3].price);

	cairo_line_to(((DiaEngine_Cairo*)dc->image->engine)->cr, pointBi[1].x >> dc->ddc->zoom_out, pointBi[1].y);

	pointBi[2].x = ( x + triangle->point[4].distance*( (ds->item_width + ds->item_space) << dc->ddc->zoom_in) );
	pointBi[2].y = calc_y_pos( dc->value_max,dc->value_min,dc->image->buffer->info.h,dc->title_h,margin,triangle->point[4].price);

	cairo_line_to(((DiaEngine_Cairo*)dc->image->engine)->cr, pointBi[2].x >> dc->ddc->zoom_out, pointBi[2].y);
	cairo_stroke(((DiaEngine_Cairo*)dc->image->engine)->cr);
	//

	cairo_set_dash(((DiaEngine_Cairo*)dc->image->engine)->cr, dashed1, 0, 0);

	//标注价格
	price_str.FormatPrice(triangle->point[0].price, dc->bind->ins->info->product->magnification, dc->bind->ins->info->product->rounded);
	if( triangle->point[0].type > 0 )
		cairo_move_to(((DiaEngine_Cairo*)dc->image->engine)->cr, (x >> dc->ddc->zoom_out), point[0].y - 3);
	else
		cairo_move_to(((DiaEngine_Cairo*)dc->image->engine)->cr, (x >> dc->ddc->zoom_out), point[0].y + 13);
	cairo_show_text(((DiaEngine_Cairo*)dc->image->engine)->cr, price_str.c_str());

	price_str.FormatPrice(triangle->point[1].price, dc->bind->ins->info->product->magnification, dc->bind->ins->info->product->rounded);
	if( triangle->point[1].type > 0 )
		cairo_move_to(((DiaEngine_Cairo*)dc->image->engine)->cr, (point[1].x >> dc->ddc->zoom_out), point[1].y - 3);
	else
		cairo_move_to(((DiaEngine_Cairo*)dc->image->engine)->cr, (point[1].x >> dc->ddc->zoom_out), point[1].y + 13);
	cairo_show_text(((DiaEngine_Cairo*)dc->image->engine)->cr, price_str.c_str());


	price_str.FormatPrice(triangle->point[2].price, dc->bind->ins->info->product->magnification, dc->bind->ins->info->product->rounded);
	if( triangle->point[2].type > 0 )
		cairo_move_to(((DiaEngine_Cairo*)dc->image->engine)->cr, (pointBi[0].x >> dc->ddc->zoom_out), pointBi[0].y - 3);
	else
		cairo_move_to(((DiaEngine_Cairo*)dc->image->engine)->cr, (pointBi[0].x >> dc->ddc->zoom_out), pointBi[0].y + 13);
	cairo_show_text(((DiaEngine_Cairo*)dc->image->engine)->cr, price_str.c_str());

	price_str.FormatPrice(triangle->point[3].price, dc->bind->ins->info->product->magnification, dc->bind->ins->info->product->rounded);
	if( triangle->point[3].type > 0 )
		cairo_move_to(((DiaEngine_Cairo*)dc->image->engine)->cr, (pointBi[1].x >> dc->ddc->zoom_out), pointBi[1].y - 3);
	else
		cairo_move_to(((DiaEngine_Cairo*)dc->image->engine)->cr, (pointBi[1].x >> dc->ddc->zoom_out), pointBi[1].y + 13);
	cairo_show_text(((DiaEngine_Cairo*)dc->image->engine)->cr, price_str.c_str());

	price_str.FormatPrice(triangle->point[4].price, dc->bind->ins->info->product->magnification, dc->bind->ins->info->product->rounded);
	if( triangle->point[4].type > 0 )
		cairo_move_to(((DiaEngine_Cairo*)dc->image->engine)->cr, (pointBi[2].x >> dc->ddc->zoom_out), pointBi[2].y - 3);
	else
		cairo_move_to(((DiaEngine_Cairo*)dc->image->engine)->cr, (pointBi[2].x >> dc->ddc->zoom_out), pointBi[2].y + 13);
	cairo_show_text(((DiaEngine_Cairo*)dc->image->engine)->cr, price_str.c_str());
	cairo_stroke(((DiaEngine_Cairo*)dc->image->engine)->cr);
}
