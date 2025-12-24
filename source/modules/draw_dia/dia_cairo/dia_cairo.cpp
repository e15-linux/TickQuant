#include "dia_cairo.h"



DiaEngine_Cairo::DiaEngine_Cairo()
{
	cr = 0;
	surface = 0;
	clear_index = 0;

	bg_color.r = 0;
	bg_color.g = 0;
	bg_color.b = 0;
	bg_color.a = 1;
	font_face = 0;
}

DiaEngine_Cairo::~DiaEngine_Cairo()
{
	if( cr )
		cairo_destroy(cr);
	if( surface )
		cairo_surface_destroy(surface);

	cr = 0;
	surface = 0;
}

void DiaEngine_Cairo::UnBind()
{
	if( cr )
		cairo_destroy(cr);
	if( surface )
		cairo_surface_destroy(surface);

	cr = 0;
	surface = 0;

	buffer.info.w = 0;
	buffer.info.h = 0;
	buffer.pData = 0;
}

void DiaEngine_Cairo::Flush()
{
	if( !surface )
		return ;
	cairo_surface_flush(surface);
}

void DiaEngine_Cairo::ClearBackground(double r,double g,double b,double a)
{
	bg_color.r = r;
	bg_color.g = g;
	bg_color.b = b;
	bg_color.a = a;
	if( !cr )
		return ;
	cairo_set_source_rgba(cr, r,g,b,a);
	cairo_rectangle(cr, 0, 0, buffer.info.w , buffer.info.h);
	cairo_fill(cr);
	clear_index++;
	if( clear_index == 0 )
		clear_index = 1;

}

unsigned int  DiaEngine_Cairo::ClearIndex()
{
	return clear_index;
}

void DiaEngine_Cairo::Copy(DiaDrawEngine * src)
{
	if( this == src )
		return ;
	if(!cr )
		return ;
	if( !((DiaEngine_Cairo*)src)->surface )
		return;
	if( buffer.info.is_change(((DiaEngine_Cairo*)src)->buffer.info.w, ((DiaEngine_Cairo*)src)->buffer.info.h, ((DiaEngine_Cairo*)src)->buffer.info.scale) )
		return ;
	DrawEngineBgColor * bg = src->BgColor();
	bg_color.r = bg->r;
	bg_color.g = bg->g;
	bg_color.b = bg->b;
	bg_color.a = bg->a;

	cairo_set_source_surface(cr, ((DiaEngine_Cairo*)src)->surface, 0, 0);
	cairo_paint(cr);
	clear_index = 1;

}

void DiaEngine_Cairo::Copy(DiaDrawEngine * src,int x,int y)
{
	if( this == src )
		return ;
	if(!cr )
		return ;
	if( !((DiaEngine_Cairo*)src)->surface )
		return;
/*
	if( buffer.info.is_change(((DiaEngine_Cairo*)src)->buffer.info.w, ((DiaEngine_Cairo*)src)->buffer.info.h, ((DiaEngine_Cairo*)src)->buffer.info.scale) )
		return ;
*/
	DrawEngineBgColor * bg = src->BgColor();
	bg_color.r = bg->r;
	bg_color.g = bg->g;
	bg_color.b = bg->b;
	bg_color.a = bg->a;

	cairo_set_source_surface(cr, ((DiaEngine_Cairo*)src)->surface, x, y);
	cairo_paint(cr);
	clear_index = 1;
}

int DiaEngine_Cairo::IsBind()
{
	if( !cr )
		return 0;
	return 1;
}

void DiaEngine_Cairo::Bind(DiaImageBuffer * buf)
{
	do
	{
		if( !cr )
			break;
		if( buffer.is_change(buf->info.w, buf->info.h, buf->info.scale) )
			break;
		if( buffer.pData != buf->pData )
			break;
		return ;
	}while(0);

	buffer.info.width = buf->info.width ;
	buffer.info.height = buf->info.height;
	buffer.info.scale = buf->info.scale;

	buffer.pData = buf->pData;
	buffer.iLineStride = buf->iLineStride;

	clear_index = 0;
	if( cr )
		cairo_destroy(cr);
	if( surface )
		cairo_surface_destroy(surface);
	cr = 0;
	surface = 0;

	surface = cairo_image_surface_create_for_data (buffer.pData,CAIRO_FORMAT_ARGB32,
			buffer.info.width,buffer.info.height,buffer.iLineStride);
	cairo_surface_set_device_scale(surface,buffer.info.scale,buffer.info.scale);
	cr = cairo_create(surface);
	if( font_face )
		cairo_set_font_face(cr,(cairo_font_face_t*)font_face);
}

void DiaEngine_Cairo::SetFont(void * ff)
{
	if( font_face == ff )
		return ;
	font_face = ff;
	if( !cr )
		return ;
	cairo_set_font_face(cr,(cairo_font_face_t*)font_face);
}

DrawEngineBgColor * DiaEngine_Cairo::BgColor()
{
	return &bg_color;
}

E15_dia_draw_API DiaDrawEngine * CreateDrawEngine()
{
	return new DiaEngine_Cairo;
}
