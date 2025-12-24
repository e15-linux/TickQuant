#include <string.h>
#include <gtk/gtk.h>

#include "E15_queue.h"
#include "E15_string_array.h"
#include "E15_value.h"
#include "E15_map.h"
#include "E15_debug.h"

#include "callback_obj.h"
#include "modules.h"

void DiagramMaxMin(DiaCallbackGroup *cbdata);

//----------------下面函数用于响应K线绘制的图

extern GtkWidget * g_contract_win;

gboolean leave_event_grp(GtkWidget *widget, GdkEventCrossing *event, DiaCallbackGroup * cbdata)
{
	if( event->mode != GDK_CROSSING_NORMAL)
		return false;


	cbdata->widget->mouse.in = 0;
	if( !cbdata->ins )
		return true;
	gtk_widget_queue_draw( (GtkWidget *)cbdata->widget->draw);
	gtk_widget_grab_focus(widget);
	return TRUE;
}

gboolean enter_event_grp(GtkWidget *widget, GdkEventCrossing *event, DiaCallbackGroup * cbdata)
{
	gtk_widget_grab_focus(widget);
	if( event->mode != GDK_CROSSING_NORMAL)
		return false;

	cbdata->widget->mouse.in = 1;
	cbdata->widget->mouse.x = event->x;
	cbdata->widget->mouse.y = event->y;
	if( !cbdata->ins )
		return true;
	gtk_widget_queue_draw( (GtkWidget *)cbdata->widget->draw);


	return TRUE;
}

int is_key_search_ins(GdkEventKey *event)
{
	if( event->keyval < GDK_KEY_0 )
		return 0;
	if( event->keyval <= GDK_KEY_9 )
		return 1;
	if( event->keyval < GDK_KEY_A )
		return 0;
	if( event->keyval <= GDK_KEY_Z )
		return 1;
	if( event->keyval < GDK_KEY_a )
		return 0;
	if( event->keyval <= GDK_KEY_z )
		return 1;
	return 0;
}

gboolean key_value_grp(GtkWidget *widget, GdkEventKey *event, DiaCallbackGroup * cbdata)
{
	// if( is_key_search_ins(event))
	// {
	// 	do
	// 	{
	// 		if( !cbdata->owner )
	// 			break;
	// 		if( cbdata->owner->search_widget)
	// 			break;
	// 		cbdata->owner->search_widget = 1;
	// 		g_search_grp = cbdata;
	// 		gtk_widget_show_all(g_contract_win);
	// 	}while(0);
		
	// 	gtk_window_propagate_key_event((GtkWindow*)g_contract_win,event);
	// 	contract_refilter ();
	// 	return false;
	// }

	int ctrl = 0;
	if( event->state & GDK_CONTROL_MASK )
		ctrl = 1;
	DiaWndCallbackData * cb = 0;
	switch (event->keyval)
	{
	case GDK_KEY_Home:
		g_modules.draw->Home(&cbdata->main_view->draw_id);
		cb = (DiaWndCallbackData *)cbdata->sub_view->Head(0);
		break;
	case GDK_KEY_End:
		g_modules.draw->End(&cbdata->main_view->draw_id);
		cb = (DiaWndCallbackData *)cbdata->sub_view->Head(0);
		break;
	case GDK_KEY_Page_Up:
		g_modules.draw->PageUp(&cbdata->main_view->draw_id,0);
		cb = (DiaWndCallbackData *)cbdata->sub_view->Head(0);
		break;
	case GDK_KEY_Page_Down:
		g_modules.draw->PageDown(&cbdata->main_view->draw_id,0);
		cb = (DiaWndCallbackData *)cbdata->sub_view->Head(0);
		break;
	case GDK_KEY_Up:
		g_modules.draw->Zoom(&cbdata->main_view->draw_id,1);
		cb = (DiaWndCallbackData *)cbdata->sub_view->Head(0);
		break;
	case GDK_KEY_Down:
		g_modules.draw->Zoom(&cbdata->main_view->draw_id,-1);
		cb = (DiaWndCallbackData *)cbdata->sub_view->Head(0);
		break;
	case GDK_KEY_Left:
		g_modules.draw->Left(&cbdata->main_view->draw_id,ctrl);
		cb = (DiaWndCallbackData *)cbdata->sub_view->Head(0);
		break;
	case GDK_KEY_Right:
		g_modules.draw->Right(&cbdata->main_view->draw_id,ctrl);
		cb = (DiaWndCallbackData *)cbdata->sub_view->Head(0);
		break;
	default:
		break;
	}
	while( cb )
	{
		g_modules.draw->Refresh(&cb->draw_id);
		cb = (DiaWndCallbackData *)cb->Next();
	}
	return TRUE;
}

