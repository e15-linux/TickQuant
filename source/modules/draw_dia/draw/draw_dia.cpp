#include <string.h>
#include "E15_debug.h"

#include "draw_dia.h"
#include "draw_obj.h"
#include "dia_data.h"
#include "data_mgr.h"

#include "depth_header.h"

#define MAX_ZOOM 10

DiaImageHelper::DiaImageHelper()
{
	id = &m_id;
	draw_flags = 0;
	mouse.x = -1;
	mouse.y = -1;
	mouse.seq = 0;
	mouse.is_in = 0;
	mouse.update = 0;
	mouse.focus_item = -1;
	mouse.focus_x = -1;
	data = 0;

	dia_list = &dia_list_obj;
	memset(&control,0,sizeof(control));
	control.history = new E15_Queue(0,0);
	m_header = 0;
}

DiaImageHelper::~DiaImageHelper()
{
	delete m_header;
	delete control.history;
}

int DiaImageHelper::GetType()
{
	return 2;//具体的图
}

int DiaImageHelper::CheckDraw(DrawShareData * ds)
{
	if( view->hide )
		return 0;//当前隐藏
	if( !data )
		return 0; //未关联数据
	if( !data->CheckDraw(ds))
		return 0;//数据不可用
	return 1;
}

void DiaImageHelper::Init(DrawShareData * ds)
{
	//image->engine->SetFont(ds->font_face);
}

void   DiaImageHelper::Reset()
{
	draw_flags = 0;

	mouse.x = -1;
	mouse.y = -1;
	mouse.is_in = 0;
	data = 0;
	mouse.focus_item = -1;
	mouse.focus_x = -1;
	mouse.update = 0;
	image = 0;
	delete m_header;
	m_header = 0;
	dia_list = &dia_list_obj;
	dia_list->RemoveAll();
	control.history->RemoveAll();
}

void DiaImageHelper::OnHistoryDia(E15_QIF_Instrument * ins,DiaItem * data,int bLast,void * loader)
{
	//数据显示，一部分是历史数据，一部分是实时数据，实时数据在合约的data中保存，最多保留256条数据，其余在历史数据中，保留屏幕能显示的总和,
	//这部分数据需要时加载，多余的删除，避免内存占用过大
}

int DiaImageHelper::ReSize(DrawShareData * ds,int w,int h,int scale)
{
	if( !view->info.is_change(w, h, scale) )
		return 0;
	view->info.w = w;
	view->info.h = h;
	view->info.scale = scale;

	view->force = 1;

	control.ddc->max_items = ((view->info.width << control.ddc->zoom_out) - 2) / ((ds->item_width+ds->item_space) << control.ddc->zoom_in);
	return 1;
}


struct image_draw_tag_param
{
	DrawShareData * ds;
	DiaImageHelper * image;
};

int do_image_draw_tag(unsigned long key1,unsigned long key2,unsigned long key3,void * tag,void * p)
{
	((image_draw_tag_param*)p)->image->draw_tag(((image_draw_tag_param*)p)->ds, (DiaType *)tag);
	return 0;
}

void DiaImageHelper::draw_tag(DrawShareData * ds,DiaType * tag)
{
	do_draw_tag(&control,ds,tag);
}

void DiaImageHelper::real_draw(DrawShareData * ds,int redraw)
{
	if( !redraw )
		return ;
	control.image = image;

	if( control.draw_type & Dia_Type_Focus )
	{
		if( !m_header )
		{
			m_header = new E15_Tree;
			InitDiaHeadFunc(m_header);
		}
		do_draw_focus(&control,ds,m_header);
		return ;
	}

	if( control.draw_type & Dia_Type_Dia )
	{
		control.title_h = ds->font.id.Size + 2;
		do_draw_dia(&control,ds );
		image_draw_tag_param p;
		p.ds = ds;
		p.image = this;
		data->tag_list.each(do_image_draw_tag, &p);
		return;
	}
	else
	{
		if( control.draw_type & Dia_Type_Focus)
			image->engine->ClearBackground(ds->info.bg.red, ds->info.bg.green, ds->info.bg.blue, ds->info.bg.alpha);
		else
			image->engine->ClearBackground(ds->dia.bg.red, ds->dia.bg.green, ds->dia.bg.blue, ds->dia.bg.alpha);
		control.title_h = ds->font.tip.Size + 2;
	}

	if( control.draw_type & Dia_Type_Volume )
	{
		do_draw_volume(&control,ds );
	}
	if( control.draw_type & Dia_Type_MACD )
	{
		do_draw_macd(&control,ds );
	}
	if( control.draw_type & (Dia_Type_Dia|Dia_Type_Attach) )
	{
		image_draw_tag_param p;
		p.ds = ds;
		p.image = this;
		dia_list->each(do_image_draw_tag, &p);
	}
}

