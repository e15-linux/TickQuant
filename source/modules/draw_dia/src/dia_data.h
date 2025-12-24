#ifndef __Dia_Data_H
#define __Dia_Data_H

#include "E15_queue.h"

#include "dia_draw.h"
#include "draw_control.h"

class  DiaDataBindHelper : public DiaDrawHelper
{
public:
	virtual ~DiaDataBindHelper();
	DiaDataBindHelper();

	virtual void Reset();
	virtual int GetType();

	virtual int CheckDraw(DrawShareData * ds);
public:
	DiaDataBind bind;
	E15_Queue * data;//当前使用的数据
	union
	{
		struct
		{
			char depth;
			char dia;
		};
		int flags;
	}update;
	DiaDataControl ddc;
	DiaDataTextInfo text;

	E15_Queue * image_list;
	E15_Intmap tag_list;
};

#endif
