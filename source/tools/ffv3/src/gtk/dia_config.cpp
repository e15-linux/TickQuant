#include <gtk/gtk.h>

#include "E15_debug.h"
#include "E15_file.h"
#include "E15_stream.h"

#include "stock_data.h"
#include "modules.h"

enum
{
  COLUMN_ITEM_DiaType,
  COLUMN_ITEM_DiaName,
  COLUMN_ITEM_DiaParam,
  COLUMN_ITEM_Parent,
  NUM_ITEM_COLUMNS
};

enum
{
  COLUMN_NUMBER_TEXT,
  NUM_NUMBER_COLUMNS
};

typedef struct dia_class_info
{
  const char * class_id;
  const char * class_name;
  int index;
}dia_class_info;

dia_class_info dia_type[] = 
{
    {"tick","tick",0},
    {"kline","K线",1},
    {"brick","砖型图",2},
    0,
};



dia_class_info  dia_attach[] = 
{
    {"kavg","均线",0},
    {"epbx","瀑布线",1},
    {"boll","布林通道",2},
    {"rsi","RSI",3},
    {"kdj","KDJ",4},
    {"cci","CCI",5},
    {"atr","ATR",6},
    {"wr","WR",7},
    {"vix","vix",8},
    0
};

dia_class_info kline_name[] = 
{
    {"s","秒",1},
    {"min","分钟",2},
    {"hour","小时",3},
    {"day","日",4},
    {"week","周",5},
    {"mon","月",6},
    {"year","年",7},
    {"tick","Tick值",8},
    {"%","百分比",9},
    0
};

dia_class_info * dia_class_info_by_id(dia_class_info  dia_class[], const char * id)
{
  for( int i=0; ; i++ )
  {
    if( !dia_class[i].class_id )
      return 0;
    if( strcmp(dia_class[i].class_id,id) == 0 )
      return &dia_class[i];
  }
  return 0;
}

dia_class_info * dia_class_info_by_name(dia_class_info  dia_class[], const char * name)
{
  for( int i=0; ; i++ )
  {
    if( !dia_class[i].class_id )
      return 0;
    if( strcmp(dia_class[i].class_name,name) == 0 )
      return &dia_class[i];
  }
  return 0;
}

GtkTreeModel * create_name_list_model_2 ( dia_class_info * info )
{
    gint i = 0;
    GtkListStore *model;
    GtkTreeIter iter;

    /* create list store */
    model = gtk_list_store_new (NUM_NUMBER_COLUMNS, G_TYPE_STRING, G_TYPE_INT);
    /* add numbers */
    for (i = 0; info[i].class_name; i++)
    {
        gtk_list_store_append (model, &iter);
        //iter.user_data = &info[i];
        gtk_list_store_set (model, &iter,COLUMN_NUMBER_TEXT, info[i].class_name,-1);
    }
    return GTK_TREE_MODEL (model);
}

GtkTreeModel * create_name_list_model ( const char * name[] )
{
    gint i = 0;
    GtkListStore *model;
    GtkTreeIter iter;

    /* create list store */
    model = gtk_list_store_new (NUM_NUMBER_COLUMNS, G_TYPE_STRING, G_TYPE_INT);
    /* add numbers */
    for (i = 0; name[i]; i++)
    {
        gtk_list_store_append (model, &iter);
        gtk_list_store_set (model, &iter,COLUMN_NUMBER_TEXT, name[i],-1);
    }
    return GTK_TREE_MODEL (model);
}


typedef struct DiaRowModels
{
  GtkTreeView * treeview;
  GtkTreeModel *items_model;
  GtkTreeModel *type_model;
  GtkTreeModel *names_model;
  int           is_tag;
}DiaRowModels;

void add_options_column(DiaRowModels * models,int column_number,const char * title,GCallback cell_edited_func)
{
  GtkTreeModel *opt_model = models->type_model;
  if( column_number > 0 )
    opt_model = models->names_model;

  GtkCellRenderer *renderer = gtk_cell_renderer_combo_new ();
  g_object_set (renderer,
          "model", opt_model,
          "text-column", COLUMN_NUMBER_TEXT,
          "has-entry", FALSE,
          "editable", TRUE,
          NULL);

  g_signal_connect (renderer, "edited",cell_edited_func, models->items_model);
  g_object_set_data (G_OBJECT (renderer), "column", GINT_TO_POINTER (column_number));
  gtk_tree_view_insert_column_with_attributes (GTK_TREE_VIEW (models->treeview),
                                               -1, title, renderer,
                                               "text", column_number,
                                               NULL);
}