void DiaImageHelper::ReDraw(DrawShareData * ds)
{
	int draw_ret = doReDraw(ds);
	do
	{
		if( draw_ret )
			break;
		if( mouse.focus_item != control.ddc->focus )
		{//焦点变化，需要重绘制标题区
			mouse.focus_item = control.ddc->focus;
			break;
		}
		return ;
	}while(0);

	view->mouse = 0;

	image->DrawBegin();

	if( draw_ret == 1 )
	{//仅仅需要清理背景
		if( control.draw_type & Dia_Type_Focus)
			image->engine->ClearBackground(ds->info.bg.red, ds->info.bg.green, ds->info.bg.blue, ds->info.bg.alpha);
		else
			image->engine->ClearBackground(ds->dia.bg.red, ds->dia.bg.green, ds->dia.bg.blue, ds->dia.bg.alpha);
	}
	else
		do_draw_clear_bg(image->engine,ds,0,0,image->buffer->info.w,control.title_h,&ds->dia.bg);

	do
	{
		//绘制标题区
		//绘制标题,最后绘制标题区，避免主图区越界
		if( !data)
			break;
		if( !data->bind.ins )
			break;
		int x1 = 0;
		int x2 = 0;
		if( control.draw_type & Dia_Type_Dia )
		{
			do_draw_set_font(ds,image->engine,ds->font.id.Size);
		}
		else
			do_draw_set_font(ds,image->engine,ds->font.tip.Size);

		do_draw_title(control.draw_type,control.dt_attach,&control,ds,x1,x2);
	}while(0);

	image->DrawFinish();
	if( !data )
		return ;
	ds->callback->OnDrawOk(cbdata,id, image,&data->bind);

}

int  DiaImageHelper::doReDraw(DrawShareData * ds)
{
	int ret = 0;
	if( !image )
		return 0;
	int clear_bg = 0;
	control.image = image;
	if( image->buffer->info != view->info )
	{
		draw_resize = 1;
		control.ddc->max_items = ((view->info.width << control.ddc->zoom_out) - 2) / ((ds->item_width+ds->item_space) << control.ddc->zoom_in);
		image->ReSize(view->info.w, view->info.h, view->info.scale);
		if( control.draw_type & Dia_Type_Focus)
			image->engine->ClearBackground(ds->info.bg.red, ds->info.bg.green, ds->info.bg.blue, ds->info.bg.alpha);
		else
			image->engine->ClearBackground(ds->dia.bg.red, ds->dia.bg.green, ds->dia.bg.blue, ds->dia.bg.alpha);
	}
	if( draw_resize || view->force || !image->engine->ClearIndex() )
	{
		clear_bg = 1;
		ret = 1;
	}

	view->force = 0;
	if( !control.draw_type )
		return ret;//可能只是作为附属图像
	if( view->hide ) //当前不显示
		return ret;

	if( !data )
		return ret;
	if( !data->data )
		return ret;

	if( !data->view->visible )
		return ret;
	if( !data->bind.ins )
		return ret;

	if( control.draw_type & Dia_Type_Attach )
	{
		if( dia_list->Count() < 1 )
			return ret;
	}

	int redraw = 0;
	do
	{
		if( control.draw_type & Dia_Type_Focus )
		{
			if( mouse.focus_item != control.ddc->focus )
			{
				mouse.focus_item = control.ddc->focus;
				redraw = 1;
				break;
			}
		}
		if( draw_resize || clear_bg)
		{
			redraw = 1;
			break;
		}

		if( view->update_dia )
		{
			redraw = 1;
			break;
		}
		//没有任何改变，不需要绘制
		return ret;
	}while(0);

/*	if( control.draw_type & Dia_Type_Dia )
	{
		E15_Debug::Printf(0,"DiaImageHelper::doReDraw %s clear_bg=%d,view->update_dia=%d,data->view=%p\n",
				data->bind.ins->nick_id,clear_bg,view->update_dia,data->view);
	}*/


	draw_resize = 0;
	view->update_dia = 0;

	//真正绘制
	//E15_Debug::Printf(0,"real_draw type = %x\n",control.draw_type);
	real_draw(ds,redraw);

	mouse.update = 0;
	return 2;
}

