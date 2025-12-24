#include <string.h>

#include <gtk/gtk.h>

#include "E15_queue.h"
#include "E15_value.h"
#include "E15_debug.h"

#include "modules.h"

#include "instrument_mgr.h"
#include "callback_obj.h"

#include "modules_msg.h"

#include "E15_tree_view.h"



static GtkTreeView * g_future_treeview = 0;

static void add_columns(GtkTreeView *treeview)
{
	GtkCellRenderer *renderer;
	GtkTreeViewColumn *column;

	/* 合约ID列 */
	renderer = gtk_cell_renderer_text_new();
	g_object_set(renderer, "font", "Monospace", NULL);

	column = gtk_tree_view_column_new_with_attributes("ID", renderer, "text", ID_COLUMN, NULL);
	gtk_tree_view_column_set_sort_column_id(column, ID_COLUMN);
	gtk_tree_view_column_set_sort_order(column, GTK_SORT_DESCENDING);
	gtk_tree_view_column_set_sizing(column, GTK_TREE_VIEW_COLUMN_AUTOSIZE); //GTK_TREE_VIEW_COLUMN_AUTOSIZE //GTK_TREE_VIEW_COLUMN_FIXED
	gtk_tree_view_column_set_alignment(column, 0.0);
	gtk_tree_view_append_column(treeview, column);

	/* 行情开始日期 */
	column = gtk_tree_view_column_new_with_attributes("开始日期", renderer, "text", DAY1_COLUMN, NULL);
	gtk_tree_view_append_column(treeview, column);

	column = gtk_tree_view_column_new_with_attributes("结束日期", renderer, "text", DAY2_COLUMN, NULL);
	gtk_tree_view_append_column(treeview, column);

	/* 合约名称列 */
	column = gtk_tree_view_column_new_with_attributes("名称", renderer, "text", NAME_COLUMN, NULL);
	gtk_tree_view_column_set_sort_column_id(column, NAME_COLUMN);
	gtk_tree_view_column_set_sort_order(column, GTK_SORT_DESCENDING);
	gtk_tree_view_column_set_sizing(column, GTK_TREE_VIEW_COLUMN_AUTOSIZE); //GTK_TREE_VIEW_COLUMN_AUTOSIZE //GTK_TREE_VIEW_COLUMN_FIXED
	gtk_tree_view_column_set_alignment(column, 0.0);
	gtk_tree_view_append_column(treeview, column);
}

void do_ins_activated(E15_TreeViewInfo * app_data,GtkTreeIter *iter); //GtkTreeView *tree_view,GtkTreeModel *model,GtkTreeIter *iter

int do_match_ins(E15_TreeViewInfo * app_data,GtkTreeIter *iter,int leaf)
{
	gchar *node_text = 0;
	gtk_tree_model_get(GTK_TREE_MODEL(app_data->store), iter, ID_COLUMN, &node_text, -1);
	if( !node_text )
		return 0;

	int ret = 0;
	if( leaf != 0 )
	{
		//子节点
		if( strstr(node_text,app_data->filter_text))
			ret = 1;
	}
	else
	{
		if( app_data->filter_id[0] == 0 )
			ret = 1;
		else if( strstr(node_text,app_data->filter_id))
			ret = 1;
	}
        
	g_free(node_text);
	return ret;
}

static E15_TreeViewInfo g_ins_tree_data = {0};


