#ifndef __Gtk_Draw_H
#define __Gtk_Draw_H

#include <cairo/cairo.h>

#include "E15_queue.h"
#include "dia_draw.h"

class E15_DrawImage : public DiaImageBase
{
public:
	virtual int ReSize(int w,int h,int scale);
	virtual void DrawBegin() ;	//用于对象更新标志
	virtual void DrawFinish() ;		//用于对象更新标志
public:
	E15_DrawImage();
	virtual ~E15_DrawImage();

	cairo_surface_t * surface;//图像数据
private:
	DiaImageBuffer  m_buffer;
};

class E15_DrawImage_DoubleBuffer
{
public:
	E15_Id draw_id;
	E15_DrawImage * available;//当前可用的
	E15_DrawImage * drawing;

public:
	E15_DrawImage_DoubleBuffer();
	~E15_DrawImage_DoubleBuffer();
};

#endif
