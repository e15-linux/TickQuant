#include <string.h>

#include "dia_data.h"

#include "draw_obj.h"

DiaDataBindHelper::DiaDataBindHelper()
{
	memset(&ddc,0,sizeof(ddc));
	ddc.auto_scroller = 1;
	data = 0;
	update.flags = 0;
	ddc.text = &text;

	bind.ins = 0;
	bind.dt = 0;
	bind.tags = &tag_list;

	image_list = new E15_Queue(0,0);

}

DiaDataBindHelper::~DiaDataBindHelper()
{
	DiaDrawRef * ref = (DiaDrawRef * )image_list->Head(0);
	while(ref )
	{
		ref->Remove();
		ref = (DiaDrawRef * )image_list->Head(0);
	}
	delete image_list;
}

int DiaDataBindHelper::GetType()
{
	return 0;//数据控制
}

int DiaDataBindHelper::CheckDraw(DrawShareData * ds)
{
	if( !bind.ins )
		return 0;
	if( !bind.dt )
		return 0;
	if( !data )
		return 0;
	if( !ddc.draw )
		return 0;
	return 1;
}

void DiaDataBindHelper::Reset()
{
	memset(&ddc,0,sizeof(ddc));
	data = 0;
	update.flags = 0;
	ddc.text = &text;

	bind.ins = 0;
	bind.dt = 0;

	text.info.Reset();
	text.mouse_price.Reset();
	text.title.Reset();
	view = 0;
}

