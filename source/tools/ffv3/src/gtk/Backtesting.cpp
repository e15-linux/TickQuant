#include <stdlib.h>
#include <gtk/gtk.h>
#include "E15_string.h"
#include "E15_debug.h"

#include "modules.h"
#include "modules_msg.h"
#include "callback_obj.h"
#include "E15_tree_view.h"

struct BacktestingUI_Obj
{
  GtkEntry* depth_path;
  GtkEntry* strategy_path;
  GtkEntry* ins;
  GtkEntry* day_begin;
  GtkEntry* day_end;
  GtkEntry* speed;
  DiaGroupMgr * dia;
  //回测用单独的dia和draw
  DiaModule 			*dia_backtest;			//技术数据处理模块
	DiaTriger				*dia_triger;	//

	DrawDiaModule * 		draw;
	DrawDiaCallback * 	draw_callback;

  //测试用的策略
  unsigned int 			strategy_id;
	DiaTypeMap 				*driver;
	E15_StrategyModule 		*strategy;	//策略执行模块
};

BacktestingUI_Obj g_backtest_obj;

void do_ins_activated(E15_TreeViewInfo * app_data,GtkTreeIter *iter) //GtkTreeView *tree_view,GtkTreeModel *model,GtkTreeIter *iter
{
	GtkTreeIter child_iter;
	if (gtk_tree_model_iter_children(app_data->filter_model, &child_iter, iter))
	{
		return ;//当有子节点，代表目前选中的是品种而非合约
	}

	gchar *id;
	gtk_tree_model_get(app_data->filter_model, iter, ID_COLUMN, &id, -1);

	gtk_entry_set_text(GTK_ENTRY(g_backtest_obj.ins), id);
	g_free(id);

	gtk_tree_model_get(app_data->filter_model, iter, DAY1_COLUMN, &g_modules.backtest.day_begin, -1);
	gtk_tree_model_get(app_data->filter_model, iter, DAY2_COLUMN, &g_modules.backtest.day_end, -1);

	E15_String s;
	s.Sprintf("%u",g_modules.backtest.day_begin);
	gtk_entry_set_text(GTK_ENTRY(g_backtest_obj.day_begin), s.c_str());

	s.Sprintf("%u",g_modules.backtest.day_end);
	gtk_entry_set_text(GTK_ENTRY(g_backtest_obj.day_end), s.c_str());
}

typedef struct Entry_Data_Callback Entry_Data_Callback;
typedef GtkWidget * (*CreateEntryPopverView)(GtkEntry *entry);
typedef void (*EntryIconCallback)(GtkEntry *entry,GtkEntryIconPosition  icon_pos,GdkEvent *event,GtkWidget *popover);
typedef void (*EntryIconCallback2)(GtkEntry *entry,GtkEntryIconPosition  icon_pos,GdkEvent *event,Entry_Data_Callback * user_data);

struct Entry_Data_Callback
{
  void * obj;
  const char * init_data;
  const char * file_chooser_root;
  const char * tips;
  const char * icon_name;
  int width;
  EntryIconCallback popover_click_func;
  EntryIconCallback2 popover_click_func2;
  CreateEntryPopverView popover_create_func;
  GtkWidget *popover;
  void (*on_change)(Entry_Data_Callback * data,const char * folder_name);
};

static void day_selected_cb (GtkCalendar *calendar,gpointer     user_data)
{
    guint y,m,d;
    gtk_calendar_get_date (calendar,&y,&m,&d);

    E15_String ymd;
    ymd.Sprintf("%u%02u%02u",y,m+1,d);
    GtkEntry * entry = (GtkEntry *)user_data;
    GtkEntryBuffer *eb =  gtk_entry_get_buffer (entry);
    gtk_entry_buffer_set_text(eb,ymd.c_str(),ymd.Length());

    E15_Debug::Printf(0,"%s\n",ymd.c_str());
    
}

static void popover_icon_press_cb (GtkEntry             *entry,
                     GtkEntryIconPosition  icon_pos,
                     GdkEvent             *event,
                     GtkWidget *popover)
{
  if( g_modules.backtest.state )
    return;

  cairo_rectangle_int_t rect;

  gtk_entry_get_icon_area (entry, icon_pos, &rect);
  gtk_popover_set_pointing_to (GTK_POPOVER (popover), &rect);
  gtk_widget_show_all (popover);
}

