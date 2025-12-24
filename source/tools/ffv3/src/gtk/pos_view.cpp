#include <string.h>

#include <gtk/gtk.h>

#include "E15_queue.h"
#include "E15_value.h"
#include "E15_debug.h"

#include "modules.h"
#include "E15_tree_view.h"
#include "ui.h"

enum
{
    COLUMN_seq = 0, //level:seq
    COLUMN_open_day_time,
    COLUMN_open_price,
    COLUMN_close_price,
    COLUMN_close_day_time,
    COLUMN_ins,
    COLUMN_strategy,
    COLUMN_pos_info,
    COLUMNS_cnt_pos
};


class BacktestPosItem : public E15_QueueItem
{
public:
    BacktestPosItem(){};
    ~BacktestPosItem(){};

    virtual void Reset(){};
public:
    E15_QIF_Instrument * ins;
    
    GtkTreeIter iter;
    E15_String index;
    E15_Id id;
    TradeDisplayInfo info;
    E15_String strategy;
    E15_String seq;
    E15_String open_day;
    E15_String open_price;
    E15_String close_day;
    E15_String close_price;

};

static E15_TreeViewInfo g_pos_tree_data;

void cell_data_func(GtkTreeViewColumn *column, GtkCellRenderer *renderer, GtkTreeModel *model, GtkTreeIter *iter, int column_index) {

    gpointer pdata = 0;
    // 获取模型中的数据
    gtk_tree_model_get(model, iter, COLUMN_pos_info, &pdata,-1);
    if( !pdata )
        return ;
    
    BacktestPosItem *ti = (BacktestPosItem *)pdata;

    switch( column_index )
    {
    // case COLUMN_index:
    //     g_object_set(renderer, "text", ti->index.c_str(), NULL);
    //     break;
    case COLUMN_seq:
        g_object_set(renderer, "text", ti->seq.c_str(), NULL);
        break;
    case COLUMN_open_day_time:
        g_object_set(renderer, "text", ti->open_day.c_str(), NULL);
        break;
    case COLUMN_open_price:
        g_object_set(renderer, "text", ti->open_price.c_str(), NULL);
        break;
    case COLUMN_close_price:
        g_object_set(renderer, "text", ti->close_price.c_str(), NULL);
        break;
    case COLUMN_close_day_time:
        g_object_set(renderer, "text", ti->close_day.c_str(), NULL);
        break;
    case COLUMN_ins:
        g_object_set(renderer, "text", ti->ins->nick_id, NULL);
        break;
    case COLUMN_strategy:
        g_object_set(renderer, "text", ti->strategy.c_str(), NULL);
        break;
    default:
        return;
    }

    // gchar *item_text = 0;

    // // 获取模型中的数据
    // gtk_tree_model_get(model, iter, column_index, &item_text, 1, &item_value, -1);
    // g_object_set(renderer, "text", item_text, NULL);

        // 根据值设置颜色
    if (ti->info.direct < 0 ) {
        g_object_set(renderer, "foreground", "green", NULL);
    } 
    else {
        g_object_set(renderer, "foreground", "red", NULL);
    }
    //g_free(item_text); // 释放字符串
}


static void add_pos_columns(GtkTreeView *treeview)
{
	GtkCellRenderer *renderer;
	GtkTreeViewColumn *column;

	renderer = gtk_cell_renderer_text_new();
    g_object_set(renderer, "font", "Monospace", NULL);

//    gtk_tree_view_insert_column_with_data_func(treeview,-1,"序号",renderer,(GtkTreeCellDataFunc)cell_data_func,(gpointer)COLUMN_index,NULL);
    gtk_tree_view_insert_column_with_data_func(treeview,-1,"SEQ",renderer,(GtkTreeCellDataFunc)cell_data_func,(gpointer)COLUMN_seq,NULL);
    gtk_tree_view_insert_column_with_data_func(treeview,-1,"开仓时间",renderer,(GtkTreeCellDataFunc)cell_data_func,(gpointer)COLUMN_open_day_time,NULL);
    gtk_tree_view_insert_column_with_data_func(treeview,-1,"开仓价",renderer,(GtkTreeCellDataFunc)cell_data_func,(gpointer)COLUMN_open_price,NULL);
    gtk_tree_view_insert_column_with_data_func(treeview,-1,"平仓价",renderer,(GtkTreeCellDataFunc)cell_data_func,(gpointer)COLUMN_close_price,NULL);
    gtk_tree_view_insert_column_with_data_func(treeview,-1,"平仓时间",renderer,(GtkTreeCellDataFunc)cell_data_func,(gpointer)COLUMN_close_day_time,NULL);
    gtk_tree_view_insert_column_with_data_func(treeview,-1,"合约",renderer,(GtkTreeCellDataFunc)cell_data_func,(gpointer)COLUMN_ins,NULL);
    gtk_tree_view_insert_column_with_data_func(treeview,-1,"策略",renderer,(GtkTreeCellDataFunc)cell_data_func,(gpointer)COLUMN_strategy,NULL);
}
void do_pos_activated(E15_TreeViewInfo * app_data,GtkTreeIter *iter)
{

}