void add_entry_column(DiaRowModels * models,int column_number,const char * title,GCallback cell_edited_func)
{
  GtkCellRenderer *renderer = gtk_cell_renderer_text_new ();
  g_object_set (renderer,"editable", TRUE,NULL);

  g_signal_connect (renderer, "edited",cell_edited_func,  models->items_model);
  g_object_set_data (G_OBJECT (renderer), "column", GINT_TO_POINTER (column_number));

  gtk_tree_view_insert_column_with_attributes (GTK_TREE_VIEW (models->treeview),
                                               -1, title, renderer,
                                               "text", column_number,
                                               NULL);
}




static void dia_type_selected (GtkCellRendererText *cell,
             const gchar         *path_string,
             const gchar         *new_text,
             GtkTreeStore        *model)
{
  GtkTreePath *path = gtk_tree_path_new_from_string (path_string);
  GtkTreeIter iter;

  gint column = GPOINTER_TO_INT (g_object_get_data (G_OBJECT (cell), "column"));

  do
  {
    dia_class_info * info = dia_class_info_by_id(dia_type,new_text);
    if( !info )
      break;
    int row = gtk_tree_path_get_indices (path)[0];
 
    DiaConfig_Item * qi = (DiaConfig_Item *)g_modules.backtest.dia_data->At(row,0);
    if( !qi )
      break;
    qi->info = info;
    g_modules.is_dia_modify = 1;
  } while (0);

  gtk_tree_model_get_iter (GTK_TREE_MODEL(model), &iter, path);
  gtk_tree_store_set (model, &iter, column,new_text,-1);

  gtk_tree_path_free (path);
}

// static void dia_parent_selected (GtkCellRendererText *cell,
//   const gchar         *path_string,
//   const gchar         *new_text,
//   GtkTreeStore        *model)
// {
//   GtkTreePath *path = gtk_tree_path_new_from_string (path_string);
//   GtkTreeIter iter;

//   gint column = GPOINTER_TO_INT (g_object_get_data (G_OBJECT (cell), "column"));

//   do
//   {
//     dia_class_info * info = dia_class_info_by_id(dia_type,new_text);
//     if( !info )
//       break;
//     int row = gtk_tree_path_get_indices (path)[0];

//     DiaConfig_Item * qi = (DiaConfig_Item *)g_modules.backtest.dia_tag->At(row,0);
//     if( !qi )
//       break;
//     qi->parent = info;
//     g_modules.is_dia_modify = 1;
//   } while (0);

//   gtk_tree_model_get_iter (GTK_TREE_MODEL(model), &iter, path);
//   gtk_tree_store_set (model, &iter, column,new_text,-1);

//   gtk_tree_path_free (path);

// }

static void dia_tag_selected (GtkCellRendererText *cell,
             const gchar         *path_string,
             const gchar         *new_text,
             GtkTreeStore        *model)
{
  GtkTreePath *path = gtk_tree_path_new_from_string (path_string);
  GtkTreeIter iter;

  gint column = GPOINTER_TO_INT (g_object_get_data (G_OBJECT (cell), "column"));
  do
  {
    dia_class_info * info = dia_class_info_by_name(dia_attach,new_text);
    if( !info )
      break;
    int row = gtk_tree_path_get_indices (path)[0];
 
    DiaConfig_Item * qi = (DiaConfig_Item *)g_modules.backtest.dia_tag->At(row,0);
    if( !qi )
      break;
    qi->info = info;
    g_modules.is_dia_modify = 1;
  } while (0);

  gtk_tree_model_get_iter (GTK_TREE_MODEL(model), &iter, path);
  gtk_tree_store_set (model, &iter, column,new_text,-1);

  gtk_tree_path_free (path);
}

