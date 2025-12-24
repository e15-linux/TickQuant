#ifndef __Dia_Cairo_H
#define __Dia_Cairo_H

#include <cairo/cairo.h>

#include "dia_draw.h"


class DiaEngine_Cairo : public DiaDrawEngine
{
public:
	virtual void ClearBackground(double r,double g,double b,double a);
	virtual void Bind(DiaImageBuffer * buffer);
	virtual void UnBind();
	virtual void Flush();
	virtual unsigned int  ClearIndex();
	virtual void Copy(DiaDrawEngine * src);
	virtual void Copy(DiaDrawEngine * src,int x,int y);
	virtual int IsBind();
	virtual DrawEngineBgColor * BgColor();
	virtual void SetFont(void * font);
public:
	DiaEngine_Cairo();
	virtual ~DiaEngine_Cairo();
public:
	cairo_t	* cr;
	cairo_surface_t * surface;

	DiaImageBuffer buffer;

	DrawEngineBgColor bg_color;

private:
	unsigned int clear_index;
	void * font_face;
};

typedef struct TickDrawInfo
{
	long y;
	const MarketDepthData2 * depth;
	long long ask_bid_cnt;
	MarketBidAsk  *ask_bid;
}TickDrawInfo;

#endif
