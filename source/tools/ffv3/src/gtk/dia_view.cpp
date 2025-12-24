#include <gtk/gtk.h>

#include <string.h>

#include "E15_queue.h"
#include "E15_value.h"
#include "E15_debug.h"

#include "modules.h"
#include "callback_obj.h"
#include "gtk_draw.h"

int do_add_tags(DiaType * dt,DiaType * parent,void * p)
{
	if( dt->draw_type != DiaDrawType_Tag)
		return 0;

	E15_Debug::Printf(0,"do_add_tags %s:%s:%ld\n",dt->class_name,dt->name,dt->param);
	g_modules.draw->AddDia(&((DiaCallbackGroup*)p)->data_id,dt);
	return 0;
}

void Create_DiaView_Item(DiaCallbackGroup * dia,int sub_index)
{
	DiaWndCallbackData * cbdata = new DiaWndCallbackData;
	cbdata->dia = dia;
	cbdata->widget = dia->widget;
	//cbdata->drawing->ReSize(1,1, 1);
	cbdata->dia_index = sub_index;

	long draw_type = 0;
	switch( sub_index )
	{
	case 1:
		dia->main_view = cbdata;
		draw_type = Dia_Type_Dia;
		g_modules.draw->CreateDia(cbdata,&cbdata->draw_id, cbdata->drawing, &dia->data_id,draw_type);

		break;
	case 2:
		draw_type = Dia_Type_Volume;
		g_modules.draw->CreateDia(cbdata,&cbdata->draw_id, cbdata->drawing, &dia->data_id,draw_type);
		break;
	case 3:
		draw_type = Dia_Type_MACD;
		g_modules.draw->CreateDia(cbdata,&cbdata->draw_id, cbdata->drawing, &dia->data_id,draw_type);
		break;
	}
	if( sub_index > 1 )
	{
		dia->sub_view->PutTail(cbdata);
	}
}


void InitDiaSignal(GtkWidget * frm,DiaCallbackGroup * grp);

gboolean draw_callback_dia(GtkWidget *widget, cairo_t *cr, DiaCallbackGroup * cbdata);

GtkWidget * CreateDiaView( DiaCallbackGroup * grp) 
{
	GtkWidget * frm = gtk_frame_new(0);
	grp->dt = g_modules.dia_conf.Peek(1, 0);
	grp->widget->frame = frm;
	grp->widget->event_box = gtk_event_box_new();
	grp->widget->draw = gtk_drawing_area_new();
	g_modules.draw->CreateData(grp,&grp->data_id, 0, 0,grp->dt);

	Create_DiaView_Item(grp,1);
	Create_DiaView_Item(grp,2);
	Create_DiaView_Item(grp,3);

	gtk_container_add((GtkContainer *) grp->widget->event_box, (GtkWidget *)grp->widget->draw);

	InitDiaSignal((GtkWidget*)grp->widget->event_box , grp);

	gtk_container_add((GtkContainer *) frm, (GtkWidget *)grp->widget->event_box);

	g_signal_connect(G_OBJECT(grp->widget->draw), "draw", G_CALLBACK(draw_callback_dia), grp);

	return frm;
}