DiaWndCallbackData * get_cb_by_y(DiaCallbackGroup * grp,int y)
{
	if( grp->widget->mouse.y < grp->main_view->height )
	{
		return grp->main_view;
	}

	DiaWndCallbackData * cb = (DiaWndCallbackData *)grp->sub_view->Head(0);

	while( cb )
	{
		if( grp->widget->mouse.y < (cb->h_pos + cb->height ) )
			return cb;

		cb = (DiaWndCallbackData *)cb->Next();
	}
	return cb;
}

gboolean motion_notify_event_grp(GtkWidget *widget, GdkEventMotion *event, DiaCallbackGroup * cbdata) // 鼠标移动事件
{
	cbdata->widget->mouse.in = 1;

	cbdata->widget->mouse.x = event->x;
	cbdata->widget->mouse.y = event->y;

	if( !cbdata->ins )
		return true;
	//还需要传给下层,以获取鼠标焦点
	DiaWndCallbackData * cb = get_cb_by_y(cbdata,cbdata->widget->mouse.y);
	if( !cb )
		return true;

	cbdata->mouse_view = &cb->draw_id;
	cbdata->widget->mouse.seq++;
	g_modules.draw->MouseMove(&cb->draw_id,cbdata->widget->mouse.seq,cbdata->widget->mouse.x,cbdata->widget->mouse.y  - cb->h_pos);

	//gtk_widget_queue_draw( (GtkWidget *)cbdata->widget->draw);
	return true;
}


void scroll_event_grp(GtkWidget *widget, GdkEventScroll *event, DiaCallbackGroup * cbdata)
{
	if( !cbdata->mouse_view )
		return ;

	if( event->state & GDK_CONTROL_MASK )
	{
	    if(event->direction == GDK_SCROLL_UP)    // 滑轮上滑
		{
    		g_modules.draw->FontAdjust(cbdata->mouse_view, 1);
	    	return ;
		}
	    if(event->direction == GDK_SCROLL_DOWN)  // 滑轮下滑
		{
    		g_modules.draw->FontAdjust(cbdata->mouse_view, -1);
	    	return ;
		}
	    return ;
	}

	//普通
    if(event->direction == GDK_SCROLL_UP)    // 滑轮上滑
	{
   		g_modules.draw->Up(cbdata->mouse_view);
    	return ;
	}
    if(event->direction == GDK_SCROLL_DOWN)  // 滑轮下滑
	{
   		g_modules.draw->Down(cbdata->mouse_view);
    	return ;
	}
}


void on_dia_change_dt(GtkMenuItem *menuitem,gpointer     user_data)
{
	DiaWndCallbackData * cb = (DiaWndCallbackData*)g_object_get_data(G_OBJECT(menuitem),"diacb");
	DiaType * dt = (DiaType *)user_data;
	g_modules.draw->SetImageType(&cb->draw_id,Dia_Type_Attach );
	g_modules.draw->AddDia(&cb->draw_id,dt,1);
	E15_Debug::Printf(0,"SetImageType %s:%s:%ld\n",dt->class_name,dt->name,dt->param);
}

void on_dia_change_data(GtkMenuItem *menuitem,gpointer     user_data)
{
	DiaWndCallbackData * cb = (DiaWndCallbackData*)g_object_get_data(G_OBJECT(menuitem),"diacb");
	DiaType * dt = (DiaType *)user_data;
	g_modules.draw->SetData(&cb->dia->data_id,dt );

	E15_Debug::Printf(0,"SetDataType %s:%s:%ld\n",dt->class_name,dt->name,dt->param);
}