static void dia_name_selected (GtkCellRendererText *cell,
             const gchar         *path_string,
             const gchar         *new_text,
             GtkTreeStore        *model)
{
  GtkTreePath *path = gtk_tree_path_new_from_string (path_string);
  GtkTreeIter iter;

  gint column = GPOINTER_TO_INT (g_object_get_data (G_OBJECT (cell), "column"));

  int row = gtk_tree_path_get_indices (path)[0];

  DiaConfig_Item * qi = (DiaConfig_Item *)g_modules.backtest.dia_data->At(row,0);
  if( qi )
  {
    qi->name = new_text;
    g_modules.is_dia_modify = 1;
  }

  gtk_tree_model_get_iter (GTK_TREE_MODEL(model), &iter, path);
  gtk_tree_store_set (model, &iter, column,new_text,-1);

  gtk_tree_path_free (path);
}

void dia_param_edited (GtkCellRendererSpin *cell,
             const char          *path_string,
             const char          *new_text,
             GtkTreeStore        *store)
{
  int val;
  GtkTreePath *path;
  GtkTreeIter iter;
  int column;

  path = gtk_tree_path_new_from_string (path_string);
  int row = gtk_tree_path_get_indices (path)[0];

  gtk_tree_model_get_iter (GTK_TREE_MODEL (store), &iter, path);
  gtk_tree_path_free (path);

  column = GPOINTER_TO_INT (g_object_get_data (G_OBJECT (cell), "column"));
  val = atoi (new_text);

  

  DiaConfig_Item * qi = (DiaConfig_Item *)g_modules.backtest.dia_data->At(row,0);
  if( qi )
  {
    qi->param = val;
    g_modules.is_dia_modify = 1;
  }

  gtk_tree_store_set (store, &iter, column, val,-1);
}


void tag_param_edited (GtkCellRendererSpin *cell,
             const char          *path_string,
             const char          *new_text,
             GtkTreeStore        *store)
{
  int val;
  GtkTreePath *path;
  GtkTreeIter iter;
  int column;

  path = gtk_tree_path_new_from_string (path_string);
  int row = gtk_tree_path_get_indices (path)[0];

  gtk_tree_model_get_iter (GTK_TREE_MODEL (store), &iter, path);
  gtk_tree_path_free (path);

  column = GPOINTER_TO_INT (g_object_get_data (G_OBJECT (cell), "column"));
  val = atoi (new_text);

  DiaConfig_Item * qi = (DiaConfig_Item *)g_modules.backtest.dia_tag->At(row,0);
  if( qi )
  {
    qi->param = val;
    g_modules.is_dia_modify = 1;
  }

  gtk_tree_store_set (store, &iter, column, val,-1);
}

void tag_text_edited (GtkCellRendererSpin *cell,
             const char          *path_string,
             const char          *new_text,
             GtkTreeStore        *store)
{
  int val;
  GtkTreePath *path;
  GtkTreeIter iter;
  int column;

  path = gtk_tree_path_new_from_string (path_string);
  int row = gtk_tree_path_get_indices (path)[0];
  gtk_tree_model_get_iter (GTK_TREE_MODEL (store), &iter, path);
  gtk_tree_path_free (path);

  column = GPOINTER_TO_INT (g_object_get_data (G_OBJECT (cell), "column"));
  

  DiaConfig_Item * qi = (DiaConfig_Item *)g_modules.backtest.dia_tag->At(row,0);
  if( qi )
  {
    qi->name = new_text;
    g_modules.is_dia_modify = 1;
  }

  gtk_tree_store_set (store, &iter, column, new_text,-1);
}

int view_add_dia_data(DiaConfig_Item * obj,DiaRowModels * p)
{
  GtkTreeIter iter;
	gtk_tree_store_append((GtkTreeStore*)p->items_model, &iter, NULL);
  if( obj->parent == 0 )
  {
    gtk_tree_store_set((GtkTreeStore*)p->items_model, &iter, 
      COLUMN_ITEM_DiaType, obj->info->class_name, 
      COLUMN_ITEM_DiaName,obj->name.c_str(),
      COLUMN_ITEM_DiaParam,obj->param,
      -1);
  }
  else
  {
    gtk_tree_store_set((GtkTreeStore*)p->items_model, &iter, 
      COLUMN_ITEM_DiaType, obj->info->class_name, 
      COLUMN_ITEM_DiaName,obj->name.c_str(),
      COLUMN_ITEM_DiaParam,obj->param,
      COLUMN_ITEM_Parent,obj->parent->class_name,
      -1);
  }
  return 0;
}