gboolean draw_callback_dia(GtkWidget *widget, cairo_t *cr, DiaCallbackGroup * cbdata)
{
	int w = gtk_widget_get_allocated_width(widget);
	int h = gtk_widget_get_allocated_height(widget);
	int scale = gdk_window_get_scale_factor(gtk_widget_get_window(widget));
	scale = 1;
	int resize_flag = 1;
	do
	{
		if( w != cbdata->widget->view.width )
			break;
		if( h != cbdata->widget->view.height )
			break;
		if( scale != cbdata->widget->view.scale )
			break;
		resize_flag = 0;
	}while(0);

	if( resize_flag )
	{
		cbdata->widget->view.height = h;
		cbdata->widget->view.width = w;
		cbdata->widget->view.scale = scale;
		cbdata->widget->image->ReSize(w, h, scale);
		int h_main ;
		int h_sub ;
		int sub_cnt = cbdata->sub_view->Count();
		if( sub_cnt < 1 )
		{
			h_main = h;
			cbdata->main_view->height = h_main;
			g_modules.draw->SetSize(&cbdata->main_view->draw_id, w, h_main, (int)scale);
		}
		else
		{
			h_main = (h*2) / 3; //66%高度
			if( cbdata->zoom_in_out )
			{//放大状态；
				h_sub = (h - h_main) / cbdata->sub_view->Count();
			}
			else
			{
				h_sub = (h - h_main);
			}
			cbdata->main_view->height = h_main;
			g_modules.draw->SetSize(&cbdata->main_view->draw_id, w, h_main, (int)scale);

			int h_pos = h_main;
			DiaWndCallbackData * cb = (DiaWndCallbackData*)cbdata->sub_view->Head(0);
			cb->height = h_sub;
			cb->h_pos = h_pos;
			h_pos += h_sub;
			g_modules.draw->SetSize(&cb->draw_id, w, h_sub, (int)scale);
			cb = (DiaWndCallbackData*)cb->Next();

			while( cb )
			{
				cb->height = h_sub;
				cb->h_pos = h_pos;
				h_pos += h_sub;
				if( !cbdata->zoom_in_out )
				{
					g_modules.draw->ShowHide(&cb->draw_id,0);//隐藏
				}
				else
				{
					g_modules.draw->ShowHide(&cb->draw_id,1);//显示
				}
				g_modules.draw->SetSize(&cb->draw_id, w, h_sub, (int)scale);

				cb = (DiaWndCallbackData*)cb->Next();
			}
		}
	}
    cairo_set_source_surface(cr, cbdata->widget->image->surface, 0, 0);
    cairo_paint(cr);

	do
    {
		if( cbdata->zoom_in_out )
			break;
		if( !cbdata->owner )
			break;
		if( cbdata->index != cbdata->owner->focus_index)
			break;
    	//当前选中的
		cairo_set_source_rgba(cr, 0.2, 0.8, 0.2, 1);
		cairo_rectangle(cr, 0, 0, w, h);
		cairo_stroke(cr);
	}while(0);

    if( !cbdata->ins )
    	return true;

    //绘制分割线
   do
    {
		cairo_set_line_width(cr, 2);
		double dashed1[] = { 5.0, 5.0 };
		cairo_set_dash(cr, dashed1, 5, 2);

		cairo_set_source_rgba(cr, 1, 0.3, 0.3, 1);

		int h_pos = cbdata->main_view->height;
		cairo_move_to(cr, 0, h_pos);
		cairo_line_to(cr, w, h_pos);
		cairo_stroke(cr);
		if( !cbdata->zoom_in_out )
		{
			cairo_set_dash(cr, dashed1, 0, 0);
			break; //缩小状态
		}

		DiaWndCallbackData * cb = (DiaWndCallbackData*)cbdata->sub_view->Head(0);

		while( cb )
		{
			h_pos += cb->height;
			cb = (DiaWndCallbackData*)cb->Next();
			if( !cb )
				break;
			cairo_move_to(cr, 0, h_pos);
			cairo_line_to(cr, w, h_pos);
			cairo_stroke(cr);
		}
		cairo_set_dash(cr, dashed1, 0, 0);
    }while(0);

	if( !cbdata->widget->mouse.in )
    {
    	return true;
    }

	DrawEngineBgColor * color = cbdata->widget->image->engine->BgColor();
	//鼠标线
	cairo_set_source_rgba(cr, 1-color->r,1-color->g,1-color->b,color->a);
	cairo_set_line_width(cr, 0.8);

	cairo_new_path(cr);
	cairo_move_to(cr, cbdata->widget->mouse.focus_x, 0);
	cairo_line_to(cr, cbdata->widget->mouse.focus_x, h);
	cairo_stroke(cr);

	cairo_move_to(cr, 0, cbdata->widget->mouse.focus_y);
	cairo_line_to(cr, w, cbdata->widget->mouse.focus_y);
	cairo_stroke(cr);

	cairo_move_to(cr, cbdata->widget->mouse.focus_x, cbdata->widget->mouse.focus_y);
	cairo_show_text(cr,cbdata->widget->mouse.info->c_str());

	return true;
}