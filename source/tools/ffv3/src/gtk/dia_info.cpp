#include <gtk/gtk.h>

#include "modules.h"
#include "gtk_draw.h"
#include "callback_obj.h"

gboolean  draw_callback_info(GtkWidget *widget, cairo_t *cr, DiaWndCallbackData * cbdata)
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
		cbdata->widget->image->ReSize(w, h, scale);
		g_modules.draw->SetSize(&cbdata->draw_id, w, h, (int)scale);
	}
	cairo_set_source_surface(cr, cbdata->widget->image->surface, 0, 0);
	cairo_paint(cr);
	return true;
}

typedef struct DiaInfoData
{
    DiaWidgetInfo	info_widget;
    DiaWndCallbackData		* info_cbdata;
}DiaInfoData;

void Delete_DiaInfo(DiaInfoData * data )
{
    delete data->info_widget.image;
    delete data->info_widget.mouse.info;
	delete data->info_cbdata;
}

GtkWidget * Create_Diagram_InfoView()
{
    DiaInfoData * data = new DiaInfoData;
    memset(&data->info_widget,0,sizeof(DiaWidgetInfo));
	data->info_widget.mouse.info = new E15_String;
	data->info_widget.image = new E15_DrawImage;
	data->info_widget.view.scale = 1;

    data->info_cbdata = new DiaWndCallbackData;
    data->info_cbdata->widget = &data->info_widget;

	data->info_widget.draw = gtk_drawing_area_new();
	g_signal_connect(G_OBJECT(data->info_widget.draw), "draw", G_CALLBACK(draw_callback_info), data->info_cbdata);

    g_modules.draw->CreateDia(data->info_cbdata,&data->info_cbdata->draw_id, data->info_cbdata->drawing, 0,Dia_Type_Focus);

    g_object_set_data_full(G_OBJECT(data->info_widget.draw), "dia_info", data, (void (*)(void *))Delete_DiaInfo);
    return (GtkWidget *)data->info_widget.draw;
}

static gboolean on_delete_event2(GtkWidget *widget, GdkEvent *event, gpointer data)
{
	return TRUE;
}

GtkWidget * Create_Info_tips(GtkWidget * draw_view)
{
    GtkWidget *info_win = gtk_window_new(GTK_WINDOW_TOPLEVEL);
    gtk_window_set_decorated(GTK_WINDOW(info_win), TRUE);
	gtk_window_set_title(GTK_WINDOW(info_win), "行情详细信息");
    gtk_window_set_type_hint(GTK_WINDOW(info_win), GDK_WINDOW_TYPE_HINT_DIALOG);//GDK_WINDOW_TYPE_HINT_DIALOG);

	gtk_container_set_border_width(GTK_CONTAINER(info_win), 8);
	g_signal_connect(info_win, "delete-event", G_CALLBACK(on_delete_event2), NULL);

    // // 使工具栏窗口能够接收鼠标事件
    // gtk_widget_set_events(info_win, gtk_widget_get_events(info_win) | GDK_BUTTON_PRESS_MASK | GDK_BUTTON_RELEASE_MASK | GDK_POINTER_MOTION_MASK);

	gtk_container_add(GTK_CONTAINER(info_win), draw_view);
    // 显示所有窗口
    gtk_widget_show_all(info_win);
	gtk_window_present(GTK_WINDOW(info_win));

	return info_win;
}