int DiaImageHelper::Zoom(DrawShareData * ds,int zoom)
{
	if( zoom == 0 )
	{//恢复原始
		if( control.ddc->zoom_out == 0 && control.ddc->zoom_in == 0)
			return 0;
		control.ddc->zoom_out = 0;
		control.ddc->zoom_in = 0;
	}
	else if( zoom > 0)
	{//放大
		if (control.ddc->zoom_out > 0)
			control.ddc->zoom_out--;
		else
		{
			if( control.ddc->zoom_in >= MAX_ZOOM)
				return 0;
			control.ddc->zoom_in++;
			if (control.ddc->zoom_in > MAX_ZOOM)
				control.ddc->zoom_in = MAX_ZOOM;
		}
	}
	else
	{//缩小
		if (control.ddc->zoom_in > 0)
			control.ddc->zoom_in--;
		else
		{
			if( control.ddc->zoom_out >= MAX_ZOOM)
				return 0;
			control.ddc->zoom_out++;
			if (control.ddc->zoom_out > MAX_ZOOM)
				control.ddc->zoom_out = MAX_ZOOM;
		}
	}


	if( !control.data)
		return 0;
	int cnt = control.data->Count();

	control.ddc->max_items = ((view->info.width << control.ddc->zoom_out) - 2) / ((ds->item_width+ds->item_space) << control.ddc->zoom_in);
	if (control.ddc->focus < control.ddc->max_items)
	{
		ds->callback->LoadHistory(cbdata,&m_id,control.bind->ins,control.bind->dt,control.ddc->max_items - control.ddc->focus,0 );
	}

	//保持 focus / mouse.focus_x不动
	//((ds->item_width << control.ddc->zoom_in) >> 1)
	long offset = control.ddc->focus - ( ( (mouse.focus_x << control.ddc->zoom_out) - 0 ) / ( (ds->item_width+ds->item_space) << control.ddc->zoom_in));
	if( offset > control.ddc->focus)
		offset = control.ddc->focus;
	if( offset < 0 )
		offset = 0;
	do
	{
		if( (control.ddc->focus + control.ddc->offset) >= control.ddc->max_items)
		{
			control.ddc->offset = offset;
			break;
		}
		if( offset >= control.ddc->offset)
			break;

		control.ddc->offset = offset;
	}while(0);

	if( (control.ddc->max_items + control.ddc->offset ) >= cnt )
	{
		control.ddc->auto_scroller = 1;
	}
	else
		control.ddc->auto_scroller = 0;


	int focus_x_new = (control.ddc->focus - control.ddc->offset) * (((ds->item_width+ds->item_space) << control.ddc->zoom_in));
	focus_x_new += ((ds->item_width) << control.ddc->zoom_in) >> 1;
	focus_x_new >>= control.ddc->zoom_out;

	ds->callback->OnMouseInfo(cbdata,&control.ddc->text->mouse_price,&control.ddc->text->info,focus_x_new,mouse.y);
	view->force = 1;

	return 1;
}

long long calc_pos_value(int y,long long vmax,long long vmin,int height,int reserve,int margin,long long price_tick);