GtkWidget * Create_IconButton(GtkWidget * box,const char * name,void  (*func)(GtkButton *button, void * data),void * cbdata);

void do_add_dia_data(GtkWidget *button, DiaRowModels * p)
{
  g_modules.is_dia_modify = 1;
  DiaConfig_Item * qi = new DiaConfig_Item;
  if( !p->is_tag )
  {
    qi->info = &dia_type[1];
    qi->parent = 0;
    qi->name = "分钟";
    qi->param = 5;  
    g_modules.backtest.dia_data->PutTail(qi);
    view_add_dia_data(qi,p);
  }
  else
  {
    qi->info = &dia_attach[0];
    qi->parent = &dia_type[1];
    qi->name = "分钟";
    qi->param = 1;
    g_modules.backtest.dia_tag->PutTail(qi);
    view_add_dia_data(qi,p);
  }
}

void do_del_dia_data(GtkWidget *button, DiaRowModels * p)
{
  GtkTreeIter iter;
  GtkTreeModel *model = gtk_tree_view_get_model (p->treeview);
  GtkTreeSelection *selection = gtk_tree_view_get_selection (p->treeview);

  if (!gtk_tree_selection_get_selected (selection, NULL, &iter))
    return;

  gint i;
  GtkTreePath *path;

  path = gtk_tree_model_get_path (model, &iter);
  i = gtk_tree_path_get_indices (path)[0];
  gtk_tree_store_remove (GTK_TREE_STORE (model), &iter);
  gtk_tree_path_free (path);

  if( !p->is_tag )
  {
    delete g_modules.backtest.dia_data->RemoveAt(i,0);
  }
  else
  {
    delete g_modules.backtest.dia_tag->RemoveAt(i,0);
  }
  g_modules.is_dia_modify = 1;
}

static DiaRowModels dia_data_models = {0};

GtkWidget * Create_DiaMainView(GtkTreeView * & treeview)
{
	dia_data_models.items_model = (GtkTreeModel *)gtk_tree_store_new(COLUMN_ITEM_Parent, G_TYPE_STRING,G_TYPE_STRING,G_TYPE_INT);
	treeview = (GtkTreeView*) gtk_tree_view_new_with_model (dia_data_models.items_model);
  dia_data_models.treeview = treeview;
 
  dia_data_models.type_model = create_name_list_model_2 ( dia_type );
  dia_data_models.names_model = create_name_list_model_2 ( kline_name );//

	g_object_set_data(G_OBJECT(treeview), "type_model", dia_data_models.type_model);
  g_object_set_data(G_OBJECT(treeview), "name_model", dia_data_models.names_model);


  add_options_column( &dia_data_models,COLUMN_ITEM_DiaType,"图形类别",G_CALLBACK(dia_type_selected) ); //K线，砖型图 ...
  add_options_column( &dia_data_models,COLUMN_ITEM_DiaName,"周期类型",G_CALLBACK(dia_name_selected)); //分钟，小时 ...
  add_entry_column  ( &dia_data_models,COLUMN_ITEM_DiaParam,"参数",G_CALLBACK(dia_param_edited));


  //添加数据
  //add_dia_row(treeview,GTK_TREE_MODEL (model))
  //g_modules.dia_types.EachData( (int (*)(DiaType * ,void *))view_add_dia_data ,&dia_data_models);
  g_modules.backtest.dia_data->each( (int (*)(E15_Object *,void *))view_add_dia_data,&dia_data_models);

	g_object_unref(dia_data_models.items_model);
  g_object_unref(dia_data_models.type_model);
  g_object_unref(dia_data_models.names_model);

  GtkWidget * sw = gtk_scrolled_window_new(NULL, NULL);
	gtk_container_add(GTK_CONTAINER(sw), (GtkWidget *)treeview);
  GtkWidget *vbox = gtk_box_new (GTK_ORIENTATION_VERTICAL, 0);
  GtkWidget *label = gtk_label_new ("主图配置");
  gtk_box_pack_start (GTK_BOX (vbox), label, FALSE, FALSE, 0);
  gtk_box_pack_start (GTK_BOX (vbox), sw, TRUE, TRUE, 0);

  GtkWidget *hbox = gtk_box_new (GTK_ORIENTATION_HORIZONTAL, 0);
  gtk_box_set_spacing( (GtkBox* )hbox,20);
  Create_IconButton(hbox,"添加K线",(void  (*)(GtkButton *, void * ))(do_add_dia_data),&dia_data_models );
  Create_IconButton(hbox,"删除K线",(void  (*)(GtkButton *, void * ))(do_del_dia_data),&dia_data_models );
  gtk_box_pack_start (GTK_BOX (vbox), hbox, FALSE, FALSE, 0);

	return vbox;
}