struct CreateDiaPopupMenuParams
{
	DiaWndCallbackData * cb;
	GtkWidget *menu;
	int type;
};

int popup_menu_dia(DiaType * dt,DiaType *parent,CreateDiaPopupMenuParams * p)
{
	//主图的
	if( dt->draw_type != DiaDrawType_Data )
		return 0;

	GtkWidget  *dia;
	E15_String txt;
	txt.Sprintf("%ld%s",dt->param,dt->name);
	dia = gtk_menu_item_new_with_label( txt.c_str() );
	g_object_set_data_full(G_OBJECT(dia), "diacb", p->cb, 0);
	gtk_menu_shell_append(GTK_MENU_SHELL(p->menu), dia);

	g_signal_connect(GTK_MENU_ITEM(dia),"activate",G_CALLBACK(on_dia_change_data),dt);

	return 0;
}

void on_dia_change (GtkMenuItem *menuitem,gpointer     user_data)
{
	DiaWndCallbackData * cb = (DiaWndCallbackData*)g_object_get_data(G_OBJECT(menuitem),"diacb");
	g_modules.draw->RemoveDia(&cb->draw_id);

	switch( ((char *)user_data)[0] )
	{
	case '1':
		E15_Debug::Printf(0,"SetImageType Dia_Type_Volume\n");
		g_modules.draw->SetImageType(&cb->draw_id,Dia_Type_Volume );
		break;
	case '2':
		E15_Debug::Printf(0,"SetImageType Dia_Type_MACD\n");
		g_modules.draw->SetImageType(&cb->draw_id,Dia_Type_MACD);
		break;
	default :
		break;
	}
}

void do_menu_on_main(DiaCallbackGroup * grp,DiaWndCallbackData * cb,GdkEvent *event)
{
	GtkWidget *menu;

	menu = gtk_menu_new();

	CreateDiaPopupMenuParams cp;
	cp.menu = menu;
	cp.cb = cb;
	g_modules.dia_conf.EachData((int (*)(DiaType *,DiaType *,void *))popup_menu_dia, &cp,0);

	gtk_widget_show_all(GTK_WIDGET(menu));
	gtk_menu_popup_at_pointer(GTK_MENU(menu), event);
}

int popup_menu_attach(DiaType * dt,DiaType *parent,CreateDiaPopupMenuParams * p)
{
	if( dt->draw_type < DiaDrawType_Attach1 )
		return 0;

	GtkWidget  *dia;
	dia = gtk_menu_item_new_with_label(dt->name);
	g_object_set_data_full(G_OBJECT(dia), "diacb", p->cb, 0);
	gtk_menu_shell_append(GTK_MENU_SHELL(p->menu), dia);

	g_signal_connect(GTK_MENU_ITEM(dia),"activate",G_CALLBACK(on_dia_change_dt),dt);

	return 0;
}

void do_menu_on_attach(DiaCallbackGroup * grp,DiaWndCallbackData * cb,GdkEvent *event)
{
	GtkWidget *menu;
	GtkWidget  *dia;
	menu = gtk_menu_new();
	dia = gtk_menu_item_new_with_label("成交量");
	gtk_menu_shell_append(GTK_MENU_SHELL(menu), dia);
	g_object_set_data_full(G_OBJECT(dia), "diacb", cb, 0);
	g_signal_connect(GTK_MENU_ITEM(dia),"activate",G_CALLBACK(on_dia_change),(void *)"1");

	dia = gtk_menu_item_new_with_label("MACD");
	gtk_menu_shell_append(GTK_MENU_SHELL(menu), dia);
	g_object_set_data_full(G_OBJECT(dia), "diacb", cb, 0);
	g_signal_connect(GTK_MENU_ITEM(dia),"activate",G_CALLBACK(on_dia_change),(void *)"2");

	if( grp->dt )
	{
		CreateDiaPopupMenuParams cp;
		cp.menu = menu;
		cp.cb = cb;
		g_modules.dia_conf.Each(grp->dt->type_index , (int (*)(DiaType *,DiaType *,void *))popup_menu_attach, &cp);
	}
	gtk_widget_show_all(GTK_WIDGET(menu));
	gtk_menu_popup_at_pointer(GTK_MENU(menu), event);
}

