#include <string.h>

#include "E15_queue.h"
#include "E15_debug.h"

#include "draw_control.h"
#include "data_mgr.h"
#include "dia_cairo.h"

#ifndef M_PI
#define M_PI           3.14159265358979323846  /* pi */
#endif

void do_draw_clear_bg(DiaDrawEngine * graph_helper,DrawShareData * ds,int x,int y,int width,int height,DrawRGBA * color)
{
	DiaEngine_Cairo * image = (DiaEngine_Cairo*)graph_helper;
	if( !image->cr )
		return ;
	cairo_set_source_rgba(image->cr, color->red,color->green,color->blue,color->alpha);
	cairo_rectangle(image->cr, x, y, width * image->buffer.info.scale, height * image->buffer.info.scale);
	cairo_fill(image->cr);
}

void do_draw_line(DiaDrawEngine * graph_helper ,int x,int y,int x1,int y1)
{
	DiaEngine_Cairo * image = (DiaEngine_Cairo*)graph_helper;
	if( !image->cr )
		return ;
	cairo_move_to(image->cr, x, y);
	cairo_line_to(image->cr,x1, y1);
	cairo_stroke(image->cr);
}

void do_draw_depth_icon(DiaDrawEngine * graph_helper,DrawShareData * ds,int x,int y,int status ,int row_w,int row_h,int rr)
{
	int xx = x + row_w / 2;
	int r = rr / 4;
/*	r *= 3;
	r >>= 2;*/
	DiaEngine_Cairo * image = (DiaEngine_Cairo*)graph_helper;
	if( !image->cr )
		return ;
	cairo_set_source_rgba(image->cr, 1,0,0,1);

	switch(status)
    {
    case -1:
    case 0://子元素
    	cairo_move_to(image->cr, xx, y - row_h/2);
    	cairo_line_to(image->cr, xx, y);
    	cairo_line_to(image->cr, x+row_w, y);
    	if( status == 0 )
    		break;
    	cairo_stroke(image->cr);
    	cairo_move_to(image->cr, xx, y);
    	cairo_line_to(image->cr, xx, y+ row_h/2);
    	break;
    case 1://自选
    	cairo_arc(image->cr,xx,y,r,0,2*M_PI);
    	cairo_fill(image->cr);
		break;
    case 2://折叠
		cairo_move_to(image->cr, xx-r, y-r);
		cairo_line_to(image->cr,xx+r,y- r);
		cairo_line_to(image->cr,xx+r,y + r);
		cairo_line_to(image->cr,xx-r,y +r);
		cairo_line_to(image->cr,xx-r,y-r);
		cairo_stroke(image->cr);
		//十字架
		cairo_move_to(image->cr, xx, y - r);
		cairo_line_to(image->cr,xx,y + r);
		cairo_stroke(image->cr);
		cairo_move_to(image->cr,xx - r, y);
		cairo_line_to(image->cr,xx + r, y);
		cairo_stroke(image->cr);
		break;
    case 3://展开
		cairo_move_to(image->cr, xx- r, y -r);
		cairo_line_to(image->cr,xx + r,y-r);
		cairo_line_to(image->cr,xx + r,y +r);
		cairo_line_to(image->cr,xx - r,y+ r);
		cairo_line_to(image->cr,xx - r,y -r);
		cairo_stroke(image->cr);
		cairo_move_to(image->cr,xx - r, y);
		cairo_line_to(image->cr,xx + r, y);
		cairo_stroke(image->cr);
		break;
	default:
		break;
    }
	cairo_stroke(image->cr);
}

void do_draw_set_font(DrawShareData * ds,DiaDrawEngine * graph_helper,int Size)
{
	DiaEngine_Cairo * image = (DiaEngine_Cairo*)graph_helper;
	if( !image->cr )
		return ;
	// if( ds->font_face )
	// {
	// 	cairo_set_font_face(image->cr,(cairo_font_face_t*)ds->font_face);
	// }
	if( Size <=0 )
	{
		return ;
	}
	cairo_set_font_size(image->cr, Size);
}

void do_draw_set_color(DiaDrawEngine * graph_helper,DrawRGBA * color)
{
	DiaEngine_Cairo * image = (DiaEngine_Cairo*)graph_helper;
	if( !image->cr )
		return ;
	cairo_set_source_rgba(image->cr, color->red,color->green,color->blue,color->alpha);
}

int  do_text_width_calc(DiaDrawEngine * graph_helper,DrawShareData * ds,const char * data)
{
	DiaEngine_Cairo * image = (DiaEngine_Cairo*)graph_helper;
	if( !image->cr )
		return 0;
	cairo_text_extents_t text;
	cairo_text_extents(image->cr,data,&text);

	return text.width;
}

void do_draw_depth_text(DiaDrawEngine * graph_helper,DrawShareData * ds,const char * data , DepthItemDrawInfo * info,int offset)
{
	DiaEngine_Cairo * image = (DiaEngine_Cairo*)graph_helper;
	if( !image->cr )
		return ;
	cairo_text_extents_t text;
	cairo_text_extents(image->cr,data,&text);

	if( text.width > info->max_width )
    	info->max_width = text.width;

    int y = 0;
    if( info->height > text.height )
    	y = (info->height - text.height)/ 2;
    if( text.width <= info->width )
    {
    	int x ;
    	if( info->align < 0 )
    		x = info->x;
    	else if( info->align == 0 )
    		x = info->x + (info->width - text.width) / 2;
    	else
    		x = info->x + (info->width - text.width);
    	x += offset;
        cairo_move_to(image->cr,x,info->y + info->height - y );
        cairo_show_text(image->cr,data);
        cairo_stroke(image->cr);
        return ;
    }
    //字符宽度越界
    cairo_surface_t * surface = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, info->width * image->buffer.info.scale, info->height * image->buffer.info.scale);
    cairo_surface_set_device_scale(surface,image->buffer.info.scale,image->buffer.info.scale);
    cairo_t * cr = cairo_create(surface);

	cairo_select_font_face(cr, "文泉驿等宽正黑", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_NORMAL);
	cairo_set_font_size(cr, info->font);

    int x = 0;
    if( info->align == 0 )
    {
    	//居中
    	x = -(text.width  - info->width) / 2 -2;
    }
    else if( info->align > 0 )
    {
    	//右对齐
    	x = -(text.width  - info->width)-2;
    }

	cairo_set_source_rgba(cr, info->bg->red,info->bg->green,info->bg->blue,info->bg->alpha);
	cairo_rectangle(cr, 0, 0, info->width * image->buffer.info.scale, info->height * image->buffer.info.scale);
	cairo_fill(cr);

	cairo_set_source_rgba(cr, info->text->red,info->text->green,info->text->blue,info->text->alpha);
	cairo_move_to(cr,x, info->height - y );
	cairo_show_text(cr,data);
	cairo_stroke(cr);
	cairo_surface_flush(surface);

	cairo_set_source_surface(image->cr, surface , info->x + offset, info->y);
	cairo_paint(image->cr);

	cairo_destroy(cr);
	cairo_surface_destroy(surface);
}


void do_draw_rect(DiaDrawEngine * graph_helper,int x,int y,int w,int h)
{
	DiaEngine_Cairo * image = (DiaEngine_Cairo*)graph_helper;
	if( !image->cr )
		return ;
	cairo_move_to(image->cr, x, y);
	cairo_rectangle(image->cr, x, y, w * image->buffer.info.scale, h * image->buffer.info.scale);
	cairo_stroke(image->cr);
}
