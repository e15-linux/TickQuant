#include "E15_debug.h"
#include "draw_obj.h"
#include "data_mgr.h"

#include "dia_data.h"

#include "draw_dia.h"
#include "draw_depth.h"

#include "draw_control.h"

int DiaImageBuffer::is_change(int _w,int _h,int _scale)
{
	return info.is_change(_w, _h, _scale);

}

DiaImageBuffer::DiaImageBuffer()
{
	iLineStride = 0;
	pData = 0;
}

DiaImageBuffer::~DiaImageBuffer()
{
}

InstrumentUserInfo::InstrumentUserInfo()
{
	dia_data = new DiaDataFactory;	//数据
	tick_update = 0;	//tick更新标志
	dia_update = 0;	//数据更新标志

	depth_notify = new E15_Queue(0,0);
	dia_notify = new E15_Queue(0,0);
}

InstrumentUserInfo::~InstrumentUserInfo()
{
	delete depth_notify;
	delete dia_notify;
	delete dia_data;
}

DiaDrawObjContainer::DiaDrawObjContainer()
{
	id = &obj_id;
	draw = 0;

	view = &m_view;
	m_view.flags = 0;
	obj_type = -1;
	m_view.visible = 1;

	ref = new DiaDrawRef;
	ref->draw = this;

	data_ref = new DiaDrawRef;
	data_ref->draw = this;
}

DiaDrawObjContainer::~DiaDrawObjContainer()
{
	delete data_ref;
	delete ref;
	delete draw;
}

int DiaDrawObjContainer::GetType()
{
	return obj_type;
}

void DiaDrawObjContainer::Reset()
{
	delete draw;
	draw = 0;
	id = &obj_id;
	m_view.flags = 0;

	m_view.info.w = 0;
	m_view.info.h = 0;
	m_view.info.scale = 1;
	obj_type = -1;
	m_view.visible = 1;

	ref->Remove();
}

void DiaDrawObjContainer::ReDraw(DrawShareData * ds)
{
	if( !draw )
		return;
	draw->ReDraw(ds);
}

int DiaDrawObjContainer::ReSize(DrawShareData * ds,int w,int h,int scale)
{
	if( !draw )
		return 0;
	return draw->ReSize(ds,w,h,scale);
}

void DiaDrawObjContainer::SetType(int type)
{
	do
	{
		if( !draw )
			break;
		if( draw->GetType() == type )
			return ;
		delete draw ;
		draw = 0;
	}while(0);

	obj_type = type;
	switch( type )
	{
	case 0://data
		draw = new DiaDataBindHelper;
		break;
	case 1://depth
		draw = new DiaDrawDepth;
		break;
	case 2://dia
		draw = new DiaImageHelper;
		break;
	default:
		obj_type = -1;
		break;
	}
	if( !draw )
		return ;
	draw->id = id;
	draw->view = &m_view;
}

int DiaDrawObjContainer::FontAdjust(DrawShareData * ds,int p)
{
	if( !draw )
		return 0;
	return draw->FontAdjust(ds,p);
}

int DiaDrawObjContainer::Zoom(DrawShareData * ds,int p)
{
	if( !draw )
		return 0;
	return draw->Zoom(ds,p);
}

int DiaDrawObjContainer::MouseMove(DrawShareData * ds,int x,int y,unsigned long seq)
{
	if( !draw )
		return 0;
	return draw->MouseMove(ds,x,y,seq);
}

int DiaDrawObjContainer::MouseClick(DrawShareData * ds,int x,int y,MousePressEvt_Button button,MousePressEvt_Type type)
{
	if( !draw )
		return 0;
	return draw->MouseClick(ds,x,y,button,type);
}

int DiaDrawObjContainer::PageUp(DrawShareData * ds,int x)
{
	if( !draw )
		return 0;
	return draw->PageUp(ds,x);
}

int DiaDrawObjContainer::PageDown(DrawShareData * ds,int x)
{
	if( !draw )
		return 0;
	return draw->PageDown(ds,x);
}

int DiaDrawObjContainer::Left(DrawShareData * ds,int ctrl)
{
	if( !draw )
		return 0;
	return draw->Left(ds,ctrl);
}

int DiaDrawObjContainer::Right(DrawShareData * ds,int ctrl)
{
	if( !draw )
		return 0;
	return draw->Right(ds,ctrl);
}

int DiaDrawObjContainer::Up(DrawShareData * ds)
{
	if( !draw )
		return 0;
	return draw->Up( ds);
}

int DiaDrawObjContainer::Down(DrawShareData * ds)
{
	if( !draw )
		return 0;
	return draw->Down(ds);
}

int DiaDrawObjContainer::Home(DrawShareData * ds)
{
	if( !draw )
		return 0;
	return draw->Home(ds);
}

int DiaDrawObjContainer::End(DrawShareData * ds)
{
	if( !draw )
		return 0;
	return draw->End(ds);
}

void DiaDrawObjContainer::ForceReDraw(DrawShareData * ds)
{
	if( !draw )
		return ;
	return draw->ForceReDraw(ds);
}

int DiaDrawObjContainer::CheckDraw(DrawShareData * ds)
{
	if( !draw )
		return 0;
	return draw->CheckDraw(ds);
}

E15_DepthDrawItem::E15_DepthDrawItem()
{
	ins = 0;
	sub_items = 0;
	expand = 0;
	ref = 0;
	master = 0;
	parent = 0;
	product = 0;
}

E15_DepthDrawItem::~E15_DepthDrawItem()
{
	delete master;
	delete sub_items;
}

int do_update_depth_flag(DiaDrawRef * ref,void * param)
{
	if( ref->draw->view->update )
		return 0;
	ref->draw->view->update = 1;
	return 0;
}


int do_update_image_dia_flag(DiaDrawRef * ref,void * param)
{
	if( ref->draw->view->update_dia )
		return 0;
	ref->draw->view->update_dia = 1;
	return 0;
}

int do_update_dia_flag(DiaDrawRef * ref,void * param)
{
	((DiaDrawObjContainer*)ref->draw)->data->image_list->each( (int (*)(E15_Object *,void *))do_update_image_dia_flag, 0);
	return 0;
}

int DiaImageInfo::is_change(int _w,int _h,int _scale)
{
	if( _w != w )
		return 1;
	if( _h != h )
		return 1;
	if( _scale != scale )
		return 1;
	return 0;
}

DiaImageInfo::DiaImageInfo()
{
	w = 0;
	h = 0;
	scale = 1;
}

DiaImageInfo::~DiaImageInfo()
{

}

DiaImageInfo & DiaImageInfo:: operator = (const DiaImageInfo & data)
{
    if (this == & data)
        return *this;

    w = data.w;
    h = data.h;
    scale = data.scale;
    return *this;
}


int operator == (const DiaImageInfo & a,const DiaImageInfo & b)
{
	if( a.w != b.w )
		return 0;
	if( a.h != b.h )
		return 0;
	if( a.scale != b.scale )
		return 0;
	return 1;
}

int operator != (const DiaImageInfo &a,const DiaImageInfo &b)
{
	if( a.w != b.w )
		return 1;
	if( a.h != b.h )
		return 1;
	if( a.scale != b.scale )
		return 1;
	return 0;
}

int do_draw_image(DiaDrawRef * ref,DrawShareData * ds)
{
	ref->draw->ReDraw(ds);
	return 0;
}

int image_on_dominant(DiaDrawObjContainer * image,E15_QIF_Product * p)
{
	if( !image->draw)
		return 0;
	image->draw->OnDominantChange(p);
	return 0;
}