GtkWidget * Create_Contract_Listview_Sub(GtkTreeView * & treeview,GtkEntry *search)
{
	GtkWidget * sw;
	GtkTreeModel *model;

	sw = gtk_scrolled_window_new(NULL, NULL);

	model = (GtkTreeModel*)gtk_tree_store_new(NUM_COLUMNS, G_TYPE_STRING,G_TYPE_INT,G_TYPE_INT, G_TYPE_STRING);
	g_ins_tree_data.model = model;
	treeview = (GtkTreeView*)gtk_tree_view_new();
	g_ins_tree_data.treeview = treeview ;//= (GtkTreeView*)gtk_tree_view_new_with_model(model);
	g_ins_tree_data.do_row_activated = do_ins_activated;
	g_ins_tree_data.do_match =  do_match_ins;

	g_ins_tree_data.filter = GTK_TREE_MODEL_FILTER(gtk_tree_model_filter_new(GTK_TREE_MODEL(model),NULL));
	g_ins_tree_data.filter_model = gtk_tree_model_filter_get_model(g_ins_tree_data.filter);
    gtk_tree_model_filter_set_visible_func(g_ins_tree_data.filter, filter_func, &g_ins_tree_data, NULL);

	//gtk_tree_view_set_model(GTK_TREE_VIEW(treeview), GTK_TREE_MODEL(model));
	gtk_tree_view_set_model(GTK_TREE_VIEW(treeview), GTK_TREE_MODEL(g_ins_tree_data.filter));

	//g_signal_connect(search, "changed", G_CALLBACK(search_tree), &g_ins_tree_data);
	g_signal_connect(search, "changed", G_CALLBACK(on_entry_changed), &g_ins_tree_data);
	g_signal_connect(search, "activate", G_CALLBACK(on_entry_activate), &g_ins_tree_data);
	
	g_object_set_data(G_OBJECT(treeview), "store", model);
	//g_object_unref(model);
	g_object_set(G_OBJECT(treeview), "activate-on-single-click", FALSE, NULL);
    // 连接行激活事件信号
    g_signal_connect(treeview, "row-activated", G_CALLBACK(on_row_activated), &g_ins_tree_data);

	gtk_container_add(GTK_CONTAINER(sw), (GtkWidget *)treeview);

	/* add columns to the tree view */
	add_columns(GTK_TREE_VIEW(treeview));

	return sw;
}

GtkWidget * Create_Contract_Listview()
{
	GtkWidget * vbox = gtk_box_new (GTK_ORIENTATION_VERTICAL, 5);
	GtkWidget * entry = gtk_entry_new ();

	gtk_box_pack_start (GTK_BOX (vbox), entry, FALSE, FALSE, 0);

	GtkWidget * f_ins = Create_Contract_Listview_Sub(g_future_treeview,(GtkEntry*)entry);
	gtk_box_pack_start (GTK_BOX (vbox), f_ins, TRUE, TRUE, 0);

	return vbox;
}

struct product_ins_info
{
	E15_QIF_Product * p;
	GtkTreeStore *model;
	GtkTreeIter iter;
};

static int on_contract_info(E15_QIF_Instrument * ins,product_ins_info * p)
{
	// if( ins->info->base->is_virtual )
	// 	return 0;
	InstrumentUserInfo * ins_info = (InstrumentUserInfo *)ins->data;
	if( ins_info->is_in_treeview )
		return 0;

	ins_info->is_in_treeview = 1;
	GtkTreeIter iter;

	gtk_tree_store_append(p->model, &iter, &p->iter);
	gtk_tree_store_set(p->model, &iter, 
		ID_COLUMN, ins->nick_id, 
		DAY1_COLUMN,ins->info->base->day_min,
		DAY2_COLUMN,ins->info->base->day_max,
		NAME_COLUMN, p->p->base.name, 
		-1);

	return 0;
}

int on_product_info(E15_QIF_Product * p,GtkTreeStore **model_list)
{
	product_ins_info info;
	info.p = p;
	info.model = model_list[0];

	gtk_tree_store_append(model_list[0], &info.iter, NULL);
	gtk_tree_store_set(model_list[0], &info.iter, 
		ID_COLUMN, p->id, 
		DAY1_COLUMN,p->base.day_range.day_min,
		DAY2_COLUMN,p->base.day_range.day_max,
		NAME_COLUMN, p->base.name, 
		-1);

	p->Each((int (*)(E15_QIF_Instrument * ,void * ))on_contract_info,&info);

	return 0;
}

void insert_contract_data(E15_InstrumentCache * cache)
{
	GtkTreeStore *model[2];

	model[0] = (GtkTreeStore*) g_object_get_data(G_OBJECT(g_future_treeview),"store");
	model[1] = model[0];

	cache->Each( (int (*)(E15_QIF_Product * ,void * ))on_product_info,model );
}
