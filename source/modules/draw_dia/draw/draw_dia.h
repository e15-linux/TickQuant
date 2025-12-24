#ifndef __Draw_Dia_H
#define __Draw_Dia_H

#include "E15_map.h"
#include "dia_draw.h"
#include "draw_control.h"

#include "draw_obj.h"

class DiaDataBindHelper;
class  DiaImageHelper : public DiaDrawHelper
{
public:
	virtual ~DiaImageHelper();
	DiaImageHelper();

	virtual void   Reset();
	virtual int GetType();

	void draw_tag(DrawShareData * ds,DiaType * tag);

	virtual void ReDraw(DrawShareData * ds) ;
	virtual int ReSize(DrawShareData * ds,int w,int h,int scale);

	virtual int Zoom(DrawShareData * ds,int ) ;
	virtual int MouseMove(DrawShareData * ds,int x,int y,unsigned long seq) ;
	virtual int MouseClick(DrawShareData * ds,int x,int y,MousePressEvt_Button button,MousePressEvt_Type type) ;

	virtual int PageUp(DrawShareData * ds,int) ;
	virtual int PageDown(DrawShareData * ds,int );

	virtual int Left(DrawShareData * ds,int ctrl) ;
	virtual int Right(DrawShareData * ds,int ctrl);

	virtual int Home(DrawShareData * ds);
	virtual int End(DrawShareData * ds);

	virtual int CheckDraw(DrawShareData * ds);
	virtual void Init(DrawShareData * ds);
	
	void OnHistoryDia(E15_QIF_Instrument * ins,DiaItem * data,int bLast,void * loader);
	
public:
	E15_Id m_id;

	DiaDataBindHelper * data;
	E15_Intmap *dia_list;
	E15_Intmap  dia_list_obj;
	union
	{
		struct
		{
			char draw_data;
			char draw_dia;
			char draw_depth;
			char draw_macd;
			char draw_volume;
			char draw_resize;
		};
		long draw_flags;
	};

	DiaMouseInfo mouse;
	DiaDrawControl control;
	E15_Tree *m_header;

private:

	int  doReDraw(DrawShareData * ds);
	void real_draw(DrawShareData * ds,int redraw);

	int MouseMoveDia(DrawShareData * ds,int x,int y);
	int MouseMoveVol(DrawShareData * ds,int x,int y);
	int MouseMoveMACD(DrawShareData * ds,int x,int y);
	int MouseMoveAttach(DrawShareData * ds,int x,int y,DiaType * dt);
};

int do_draw_image(DiaDrawRef * image,DrawShareData * ds);
int image_on_dominant(DiaDrawObjContainer * image,E15_QIF_Product * p);

#endif