static DiaRowModels dia_tag_models = {0,0,0,0,1};

GtkWidget * Create_DiaChildView(GtkTreeView * & treeview)
{
	dia_tag_models.items_model = (GtkTreeModel *)gtk_tree_store_new(NUM_ITEM_COLUMNS, G_TYPE_STRING,G_TYPE_STRING,G_TYPE_INT,G_TYPE_STRING);
	treeview = (GtkTreeView*) gtk_tree_view_new_with_model (dia_tag_models.items_model);
  dia_tag_models.treeview = treeview;

  dia_tag_models.type_model = create_name_list_model_2 ( dia_attach );
  dia_tag_models.names_model = create_name_list_model_2 ( dia_type );//

	g_object_set_data(G_OBJECT(treeview), "type_model", dia_tag_models.type_model);
  g_object_set_data(G_OBJECT(treeview), "name_model", dia_tag_models.names_model);

  add_options_column( &dia_tag_models,COLUMN_ITEM_DiaType,"指标类型",G_CALLBACK(dia_tag_selected)); //K线，砖型图 ...
  add_entry_column  ( &dia_tag_models,COLUMN_ITEM_DiaName,"名称",G_CALLBACK(tag_text_edited)); 
  add_entry_column  ( &dia_tag_models,COLUMN_ITEM_DiaParam,"参数",G_CALLBACK(tag_param_edited));
  add_options_column( &dia_tag_models,COLUMN_ITEM_Parent,"主图类型",G_CALLBACK(dia_type_selected));//K线，砖型图 ...

  g_modules.backtest.dia_tag->each( (int (*)(E15_Object *,void *))view_add_dia_data,&dia_tag_models);

	g_object_unref(dia_tag_models.items_model);
  g_object_unref(dia_tag_models.type_model);
  g_object_unref(dia_tag_models.names_model);

  GtkWidget * sw = gtk_scrolled_window_new(NULL, NULL);
	gtk_container_add(GTK_CONTAINER(sw), (GtkWidget *)treeview);
  GtkWidget *vbox = gtk_box_new (GTK_ORIENTATION_VERTICAL, 0);
  GtkWidget *label = gtk_label_new ("指标配置");
  gtk_box_pack_start (GTK_BOX (vbox), label, FALSE, FALSE, 0);
  gtk_box_pack_start (GTK_BOX (vbox), sw, TRUE, TRUE, 0);

  GtkWidget *hbox = gtk_box_new (GTK_ORIENTATION_HORIZONTAL, 0);
  gtk_box_set_spacing( (GtkBox* )hbox,20);

  Create_IconButton(hbox,"添加指标",(void  (*)(GtkButton *, void * ))(do_add_dia_data),&dia_tag_models );
  Create_IconButton(hbox,"删除指标",(void  (*)(GtkButton *, void * ))(do_del_dia_data),&dia_tag_models );

  gtk_box_pack_start (GTK_BOX (vbox), hbox, FALSE, FALSE, 0);

	return vbox;

	return sw;
}

extern GtkWidget * g_app_win ;

struct dia_config_params
{
  E15_Value v;
  
  struct
  {
    E15_Value v;
    E15_Value *data;
    E15_Value *tag;
  }ref;
  struct
  {
    E15_Value * data;
    E15_Value * tag;
  }plugin;
  struct
  {
    E15_Value * data;
    E15_Value * tag;
  }dia;
};