int DiaImageHelper::MouseMoveDia(DrawShareData * ds,int x,int y)
{
	//更新鼠标位置的价格
	long long price = calc_pos_value(y,control.value_max ,control.value_min,view->info.h,control.title_h,ds->font.tip.Size,data->bind.ins->info->product->price_tick);
	control.ddc->text->mouse_price.FormatPrice(price,data->bind.ins->info->product->magnification,data->bind.ins->info->product->rounded);

	return 1;
}

int DiaImageHelper::MouseMoveVol(DrawShareData * ds,int x,int y)
{
	long long vol = calc_pos_value(y,control.value_max ,control.value_min,view->info.h,control.title_h,ds->font.tip.Size,1);
	control.ddc->text->mouse_price.Sprintf("vol:%lld",vol);

	return 1;
}

long long calc_pos_value_middle(int y,long long vmax,long long vmin,int height,int reserve,int margin);
long long calc_pos_value(int y,long long vmax,long long vmin,int height,int reserve,int margin,long long price_tick);

int DiaImageHelper::MouseMoveMACD(DrawShareData * ds,int x,int y)
{
	long long diff = calc_pos_value_middle(y,control.value_max ,0,view->info.h,control.title_h,0);
	long long bar = calc_pos_value_middle(y,control.value_min ,0,view->info.h,control.title_h,0);
	control.ddc->text->mouse_price.Sprintf("diff:%.3f,bar:%.3f",diff/10000.0,bar/10000.0);

	return 1;
}

int DiaImageHelper::MouseMoveAttach(DrawShareData * ds,int x,int y,DiaType * dt)
{
	if( !dt )
		return 0;
	long long value;
	if( dt->draw_type == DiaDrawType_Attach2 )
	{
		value =  calc_pos_value(y,dt->draw_max ,dt->draw_min,view->info.h,control.title_h,0,1);
	}
	else
	{
		value =  calc_pos_value(y,control.value_max ,control.value_min,view->info.h,control.title_h,0,1);
	}
	control.ddc->text->mouse_price.Sprintf("%s=%lld",dt->name,value);

	return 1;
}

int DiaImageHelper::MouseMove(DrawShareData * ds,int x,int y,unsigned long seq)
{
	do
	{
		if( mouse.y != y )
			break;
		if( mouse.x != x )
			break;
		//位置没有发生变化
		return 0;
	}while(0);
	int dy = y - mouse.y;
	int dx = x - mouse.x;
	mouse.x = x;
	mouse.y = y;

	if( !control.bind->ins )
		return 0;
	if( !control.bind->dt )
		return 0;
	if( !control.data )
		return 0;

	do
	{
		if( !dx )
			break;

		int cnt = control.data->Count();
		if (cnt == 0)
			break;

		int mouse_x = mouse.focus_x;
		mouse.is_in = 1;

		int offset = (mouse.x << control.ddc->zoom_out) / ( (ds->item_width+ ds->item_space) << control.ddc->zoom_in);
		if ((offset + control.ddc->offset) >= cnt)
			offset = cnt - control.ddc->offset - 1;
		long focus = control.ddc->focus;
		control.ddc->focus = offset + control.ddc->offset;

		mouse.focus_x = (control.ddc->focus - control.ddc->offset) * (((ds->item_width+ds->item_space) << control.ddc->zoom_in));
		mouse.focus_x += ( (ds->item_width) << control.ddc->zoom_in) >> 1;
		mouse.focus_x >>= control.ddc->zoom_out;

		dx = mouse.focus_x - mouse_x;
	}while(0);
	do
	{
		if( !dy )
			break;
		if( control.draw_type & Dia_Type_Dia )
		{
			MouseMoveDia(ds,x,y);
			break;
		}
		if( control.draw_type & Dia_Type_Volume )
		{
			MouseMoveVol(ds,x,y);
			break;
		}
		if( control.draw_type & Dia_Type_MACD )
		{
			MouseMoveMACD(ds,x,y);
			break;
		}
		if( control.draw_type & Dia_Type_Attach )
		{
			MouseMoveAttach(ds,x,y,control.dt_attach);
			break;
		}
	}while(0);


	do
	{
		if( dx )
			break;
		if( dy )
			break;
		return 0;
	}while(0);
	ds->callback->OnMouseInfo(cbdata,&control.ddc->text->mouse_price,&control.ddc->text->info,mouse.focus_x,y);

	//更新焦点显示
	return 1;
}