static void entry_icon_path_select (GtkEntry             *entry,
                     GtkEntryIconPosition  icon_pos,
                     GdkEvent             *event,
                     Entry_Data_Callback * p)
{
  if( g_modules.backtest.state )
    return;
  GtkWidget *dialog;
  dialog = gtk_file_chooser_dialog_new("选择目录",
                                        NULL,
                                        GTK_FILE_CHOOSER_ACTION_SELECT_FOLDER,
                                        "_取消", GTK_RESPONSE_CANCEL,
                                        "_选择", GTK_RESPONSE_ACCEPT,
                                        NULL);
  gtk_window_set_default_size(GTK_WINDOW(dialog), 200, 150);
  gtk_widget_set_size_request(dialog, 200, 150); // 请求最小大小

  if( p->init_data )
    gtk_file_chooser_set_current_folder(GTK_FILE_CHOOSER(dialog), p->init_data);
  else if( p->file_chooser_root)
    gtk_file_chooser_set_current_folder(GTK_FILE_CHOOSER(dialog), p->file_chooser_root);
  
  if (gtk_dialog_run(GTK_DIALOG(dialog)) == GTK_RESPONSE_ACCEPT)
  {
      char *folder_name;
      folder_name = gtk_file_chooser_get_filename(GTK_FILE_CHOOSER(dialog));
      printf("gtk_entry_set_text %s\n",folder_name);
      gtk_entry_set_text(entry,folder_name);
      if( p->on_change )
      {
        p->on_change(p,folder_name);
      }
      g_free(folder_name);
  }

  gtk_widget_destroy(dialog);
}

DiaGroupMgr * Create_Diagram_ListView(int cnt);

GtkWidget * Create_Diagram_InfoView();


GtkWidget * Create_Backtesting()
{
  GtkWidget *paned_h = gtk_paned_new (GTK_ORIENTATION_HORIZONTAL);

  g_backtest_obj.dia = Create_Diagram_ListView(3);
  g_modules.GrpInfo = g_backtest_obj.dia->GrpInfo;
	gtk_paned_pack2 ((GtkPaned*)paned_h, (GtkWidget *)g_backtest_obj.dia->view, true, false);

  return paned_h;
}

typedef void  (*ButtonCallback)(GtkButton *button, void * data);

GtkWidget * CreateEntryPopver_DayView(GtkEntry *entry)
{
  GtkWidget *calendar = (GtkWidget *)gtk_calendar_new();
  g_signal_connect ( (GtkWidget *)calendar, "day-selected-double-click",G_CALLBACK (day_selected_cb), entry);
  return calendar;
}

//const char * tips,const char * icon_name,int width,EntryIconCallback func,CreateEntryPopverView poper_func,

GtkWidget * Create_IconEntry(GtkWidget * box,Entry_Data_Callback * p)
{
    GtkEntry* entry = (GtkEntry*)gtk_entry_new();
    //gtk_widget_set_hexpand((GtkWidget *)entry, false); 
    gtk_widget_set_margin_top ((GtkWidget *)entry, 0);
    gtk_widget_set_margin_bottom ((GtkWidget *)entry, 0);

    if( p->tips )
    {
      gtk_entry_set_placeholder_text (entry,p->tips);
      gtk_widget_set_tooltip_text((GtkWidget *)entry, p->tips );
    }

    if( p->icon_name)
      gtk_entry_set_icon_from_icon_name (GTK_ENTRY (entry),GTK_ENTRY_ICON_PRIMARY, p->icon_name);

    do
    {
      if( !p->popover_click_func && !p->popover_click_func2 )
        break;
      if( !p->popover_create_func )
        break;
      GtkWidget * popover_view = p->popover_create_func(entry);
      if( !popover_view )
      {
        break;
      }
      p->popover = gtk_popover_new( (GtkWidget *)entry);

      gtk_popover_set_position (GTK_POPOVER (p->popover), GTK_POS_BOTTOM);
      gtk_container_add (GTK_CONTAINER (p->popover), popover_view);
    } while (0);

    if( p->popover_click_func2 )
    {
      g_signal_connect (entry, "icon-press",G_CALLBACK (p->popover_click_func2), p);
    }
    else
    {
      g_signal_connect (entry, "icon-press",G_CALLBACK (p->popover_click_func), p->popover);
    }
    
    
    gtk_widget_set_hexpand((GtkWidget *)entry, FALSE);

    gtk_container_add (GTK_CONTAINER (box),  (GtkWidget *)entry);
    //gtk_box_pack_start(GTK_BOX(box), (GtkWidget *)entry, TRUE, TRUE, 0);
    if( p->width > 0 )
    {
      gtk_entry_set_max_width_chars(entry, 10);
      gtk_widget_set_size_request((GtkWidget *)entry, p->width, -1);
    }
    if( p->init_data )
    {
      gtk_entry_set_text(GTK_ENTRY(entry), p->init_data);
    }
    return (GtkWidget *)entry;
}

