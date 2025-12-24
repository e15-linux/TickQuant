#include "gtk_draw.h"



int E15_DrawImage::ReSize(int w,int h,int scale)
{
	do
	{
		if( m_buffer.is_change(w, h, scale) )
			break;
		if( !surface )
			break;
		return 0;
	}while(0);

	engine->UnBind();
	if( surface )
	{
		cairo_surface_destroy(surface);
		surface = 0;
	}
	m_buffer.info.w = w;
	m_buffer.info.h = h;
	m_buffer.info.scale = scale;
	surface = cairo_image_surface_create (CAIRO_FORMAT_ARGB32,w,h);
	cairo_surface_set_device_scale(surface,scale,scale);
	m_buffer.pData = cairo_image_surface_get_data(surface);
	m_buffer.iLineStride = cairo_image_surface_get_stride(surface );

	engine->Bind(buffer);
	return 1;

}

void E15_DrawImage::DrawBegin()
{
	if( surface )
		cairo_surface_mark_dirty(surface);
}

void E15_DrawImage::DrawFinish()
{
	if( surface )
		cairo_surface_flush(surface);
}


E15_DrawImage::E15_DrawImage()
{
	surface = 0;
	buffer = &m_buffer;
	owner = 0;
	engine = CreateDrawEngine();	//绘图引擎
}

E15_DrawImage::~E15_DrawImage()
{
	delete engine;
	if( surface )
		cairo_surface_destroy(surface);
}


E15_DrawImage_DoubleBuffer::E15_DrawImage_DoubleBuffer()
{
	available = new E15_DrawImage;
	drawing = new E15_DrawImage;
}

E15_DrawImage_DoubleBuffer::~E15_DrawImage_DoubleBuffer()
{
	delete available ;
	delete drawing;
}