int DiaImageHelper::MouseClick(DrawShareData * ds,int x,int y,MousePressEvt_Button button,MousePressEvt_Type type)
{
	return 0;
}

int DiaImageHelper::PageUp(DrawShareData * ds,int page_size)
{
	if( !control.data )
		return 0;
	int cnt = control.data->Count();
	if( page_size <= 0 )
		page_size = control.ddc->max_items / 2;

	long off = control.ddc->offset;
	control.ddc->offset -= page_size;

	if (control.ddc->offset < 0)
	{
		ds->callback->LoadHistory(cbdata,&m_id,control.bind->ins,control.bind->dt, 512,0);
		control.ddc->offset = 0;
	}
	if( (control.ddc->focus + (control.ddc->offset - off) ) > 0 )
		control.ddc->focus += (control.ddc->offset - off);
	
	view->force = 1;
	if( !control.ddc->auto_scroller )
		return 1;

	if( (control.ddc->offset + control.ddc->max_items) < cnt )
		control.ddc->auto_scroller = 0;

	return 1;
}

int DiaImageHelper::PageDown(DrawShareData * ds,int page_size)
{
	if( !control.data )
		return 0;
	int cnt = control.data->Count();

	if( page_size <= 0 )
		page_size = control.ddc->max_items / 2;

	long off = control.ddc->offset;
	control.ddc->offset += page_size;

	if ((control.ddc->offset + (control.ddc->max_items >> 1)) > cnt)
	{
		control.ddc->offset = cnt - (control.ddc->max_items >> 1);
		if (control.ddc->offset < 0)
			control.ddc->offset = 0;
	}

	if( (control.ddc->focus + (control.ddc->offset - off) ) < cnt )
		control.ddc->focus += (control.ddc->offset - off);

	view->force = 1;

	if( control.ddc->auto_scroller )
		return 1;

	if( (control.ddc->offset + control.ddc->max_items) >= cnt )
		control.ddc->auto_scroller = 1;	

	return 1;
}

int DiaImageHelper::Left(DrawShareData * ds,int ctrl)
{
	if( !control.data )
		return 0;
	
	//control.ddc->offset
	if( ctrl == 1 )
	{
		//需要定位交易的位置
		if( control.ddc->focus  < 1 )
			return 0;

		long npos = 1;
		DiaItem * node = (DiaItem *)control.data->At(control.ddc->focus - npos,0);
		while( node )
		{
			if( node->trade && node->trade->Count() )
				break;
			npos++;
			node = (DiaItem *)node->Pre();
		}

		if( !node )
			return 0;

		view->force = 1;
		control.ddc->focus -= npos;
		if( control.ddc->focus < (control.ddc->offset +10)  )
		{
			control.ddc->offset = control.ddc->focus - 10 ;
			if( control.ddc->offset < 0 )
				control.ddc->offset = 0;

			int cnt = control.data->Count();
			if( (control.ddc->offset + control.ddc->max_items) < cnt )
				control.ddc->auto_scroller = 0;				
		}
		mouse.focus_x = (control.ddc->focus - control.ddc->offset) * (((ds->item_width+ds->item_space) << control.ddc->zoom_in));
		mouse.focus_x += ((ds->item_width) << control.ddc->zoom_in) >> 1;
		mouse.focus_x >>= control.ddc->zoom_out;
		ds->callback->OnMouseInfo(cbdata,&control.ddc->text->mouse_price,&control.ddc->text->info,mouse.focus_x,mouse.y);
		return 1;
	}
	do
	{
		/* code */
		if( control.ddc->focus > 0)
			break;
		if( control.ddc->offset > 0 )
			break;
		return 0;
	} while (0);

	control.ddc->focus--;
	if (control.ddc->focus < control.ddc->offset)
	{
		control.ddc->offset--;
		control.ddc->auto_scroller = 0;
		if (control.ddc->offset < 0)
		{
			ds->callback->LoadHistory(cbdata,&m_id,control.bind->ins,control.bind->dt, 256,0);
			control.ddc->offset = 0;
		}

		control.ddc->focus = control.ddc->offset;
		view->force = 1;
	}

	mouse.focus_x = (control.ddc->focus - control.ddc->offset) * (((ds->item_width+ds->item_space) << control.ddc->zoom_in));
	mouse.focus_x += ((ds->item_width) << control.ddc->zoom_in) >> 1;
	mouse.focus_x >>= control.ddc->zoom_out;

	ds->callback->OnMouseInfo(cbdata,&control.ddc->text->mouse_price,&control.ddc->text->info,mouse.focus_x,mouse.y);

	return 1;
}