GtkWidget * Create_IconButton(GtkWidget * box,const char * name,ButtonCallback func,void * cbdata)
{
  GtkWidget *button = gtk_button_new_with_label(name);
  gtk_widget_set_margin_top (button, 0);
  gtk_widget_set_margin_bottom (button, 0);
  gtk_container_add (GTK_CONTAINER (box),  button);
  if( func )
  {
    g_signal_connect (G_OBJECT (button), "clicked",G_CALLBACK (func), cbdata);
  }
  return button;
}


GtkWidget * Create_Contract_Listview();

GtkWidget * g_contract_win = 0;
GtkWidget * CreateEntryPopver_InsView(GtkEntry *entry)
{
  if( !g_contract_win )
    g_contract_win = Create_Contract_Listview();

  gtk_widget_set_size_request(g_contract_win,400,500);
  return g_contract_win;
}

void  ButtonCallback_StartStop(GtkButton *button, void * data)
{
  //获取参数
  //speed,ins,day1,day2,strategy path
  E15_String s;
	g_modules.backtest.ins = gtk_entry_get_text(g_backtest_obj.ins);
  g_modules.backtest.ins.Trim();

  s = gtk_entry_get_text(g_backtest_obj.speed);
  s.Trim();
  g_modules.backtest.speed = s.ToInt();

  s = gtk_entry_get_text(g_backtest_obj.day_begin);
  s.Trim();
  g_modules.backtest.day_begin = s.ToInt();

  s = gtk_entry_get_text(g_backtest_obj.day_end);
  s.Trim();
  g_modules.backtest.day_end = s.ToInt();

  g_modules.path.strategy = gtk_entry_get_text(g_backtest_obj.strategy_path);
  g_modules.path.strategy.Trim();

  g_modules.dispatch->Push(0,0,Modules_Msg_User_TestCtrl,g_modules.backtest.speed,0,0);
}

void  ButtonCallback_PauseResume(GtkButton *button, void * data)
{
  g_modules.dispatch->Push(0,0,Modules_Msg_User_PauseResume,0,0,0);
}

GtkButton * g_test_ctrl_button = 0;
GtkButton * g_pause_ctrl_button = 0;

void do_DiaConfig (GtkButton *button,gpointer   user_data);
void  ButtonCallback_DiaConfig(GtkButton *button, void * data)
{
  if( g_modules.backtest.state )
    return;
  do_DiaConfig (button, data);
}


// void on_ins_changed(GtkEntry *entry, void *)
// {
//   const gchar *search_text_raw = gtk_entry_get_text(entry);
// 	g_modules.backtest.ins = search_text_raw;
//   g_modules.backtest.ins.Trim();
// }

// void on_number_changed(GtkEntry *entry, unsigned int * number)
// {
//   const gchar *search_text_raw = gtk_entry_get_text(entry);
//   *number = atol(search_text_raw);
// }

static void speed_icon_press_cb (GtkEntry             *entry,
  GtkEntryIconPosition  icon_pos,
  GdkEvent             *event,
  GtkWidget *popover)
{
  E15_String s;
	g_modules.backtest.ins = gtk_entry_get_text(g_backtest_obj.ins);
  g_modules.backtest.ins.Trim();

  s = gtk_entry_get_text(g_backtest_obj.speed);
  s.Trim();

  g_modules.backtest.speed = s.ToInt();
  g_modules.dispatch->Push(0,0,Modules_Msg_User_SetSpeed,g_modules.backtest.speed,0,0);
}

static Entry_Data_Callback strategy_path_cb = {0};
static Entry_Data_Callback depth_path_cb = {0};

void on_depth_path_change(Entry_Data_Callback * data,const char * folder_name)
{
  g_modules.path.depth = folder_name;
  g_modules.dispatch->Push(0,0,Modules_Msg_User_LoadDepthDB,0,0,0);
}