int do_match_pos(E15_TreeViewInfo * app_data,GtkTreeIter *iter,int leaf)
{
	gchar *node_text = 0;
    int ret = 0;
    int i;
    //一般会搜索合约，时间，价格
    for( i=COLUMN_ins; i<=COLUMN_close_price; i++  )
    {
        gtk_tree_model_get(GTK_TREE_MODEL(app_data->store), iter, COLUMN_ins, &node_text, -1);
        if( !node_text )
            continue;
        if( E15_strcasestr(node_text,app_data->filter_text) )
            ret = 1;
        g_free(node_text);
        node_text = 0;

        if( ret )
            break;
    }
	return ret;
}

GtkWidget * Create_Pos_Listview_Sub(GtkEntry *search)
{
	GtkWidget * sw;
	GtkTreeModel *model;
    GtkTreeView * treeview;

	sw = gtk_scrolled_window_new(NULL, NULL);

	model = (GtkTreeModel*)gtk_tree_store_new(COLUMNS_cnt_pos, G_TYPE_STRING,G_TYPE_STRING,G_TYPE_STRING, G_TYPE_STRING,G_TYPE_STRING,G_TYPE_STRING,G_TYPE_STRING,G_TYPE_POINTER);

	g_pos_tree_data.model = model;
	treeview = (GtkTreeView*)gtk_tree_view_new();
	g_pos_tree_data.treeview = treeview ;//= (GtkTreeView*)gtk_tree_view_new_with_model(model);
    g_pos_tree_data.do_row_activated = do_pos_activated;
    g_pos_tree_data.do_match =  do_match_pos;

	g_pos_tree_data.filter = GTK_TREE_MODEL_FILTER(gtk_tree_model_filter_new(GTK_TREE_MODEL(model),NULL));
    gtk_tree_model_filter_set_visible_func(g_pos_tree_data.filter, filter_func, &g_pos_tree_data, NULL);

	//gtk_tree_view_set_model(GTK_TREE_VIEW(treeview), GTK_TREE_MODEL(model));
	gtk_tree_view_set_model(GTK_TREE_VIEW(treeview), GTK_TREE_MODEL(g_pos_tree_data.filter));

	//g_signal_connect(search, "changed", G_CALLBACK(search_tree), &g_pos_tree_data);
	g_signal_connect(search, "changed", G_CALLBACK(on_entry_changed), &g_pos_tree_data);
	g_signal_connect(search, "activate", G_CALLBACK(on_entry_activate), &g_pos_tree_data);
	
	g_object_set_data(G_OBJECT(treeview), "store", model);
	//g_object_unref(model);

	// gtk_tree_view_set_search_column(GTK_TREE_VIEW(treeview), ID_COLUMN);

	g_object_set(G_OBJECT(treeview), "activate-on-single-click", FALSE, NULL);
    // 连接行激活事件信号
    g_signal_connect(treeview, "row-activated", G_CALLBACK(on_row_activated), NULL);

	gtk_container_add(GTK_CONTAINER(sw), (GtkWidget *)treeview);

	/* add columns to the tree view */
	add_pos_columns(GTK_TREE_VIEW(treeview));

	return sw;
}