int DiaImageHelper::Right(DrawShareData * ds,int ctrl)
{
	if( !control.data )
		return 0;

	int cnt = control.data->Count();
	if( (control.ddc->focus + 1) >= cnt )
		return 0;

	if( ctrl == 1 )
	{
		//需要定位交易的位置
		long npos = 1;
		DiaItem * node = (DiaItem *)control.data->At(control.ddc->focus+npos,0);
		while( node )
		{
			if( node->trade && node->trade->Count() )
				break;
			npos++;
			node = (DiaItem *)node->Next();
		}

		if( !node )
			return 0;

		view->force = 1;
		control.ddc->focus += npos;
		if( control.ddc->focus > (control.ddc->offset + control.ddc->max_items -5  ))
		{
			control.ddc->offset = control.ddc->focus - control.ddc->max_items + 5;
		}
		mouse.focus_x = (control.ddc->focus - control.ddc->offset) * (((ds->item_width+ds->item_space) << control.ddc->zoom_in));
		mouse.focus_x += ((ds->item_width) << control.ddc->zoom_in) >> 1;
		mouse.focus_x >>= control.ddc->zoom_out;
		ds->callback->OnMouseInfo(cbdata,&control.ddc->text->mouse_price,&control.ddc->text->info,mouse.focus_x,mouse.y);
		return 1;
	}

	do
	{
		control.ddc->focus++;
		if ((control.ddc->focus - control.ddc->offset) <= control.ddc->max_items)
			break;
		control.ddc->offset++;
		view->force = 1;
	}while(0);

	if ((control.ddc->focus - control.ddc->offset) > control.ddc->max_items)
	{
		if( (control.ddc->max_items + control.ddc->offset ) < cnt )
			control.ddc->offset++;
	}

	mouse.focus_x = (control.ddc->focus - control.ddc->offset) * (((ds->item_width+ds->item_space) << control.ddc->zoom_in));
	mouse.focus_x += ((ds->item_width) << control.ddc->zoom_in) >> 1;
	mouse.focus_x >>= control.ddc->zoom_out;
	ds->callback->OnMouseInfo(cbdata,&control.ddc->text->mouse_price,&control.ddc->text->info,mouse.focus_x,mouse.y);

	if( control.ddc->auto_scroller )
		return 1;

	if( (control.ddc->offset + control.ddc->max_items) >= cnt )
		control.ddc->auto_scroller = 1;	

	return 1;
}

int DiaImageHelper::Home(DrawShareData * ds)
{
	if( !control.data )
		return 0;
	if( 0 == control.ddc->offset )
		return 0;

	control.ddc->offset = 0;
	int cnt = control.data->Count();

	ds->callback->LoadHistory(cbdata,&m_id,control.bind->ins,control.bind->dt, 512,0);
	view->force = 1;
	if( !control.ddc->auto_scroller )
		return 1;

	if( (control.ddc->offset + control.ddc->max_items) < cnt )
		control.ddc->auto_scroller = 0;

	return 1;
}

int DiaImageHelper::End(DrawShareData * ds)
{
	if( !control.data )
		return 0;
	if( control.ddc->auto_scroller )
		return 0;

	int cnt = control.data->Count();
	control.ddc->offset = cnt - (control.ddc->max_items >> 1);
	if (control.ddc->offset < 0)
		control.ddc->offset = 0;

	view->force = 1;
 	control.ddc->auto_scroller = 1;
	return 1;
}