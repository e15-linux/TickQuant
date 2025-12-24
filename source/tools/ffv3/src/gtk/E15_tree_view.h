#ifndef __E15_Tree_View_H
#define __E15_Tree_View_H

#include "E15_string.h"
#include <gtk/gtk.h>

typedef struct E15_TreeViewInfo E15_TreeViewInfo;

struct E15_TreeViewInfo
{
	union
	{
		GtkTreeModel * model;
		GtkTreeStore *store;
	};
    GtkTreeView *treeview;
	GtkTreeModelFilter *filter;
	GtkTreeModel * filter_model;
	const char * filter_text;
	const char * filter_id;
	const char * filter_dt;
	int is_first;

    E15_String filter_raw_s;
    E15_String filter_id_s;

    void (*do_row_activated)(E15_TreeViewInfo * app_data,GtkTreeIter *iter);
    int (*do_match)(E15_TreeViewInfo * app_data,GtkTreeIter *iter,int leaf);
};

void on_entry_changed(GtkEntry *entry, E15_TreeViewInfo *app_data);
gboolean filter_func(GtkTreeModel *model, GtkTreeIter *iter, void *data);
void on_row_activated(GtkTreeView *tree_view,GtkTreePath *path,GtkTreeViewColumn *column,gpointer user_data);

void on_entry_activate(GtkEntry *entry, E15_TreeViewInfo * app_data);
const char* E15_strcasestr(const char* haystack,const char* needle_raw);

enum
{
	ID_COLUMN = 0, //ID
	DAY1_COLUMN,
	DAY2_COLUMN,
	NAME_COLUMN,
	NUM_COLUMNS
};

#endif