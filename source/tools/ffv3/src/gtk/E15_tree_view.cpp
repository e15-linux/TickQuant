#include "E15_tree_view.h"


const char* E15_strcasestr(const char* haystack,const char* needle_raw)
{
    int i=0;
	const char * needle = needle_raw;
	const char * haystack_raw = haystack;
    while(*needle )
	{
		if(!*haystack )
			return 0;
		int match_flag = 0;
		if( *haystack == *needle )
			match_flag = 1;
		else
		{
			if(*needle>='a'&&*needle<='z')
			{
				if(*haystack <'A' || *haystack> 'Z')
					match_flag =  0;

				else if (*needle != (*haystack + 32) )
					match_flag = 0;
				else
					match_flag = 1;
			}
			else if(*needle>='A'&&*needle<='Z')
			{
				if(*haystack <'a' || *haystack> 'z')
					match_flag =  0;

				else if ( (*needle+32) != *haystack )
					match_flag =  0;
				else
					match_flag = 1;
			}
		}
		
		if (match_flag )
		{
			haystack++;
			needle++;
		}
		else
		{
			haystack_raw++;
			haystack = haystack_raw;
			needle = needle_raw;
		}
    }

    return haystack;
}


void on_entry_changed(GtkEntry *entry, E15_TreeViewInfo *app_data)
{
    const gchar *search_text_raw = gtk_entry_get_text(entry);
	while( *search_text_raw )
	{
		if( *search_text_raw != ' ' )
			break;
		search_text_raw++;
	}

	app_data->filter_raw_s = search_text_raw;
	if( search_text_raw[0] == 0 )
	{
		app_data->filter_text = 0;
	}
	else
		app_data->filter_text = app_data->filter_raw_s.c_str();

        app_data->filter_id_s.Reset();
	const gchar *search_text = app_data->filter_raw_s.c_str();
	//拆分成id 和数字部分
	while( *search_text )
	{
		if( *search_text>= '0' && *search_text <= '9')
			break;
        app_data->filter_id_s.Addch(*search_text);
		search_text++;
	}

	app_data->filter_id = app_data->filter_id_s.c_str();
	app_data->filter_dt = search_text;
	app_data->is_first = 1;

    // 设置过滤器
	//gtk_tree_view_collapse_all(app_data->treeview);
	if( search_text[0] )
		gtk_tree_view_expand_all(app_data->treeview);
	else
		gtk_tree_view_collapse_all(app_data->treeview);

	GtkTreeSelection *selection = gtk_tree_view_get_selection(app_data->treeview);
	gtk_tree_selection_unselect_all(selection);

	gtk_tree_model_filter_refilter(GTK_TREE_MODEL_FILTER(app_data->filter));
}



gboolean filter_func(GtkTreeModel *model, GtkTreeIter *iter, void *data) 
{
	if( !((E15_TreeViewInfo*)data)->filter_text )
		return true;
	
	GtkTreeIter child_iter;
	if (!gtk_tree_model_iter_children(((E15_TreeViewInfo*)data)->model, &child_iter, iter))
	{
		//子节点
		if( !((E15_TreeViewInfo*)data)->do_match((E15_TreeViewInfo*)data,iter,1))
			return false;
		if( !((E15_TreeViewInfo*)data)->is_first )
			return true;
		GtkTreePath *path = gtk_tree_model_get_path(((E15_TreeViewInfo*)data)->model, iter);
		gtk_tree_selection_select_path(gtk_tree_view_get_selection(((E15_TreeViewInfo*)data)->treeview), path);
		gtk_tree_view_scroll_to_cell(((E15_TreeViewInfo*)data)->treeview, path, NULL, FALSE, 0, 0);
		gtk_tree_path_free(path);

		((E15_TreeViewInfo*)data)->is_first = 0;
		return true;
	}

	//品种节点
	if( !((E15_TreeViewInfo*)data)->do_match(((E15_TreeViewInfo*)data),iter,0) )
		return false; //id不匹配
	//查看
	if( ((E15_TreeViewInfo*)data)->filter_dt[0] == 0 )
	{
		return true;
	}
	int is_match = 0;
	do
	{
		if (((E15_TreeViewInfo*)data)->do_match(((E15_TreeViewInfo*)data),&child_iter,1) )
		{
			is_match = 1;
			break;
		}
	} while (gtk_tree_model_iter_next(GTK_TREE_MODEL(((E15_TreeViewInfo*)data)->store), &child_iter));

	if( !is_match )
		return false;
	return true;
}

void on_entry_activate(GtkEntry *entry, E15_TreeViewInfo * app_data)
{
	GtkTreeIter iter;
	
	GtkTreeSelection *selection = gtk_tree_view_get_selection(GTK_TREE_VIEW(app_data->treeview));
	if (gtk_tree_selection_get_selected(selection, &app_data->filter_model, &iter))
	{
		app_data->do_row_activated(app_data,&iter);
		return;
	}

	if( !gtk_tree_model_get_iter_first((GtkTreeModel*)app_data->filter_model, &iter) )
		return;

	GtkTreeIter child_iter;
	if (gtk_tree_model_iter_children((GtkTreeModel*)app_data->filter_model, &child_iter, &iter))
	{       
        // 将该行设置为选中
        gtk_tree_selection_select_iter(selection, &child_iter);

		app_data->do_row_activated(app_data,&child_iter);
		return ;//当有子节点，代表目前选中的是品种而非合约
	}
	gtk_tree_selection_select_iter(selection, &iter);
	app_data->do_row_activated(app_data,&iter);
}

void on_row_activated(GtkTreeView *tree_view,GtkTreePath *path,GtkTreeViewColumn *column,gpointer user_data)
{
    GtkTreeIter iter;
	// if (GTK_IS_TREE_MODEL_FILTER(((E15_TreeViewInfo *)user_data)->model))
	// {
	// 		GtkTreeModel *child_model = gtk_tree_model_filter_get_model(GTK_TREE_MODEL_FILTER(((E15_TreeViewInfo *)user_data)->model));
    //         GtkTreePath *child_path = gtk_tree_model_filter_convert_path_to_child_path(GTK_TREE_MODEL_FILTER(((E15_TreeViewInfo *)user_data)->model), path);
	// 		if( !child_path )
	// 			return;
	// 	if (!gtk_tree_model_get_iter(child_model, &iter, child_path))
	// 		return ;
			
	// }
    // 获取树视图的模型
	GtkTreePath *child_path = gtk_tree_model_filter_convert_path_to_child_path(((E15_TreeViewInfo *)user_data)->filter, path);
    if (!gtk_tree_model_get_iter(((E15_TreeViewInfo *)user_data)->filter_model, &iter, child_path))
        return ;
    ((E15_TreeViewInfo *)user_data)->do_row_activated((E15_TreeViewInfo *)user_data,&iter);
}