GtkWidget * Create_Pos_Listview()
{
	GtkWidget * vbox = gtk_box_new (GTK_ORIENTATION_VERTICAL, 5);
	GtkWidget * entry = gtk_entry_new ();

	gtk_box_pack_start (GTK_BOX (vbox), entry, FALSE, FALSE, 0);

	GtkWidget * f_ins = Create_Pos_Listview_Sub((GtkEntry*)entry);
	gtk_box_pack_start (GTK_BOX (vbox), f_ins, TRUE, TRUE, 0);

    gtk_widget_set_size_request(vbox,500,-1);
	return vbox;
}


E15_Object * create_pos_item(void * p)
{
    BacktestPosItem * ti = new BacktestPosItem;
    return ti;
}

E15_Id insert_pos_info(E15_QIF_Instrument * ins,const TradeUUID2	*uuid,const E15_StrategySignal * info,DiaType * dt)
{
	// if( ins->info->base->is_virtual )
	// 	return 0;

    E15_Id rid;
    BacktestPosItem * ti = (BacktestPosItem *)g_modules.backtest.pos_res->Alloc(0,&rid);
    if( !ti )
        return rid;
    ti->ins = ins;
    ti->id = rid;
    ti->info.direct = info->Direct;
    ti->info.volume = info->volume;
    ti->info.price = info->strategy_price;
    ti->info.open_close = 1;
    ti->info.datetime.uuid = info->tick_seq.uuid;
    if( dt )
    {
        if( dt->alias )
            ti->info.dia_type = dt->alias->type_index;
        else
            ti->info.dia_type = dt->type_index;
    }
    
    ti->info.dia_seq.uuid = info->dia_seq.uuid;
    ti->info.taskId = *uuid;

    ti->strategy.Sprintf("%u:%u",uuid->strategy,uuid->subpolicy);
    ti->seq.Sprintf("%u:%u",uuid->level,uuid->seq);
    ti->open_day.Sprintf("%u-%02u-%02u %02u:%02u:%02u %03u",
        info->tick_seq.day/10000,(info->tick_seq.day/100) % 100,info->tick_seq.day % 100,
        info->tick_seq.time/10000000,(info->tick_seq.time/100000) % 100,(info->tick_seq.time/1000) % 100,info->tick_seq.time % 1000
        );

    ti->open_price.FormatPrice(info->strategy_price,ins->product->base.magnification,ins->product->base.rounded);
    int index = g_modules.backtest.pos_res->Counts();
    ti->index.Sprintf("%d",index);

    g_modules.ui_loop->Push(0,0,E15_UI_Message_PosView,1,ti,0);

    return rid;
}

void update_pos_info(E15_QIF_Instrument * ins,E15_Id *rid,const TradeUUID2	*uuid,const E15_StrategySignal * info,DiaType * dt)
{
    BacktestPosItem * ti = (BacktestPosItem *)g_modules.backtest.pos_res->Peek(rid);
    if( !ti )
        return;

    ti->close_day.Sprintf("%u-%02u-%02u %02u:%02u:%02u %03u",
        info->tick_seq.day/10000,(info->tick_seq.day/100) % 100,info->tick_seq.day % 100,
        info->tick_seq.time/10000000,(info->tick_seq.time/100000) % 100,(info->tick_seq.time/1000) % 100,info->tick_seq.time % 1000
        );

    ti->close_price.FormatPrice(info->strategy_price,ins->product->base.magnification,ins->product->base.rounded);

    g_modules.ui_loop->Push(0,0,E15_UI_Message_PosView,2,ti,0);

}

void ui_do_insert_pos(BacktestPosItem * ti)
{
    gtk_tree_store_append((GtkTreeStore*)g_pos_tree_data.model, &ti->iter, NULL);

    gtk_tree_store_set((GtkTreeStore*)g_pos_tree_data.model, &ti->iter, 
        COLUMN_seq, ti->seq.c_str(),
        COLUMN_open_day_time,ti->open_day.c_str(),
        COLUMN_open_price,ti->open_price.c_str(),
        COLUMN_ins,ti->ins->nick_id,
        COLUMN_strategy,ti->strategy.c_str(),
        COLUMN_pos_info,ti,
        -1);
}

void ui_do_update_pos(BacktestPosItem * ti)
{
	gtk_tree_store_set((GtkTreeStore*)g_pos_tree_data.model, &ti->iter, 
        COLUMN_close_day_time,ti->close_day.c_str(),
        COLUMN_close_price,ti->close_price.c_str(),
		-1);
}