int dia_config_build_data(DiaConfig_Item * obj,dia_config_params * p)
{
  //obj->info->class_id
  p->plugin.data->FmtSS(obj->info->class_id,"%s.dll",obj->info->class_id);
  E15_Value * dia = 0;
  E15_Value * ref = p->ref.data->ValueS(obj->info->class_id);
  if( !ref )
  {
    dia = p->dia.data->InsertAt(-1);
    dia->SetSS("class",obj->info->class_id);
    dia->SetSS("input.class","sys::def");
    p->ref.data->InsertS(obj->info->class_id)->SetRef(dia);
  }
  else
  {
    dia = ref->GetRef();
  }
  if( !dia )
    return 0;

  E15_Value * o = dia->InsertS("output");
  E15_Value * item = o->InsertAt(-1);
  item->SetSS("name",obj->name.c_str());
  item->SetSI("type",obj->param);
  return 0;
}

int dia_config_build_tag(DiaConfig_Item * obj,dia_config_params * p)
{
  //obj->info->class_id
  p->plugin.tag->FmtSS(obj->info->class_id,"%s.dll",obj->info->class_id);
  if( !obj->parent )
    return 0;

  E15_Value * dia = 0;
  E15_Value * ref = p->ref.tag->ValueS(obj->info->class_id);
  if( !ref )
  {
    dia = p->dia.tag->InsertAt(-1);
    dia->SetSS("class",obj->info->class_id);
    dia->SetSS("input.class",obj->parent->class_id);
    p->ref.data->InsertS(obj->info->class_id)->SetRef(dia);
  }
  else
  {
    dia = ref->GetRef();
  }
  if( !dia )
    return 0;

  E15_Value * o = dia->InsertS("output");
  E15_Value * item = o->InsertAt(-1);
  item->SetSS("name",obj->name.c_str());
  item->SetSI("type",obj->param);

  return 0;
}

void Init_Dia_Config();

void e15_stream_print(E15_Stream *fs,const char *fmt ,...)
{
  va_list ap;
  va_start(ap,fmt);
  fs->PrintfV(fmt,ap);
  va_end(ap);
}

int func_for_dia_sort(DiaConfig_Item * a , DiaConfig_Item * b ,void * )
{
  if( a->parent && b->parent )
  {
    if( a->parent->index != b->parent->index )
      return a->parent->index - b->parent->index;
  }
  int ret = a->info->index - b->info->index;
  if( ret != 0 )
    return ret;
  
  ret = strcmp(a->name.c_str(),b->name.c_str() );
  if( ret != 0 )
    return ret;

  ret = a->param - b->param;

  return ret;
}