void on_focus_change(DiaCallbackGroup * grp)
{
	if( grp->owner->focus_index == grp->index )
		return ;
	int focus = grp->owner->focus_index;
	grp->owner->focus_index = grp->index ;
	
	gtk_widget_queue_draw( (GtkWidget *)grp->owner->GrpInfo[focus].grp.widget->draw);
	gtk_widget_queue_draw( (GtkWidget *)grp->widget->draw);

	g_modules.draw->SetData(&grp->owner->info_cbdata->draw_id,&grp->data_id);
}

gboolean on_mouse_press_grp(GtkWidget *widget, GdkEvent *event, DiaCallbackGroup * grp)
{
	GdkEventButton * button = (GdkEventButton*) event;
	if (button->button == 3)
	{//右键菜单
		DiaWndCallbackData * cb = get_cb_by_y(grp,grp->widget->mouse.y);
		if( !cb )
			return true;

		//右键菜单
		if( cb->dia_index < 2 )
		{
			//主图
			do_menu_on_main(grp,cb,event);
			return true;
		}
		do_menu_on_attach( grp,cb,event);
		return true;
	}

	if (button->button != 1)
		return true;

	if (button->type == GDK_BUTTON_PRESS)
	{
		on_focus_change(grp);
		return true;
	}

	if (button->type != GDK_2BUTTON_PRESS)
		return true;

	grp->zoom_in_out = 1 - grp->zoom_in_out;
	DiagramMaxMin(grp);
	//双击事件，进行切换
	return TRUE;
}

void do_ins_change(DiaCallbackGroup * cbdata,const char * id)
{
	if( !id )
	{
		g_modules.draw->SetIns(&cbdata->data_id,"");
		return ;
	}
	E15_QIF_Instrument * old = cbdata->ins;
	cbdata->ins = g_modules.cache->PeekInstrument(id);
	if( !cbdata->ins )
		return ;

	g_modules.draw->SetIns(&cbdata->data_id,id);
	if( cbdata->dt )
	{
		g_modules.draw->SetData(&cbdata->data_id,cbdata->dt);
	}
}

void on_instrument_change(GtkWidget *widget, GdkDragContext *context, gint x, gint y, GtkSelectionData *data, guint info, guint time, DiaCallbackGroup * cbdata)
{
	const char * id = (const char *) gtk_selection_data_get_text(data);
	do_ins_change(cbdata,id);
}

void InitDiaSignal(GtkWidget * frm,DiaCallbackGroup * grp)
{
	gtk_widget_add_events(frm, GDK_BUTTON_PRESS_MASK | GDK_SCROLL_MASK | GDK_BUTTON_MOTION_MASK | GDK_POINTER_MOTION_MASK | GDK_LEAVE_NOTIFY_MASK | GDK_ENTER_NOTIFY_MASK);

	g_signal_connect(G_OBJECT(frm), "leave_notify_event", G_CALLBACK(leave_event_grp), grp);
	g_signal_connect(G_OBJECT(frm), "enter_notify_event", G_CALLBACK(enter_event_grp), grp);

	g_signal_connect(G_OBJECT(frm), "key-press-event", G_CALLBACK(key_value_grp), grp);
	g_signal_connect(G_OBJECT(frm), "button-press-event", G_CALLBACK(on_mouse_press_grp), grp);
	g_signal_connect(G_OBJECT(frm), "motion_notify_event", G_CALLBACK(motion_notify_event_grp), grp);
	g_signal_connect(G_OBJECT(frm), "scroll_event",G_CALLBACK(scroll_event_grp), grp);

	gtk_widget_set_can_focus(frm, TRUE);

	gtk_drag_dest_set(frm, GTK_DEST_DEFAULT_ALL,0,0, GDK_ACTION_COPY); //GDK_ACTION_COPY
	g_signal_connect(frm, "drag-data-received", (GCallback) on_instrument_change, grp );
	gtk_drag_dest_add_text_targets((GtkWidget*)frm);

	//gtk_widget_set_can_focus(G_OBJECT(frm), TRUE);
}
