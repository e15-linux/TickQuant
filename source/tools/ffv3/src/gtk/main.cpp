#include <getopt.h>
#include <unistd.h>

#include <string.h>
#include <stdlib.h>

#include <gtk/gtk.h>

#include "E15_thread.h"

#include "E15_debug.h"
#include "E15_queue.h"

#include "ui.h"

#include "data_triger.h"

#include "modules.h"

#include "callback_obj.h"
#include "gtk_draw.h"
#include "modules_msg.h"

void UnInitModules(GtkWidget *object, gpointer user_data)
{
	do_Modules_Stop(&g_modules);
	E15_UI_Stop();
	gtk_main_quit();
}

GtkWidget * E15_create_message();

GtkWidget * Create_Backtesting();
GtkWidget * Create_Pos_Listview();

GtkWidget * Create_Header_Tools();

GtkWidget * InitHeader()
{
	GtkWidget * header = gtk_header_bar_new ();
	gtk_widget_set_size_request(header, -1, 20);
	gtk_widget_set_margin_top (header, 0);
	gtk_widget_set_margin_bottom (header, 0);

	gtk_header_bar_set_show_close_button (GTK_HEADER_BAR (header), TRUE);
	//gtk_header_bar_set_title (GTK_HEADER_BAR (header), "策略测试");
	gtk_header_bar_set_has_subtitle (GTK_HEADER_BAR (header), FALSE);

	GtkWidget * tool = Create_Header_Tools();
	gtk_header_bar_pack_start (GTK_HEADER_BAR (header), tool);

	return header;
}

GtkWidget * g_app_win = 0;

int main(int argc, char *argv[])
{
	GtkWidget * header ;//
	GtkWidget * paned_h;	//左右分割，左边为k线图，右边为策略开仓记录
	GtkWidget * paned_v;    //上下分割,上面为图形区域+策略开仓记录，下面为文字输出
	
	GtkWidget * dia;
	GtkWidget * pos;
	GtkWidget * msg;        //文字消息显示窗口

	do_Modules_Init(&g_modules);
	E15_UI_Start();

	g_log_set_handler("Gtk", G_LOG_LEVEL_WARNING, (GLogFunc) gtk_false, NULL);
	gtk_init(&argc, &argv);
	g_log_set_handler("Gtk", G_LOG_LEVEL_WARNING, g_log_default_handler, NULL);
	
	do_Modules_Start1(&g_modules);

	//主窗口部分，上部为K线图下部为message+开仓列表,信息窗口
	paned_v = gtk_paned_new(GTK_ORIENTATION_VERTICAL);

	pos = Create_Pos_Listview();
	msg = E15_create_message();
	paned_h = gtk_paned_new(GTK_ORIENTATION_HORIZONTAL);
	gtk_widget_set_size_request (pos,800,500);

	gtk_paned_pack1((GtkPaned *) paned_h, pos, FALSE, FALSE);
	gtk_paned_pack2((GtkPaned *) paned_h, msg, TRUE, TRUE);

	dia = Create_Backtesting();
	gtk_paned_pack1((GtkPaned *) paned_v, dia, TRUE, FALSE);
	gtk_paned_pack2((GtkPaned *) paned_v, paned_h, FALSE, TRUE);

	g_app_win = gtk_window_new(GTK_WINDOW_TOPLEVEL);
	/* Create the main window */
	
	gtk_container_set_border_width(GTK_CONTAINER(g_app_win), 8);
	gtk_window_set_position(GTK_WINDOW(g_app_win), GTK_WIN_POS_CENTER);
	//标题栏
	header = InitHeader();

	gtk_window_set_titlebar (GTK_WINDOW (g_app_win), header);
	gtk_container_add((GtkContainer *) g_app_win, paned_v);
	
	g_signal_connect(g_app_win, "destroy", (GCallback) UnInitModules, 0);

	//gtk_window_set_default_size(GTK_WINDOW(win), 960, 800);
	gtk_window_maximize(GTK_WINDOW(g_app_win));
	

	gtk_widget_realize(g_app_win);
	gtk_widget_show_all(g_app_win);

	E15_Debug::Printf(1, "界面初始化完成...\n");
	if( g_modules.path.depth.Length() > 0 )
	{
		g_modules.dispatch->Push(0,0,Modules_Msg_User_LoadDepthDB,0,(E15_Object *)0,0);
	}
	/* Enter the main loop */
	gtk_main();
	
	do_Modules_UnInit(&g_modules);
	return 0;
}