void do_DiaConfig (GtkButton *button,gpointer   user_data)
{
  GtkWidget *content_area;
  GtkWidget *dialog;
  GtkWidget *vbox;

  GtkWidget *sw;
  GtkTreeView *tree;

  gint response;

  g_modules.is_dia_modify = 0;
  dialog = gtk_dialog_new_with_buttons ("图形指标配置",
                                        NULL,//(GtkWindow*)g_app_win,
                                        (GtkDialogFlags)(GTK_DIALOG_MODAL| GTK_DIALOG_DESTROY_WITH_PARENT),
                                        "_更新",
                                        GTK_RESPONSE_OK,
                                        "_取消",
                                        GTK_RESPONSE_CANCEL,
                                        NULL);

  content_area = gtk_dialog_get_content_area (GTK_DIALOG (dialog));

  vbox = gtk_box_new (GTK_ORIENTATION_HORIZONTAL, 0);
  gtk_box_set_spacing( (GtkBox* )vbox,10);

  gtk_container_set_border_width (GTK_CONTAINER (vbox), 10);
  gtk_box_pack_start (GTK_BOX (content_area), vbox, FALSE, FALSE, 0);

  tree = 0;
  sw = Create_DiaMainView(tree);
  gtk_box_pack_start (GTK_BOX (vbox), sw, TRUE, TRUE, 0);
  gtk_widget_set_size_request(sw,300,400);

  tree = 0;
  sw = Create_DiaChildView(tree);
  gtk_box_pack_start (GTK_BOX (vbox), sw, TRUE, TRUE, 0);
  gtk_widget_set_size_request(sw,300,400);

  gtk_widget_show_all (vbox);
  response = gtk_dialog_run (GTK_DIALOG (dialog));

  do
  {
    if( !g_modules.is_dia_modify )
      break;
    if (response == GTK_RESPONSE_OK)
    {
      //生成新的配置
      dia_config_params conf;

      E15_Value * v = conf.v.InsertS("plugin");
      conf.plugin.data = v->InsertS("data");
      conf.plugin.tag = v->InsertS("tag");

      v = conf.v.InsertS("dia");
      conf.dia.data = v->InsertS("data");
      conf.dia.tag = v->InsertS("tag");

      conf.ref.data = conf.ref.v.InsertS("data");
      conf.ref.tag = conf.ref.v.InsertS("tag");

      g_modules.backtest.dia_data->QSort( (int (*)(E15_Object * , E15_Object * ,void * ))func_for_dia_sort ,0 );
      g_modules.backtest.dia_tag->QSort( (int (*)(E15_Object * , E15_Object * ,void * ))func_for_dia_sort ,0 );

      g_modules.backtest.dia_data->each( (int (*)(E15_Object *,void *))dia_config_build_data,&conf);
      g_modules.backtest.dia_tag->each( (int (*)(E15_Object *,void *))dia_config_build_tag,&conf);

	    g_modules.backtest.dia = conf.v;
      g_modules.backtest.dia_json.Reset();
      conf.v.Json_encode(&g_modules.backtest.dia_json);
      //conf.v.Print();
      //写入文件
      E15_Stream fs;
      fs.Open("../ini/dia.json",E15_F_READWRITE|E15_F_CREATE|E15_F_TRUNC|E15_F_BIN,00640);
      conf.v.Echo( (void (*)(void *,const char * ,...))e15_stream_print,&fs,0);
    }
    else
    { //恢复数据
      Init_Dia_Config();
    }
  } while (0);

  gtk_widget_destroy (dialog);
}

dia_class_info * dia_class_by_id(dia_class_info * info,const char * id)
{
  for (int i = 0; info[i].class_id; i++)
  {
    if( strcmp(info[i].class_id,id) == 0)
      return &info[i];
  }
  return 0;
}

int init_add_dia(const char * cls,const char  * name,long param,dia_class_info *parent)
{
  dia_class_info * info = 0;
  if( parent )
  {
    info = dia_class_by_id(dia_attach,cls);
  }
  else
    info = dia_class_by_id(dia_type,cls);

  if( !info )
    return 0;

  DiaConfig_Item * qi = new DiaConfig_Item;
  qi->info = info;
  qi->parent = parent;
  qi->name = name;
  qi->param = param;

  if( parent )
  {
    g_modules.backtest.dia_tag->PutTail(qi);
  }
  else
    g_modules.backtest.dia_data->PutTail(qi);

  return 0;
}

void handle_dia_items(E15_Value * data,int is_tag)
{
  if( !data )
    return;
  const char * cls;
  const char * name;
  long param;
  E15_Value * o;

  E15_Value * item = data->First(0);
  dia_class_info * parent = 0;
  while( item )
  {
    do
    {
      cls = item->BytesS("class",0);
      if( !cls )
        break;
      o = item->ValueS("output");
      if( !o )
        break;
      if( is_tag )
      {
        const char * i_cls = item->BytesS("input.class",0);
        if( !i_cls )
          break;
        parent = dia_class_by_id(dia_type,i_cls);
        if( !parent )
          break;
      }
      else
        parent = 0;

      E15_Value * oi = o->First(0);
      while( oi )
      {
        name = oi->BytesS("name",0);
        param = oi->BaseS("type");

        if( name )
        {
          init_add_dia(cls,name,param,parent);
        }
        oi = o->Next(0);
      }
    } while (0);
    item = data->Next(0);
  }

}

void Init_Dia_Config()
{
  E15_Value * v = g_modules.backtest.dia.ValueS("dia");
  if( !v )
    return;
  E15_Value * items = v->ValueS("data");
  handle_dia_items(items,0);
  items = v->ValueS("tag");
  handle_dia_items(items,1);
}