GtkWidget * Create_Header_Tools()
{
  GtkWidget * hbox = gtk_box_new (GTK_ORIENTATION_HORIZONTAL, 0);
  
  gtk_widget_set_size_request(hbox, -1, 20);
  gtk_widget_set_margin_top (hbox, 0);
  gtk_widget_set_margin_bottom (hbox, 0);

  gtk_box_set_spacing( (GtkBox* )hbox,6);
  
  GtkWidget * label = gtk_label_new_with_mnemonic("策略测试");
  gtk_widget_set_margin_top (label, 0);
  gtk_widget_set_margin_bottom (label, 0);
  gtk_container_add (GTK_CONTAINER (hbox),  label);

  g_test_ctrl_button = (GtkButton*)Create_IconButton(hbox,"启动",ButtonCallback_StartStop,0);
  

  Entry_Data_Callback entry_cb = {0};

  E15_String s;
  s.Sprintf("%u",g_modules.backtest.speed);

  entry_cb.popover_click_func = speed_icon_press_cb;
  entry_cb.tips = "速度";
  entry_cb.icon_name = "selection-mode-symbolic";
  entry_cb.width = 20;
  entry_cb.init_data = s.c_str();

  g_backtest_obj.speed = (GtkEntry*)Create_IconEntry(hbox,&entry_cb);
  g_pause_ctrl_button = (GtkButton*)Create_IconButton(hbox,"暂停",ButtonCallback_PauseResume,0);

  entry_cb.popover_click_func = popover_icon_press_cb;
  entry_cb.popover_create_func = CreateEntryPopver_InsView;
  entry_cb.tips = "合约";
  entry_cb.icon_name = "tools-check-spelling-symbolic";
  entry_cb.width = 30;
  entry_cb.init_data = 0;
  if( g_modules.backtest.ins.Length() > 0 )
    entry_cb.init_data = g_modules.backtest.ins.c_str();


  g_backtest_obj.ins = (GtkEntry*)Create_IconEntry(hbox,&entry_cb); 

  entry_cb.popover_click_func = popover_icon_press_cb;
  entry_cb.popover_create_func = CreateEntryPopver_DayView;
  entry_cb.tips = "开始日期";
  entry_cb.icon_name = "x-office-calendar";
  entry_cb.width = 20;
  entry_cb.init_data = 0;

  if( g_modules.backtest.day_begin > 0 )
  {
    s.Sprintf("%u",g_modules.backtest.day_begin);
    entry_cb.init_data = s.c_str();
  }
  g_backtest_obj.day_begin = (GtkEntry*)Create_IconEntry(hbox,&entry_cb);

  entry_cb.popover_click_func = popover_icon_press_cb;
  entry_cb.popover_create_func = CreateEntryPopver_DayView;
  entry_cb.tips = "截止日期";
  entry_cb.icon_name = "x-office-calendar";
  entry_cb.width = 20;
  entry_cb.init_data = 0;

  if( g_modules.backtest.day_end > 0 )
  {
    s.Sprintf("%u",g_modules.backtest.day_end);
    entry_cb.init_data = s.c_str();
  }
  g_backtest_obj.day_end = (GtkEntry*)Create_IconEntry(hbox,&entry_cb);


  strategy_path_cb.init_data = 0;
  strategy_path_cb.file_chooser_root = "../strategy/";
  if( g_modules.path.strategy.Length() > 0 )
    strategy_path_cb.init_data = g_modules.path.strategy.c_str();

  strategy_path_cb.popover_click_func2 = entry_icon_path_select;
  strategy_path_cb.tips = "策略路径";
  strategy_path_cb.icon_name = "folder";
  strategy_path_cb.width = 50;
  g_backtest_obj.strategy_path = (GtkEntry*)Create_IconEntry (hbox,&strategy_path_cb);

  depth_path_cb.init_data = 0;
  depth_path_cb.file_chooser_root = "../depth/";
  if( g_modules.path.depth.Length() > 0 )
    depth_path_cb.init_data = g_modules.path.depth.c_str();

  depth_path_cb.popover_click_func2 = entry_icon_path_select;
  depth_path_cb.tips = "Tick数据路径";
  depth_path_cb.icon_name = "folder";
  depth_path_cb.width = 50;
  depth_path_cb.on_change = on_depth_path_change;
  g_backtest_obj.depth_path = (GtkEntry*)Create_IconEntry (hbox,&depth_path_cb);

  Create_IconButton(hbox,"数据格式",ButtonCallback_DiaConfig,0);
  
  return hbox;
}


extern GtkWidget * g_app_win;

void do_msg_box(const char * fmt,...)
{
  return;
  E15_String s;
  va_list ap;
  va_start(ap,fmt);
  s.SprintfV(fmt,ap);
  va_end(ap);

  GtkWidget *dialog = 0;
      
  dialog = gtk_message_dialog_new (GTK_WINDOW (g_app_win),
                  (GtkDialogFlags)(GTK_DIALOG_MODAL | GTK_DIALOG_DESTROY_WITH_PARENT),
                  GTK_MESSAGE_INFO,
                  GTK_BUTTONS_OK,
                  s.c_str());
  gtk_dialog_run (GTK_DIALOG (dialog));
  gtk_widget_destroy (dialog);
}