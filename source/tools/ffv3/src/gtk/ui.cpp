#include <gtk/gtk.h>

#include "E15_string.h"
#include "E15_system.h"
#include "E15_ini.h"
#include "E15_debug.h"
#include "E15_value.h"

#include "callback_obj.h"
#include "ui.h"
#include "gtk_draw.h"
#include "modules.h"

class UI_Handler : public E15_DispatchHandler
{
public:
    UI_Handler();
    virtual ~UI_Handler();

    virtual long OnMessage(E15_Msg * msg) ;
    virtual void Notify();
};


UI_Handler::UI_Handler()
{

}

UI_Handler::~UI_Handler()
{

}

void view_msg_printf(int level,E15_String * s);
void insert_contract_data(E15_InstrumentCache * cache);

int reinit_dia(E15_Object * obj,void * param);
void do_auto_expand_after_filter();

class BacktestPosItem;
void ui_do_insert_pos(BacktestPosItem * pos);
void ui_do_update_pos(BacktestPosItem * pos);

int init_flag = 0;

extern GtkWidget * g_app_win;

extern GtkButton * g_test_ctrl_button;
extern GtkButton * g_pause_ctrl_button;

long UI_Handler::OnMessage(E15_Msg * msg)
{
	DiaWndCallbackData * cbdata;
	switch( msg->msg )
	{
	case E15_UI_Message_InstrumentList:
		insert_contract_data( (E15_InstrumentCache *)msg->ptr);
		init_flag |= 1;
		break;
	case E15_UI_Message_DepthDrawOk:
	case E15_UI_Message_DiaDrawOk:
	{
		DiaDrawReturn * evt = (DiaDrawReturn*)msg->ptr;
		cbdata = (DiaWndCallbackData*)evt->cbdata;
		if( cbdata->widget->image->engine->IsBind())
		{
			cbdata->widget->image->DrawBegin();
			cbdata->widget->image->engine->Copy( evt->img->engine,0,cbdata->h_pos);
			cbdata->widget->image->DrawFinish();
		}
		g_modules.draw->SetImage(msg->receiver, evt->img);
		gtk_widget_queue_draw((GtkWidget *)cbdata->widget->draw);
	}
		break;
	case E15_UI_Message_MouseInfo:
	{
		MouseInfoCallbackData * md = (MouseInfoCallbackData *)msg->o;
		cbdata = (DiaWndCallbackData*)md->cbdata;
		cbdata->widget->mouse.focus_x = md->x;
		cbdata->widget->mouse.focus_y = md->y + cbdata->h_pos;
		*cbdata->widget->mouse.info = md->price;

		gtk_widget_queue_draw((GtkWidget *)cbdata->widget->draw);
	}
		break;
	case E15_UI_Message_Printf:
		view_msg_printf(msg->submsg,(E15_String *)msg->params);
		break;
	case E15_UI_Message_DiaConfigOk:
		//所有图进行修改
		g_modules.ui_draw->each(reinit_dia,0);
		init_flag |= 2;

		break;
	case E15_UI_Message_UpdateTestButton:
		if( msg->submsg )
			gtk_button_set_label(g_test_ctrl_button,"启动");
		else
			gtk_button_set_label(g_test_ctrl_button,"停止");
		
		break;
	case E15_UI_Message_UpdatePauseButton:
		if( msg->submsg )
			gtk_button_set_label(g_pause_ctrl_button,"继续");
		else
			gtk_button_set_label(g_pause_ctrl_button,"暂停");
		break;
	case E15_UI_Message_TestFinish:
	{
		gtk_button_set_label(g_test_ctrl_button,"启动");
		gtk_button_set_label(g_pause_ctrl_button,"暂停");
	}
		break;
	case E15_UI_Message_PosView:
		if( msg->submsg == 1 )
		{
			ui_do_insert_pos((BacktestPosItem *)msg->o);
		}
		else if( msg->submsg == 2 )
		{
			ui_do_update_pos((BacktestPosItem *)msg->o);
		}
		break;
	default:
		break;
	}
	return 1;
}

gboolean ui_msg_handler(E15_Dispatch * dispatch)
{
	if( !dispatch)
		return FALSE;
	do
	{
		if( dispatch->TryMsg(0) <= 0 )
			break;
	} while (1);	
    return FALSE; //只执行一次
}


UI_Handler * g_ui_handler = 0;
int ui_loop_ok = 0;

void UI_Handler::Notify()
{
	if( !g_modules.ui_loop )
		return;
	if( !ui_loop_ok )
		return ;		
	//g_main_context_invoke(NULL,( GSourceFunc)ui_msg_handler,g_modules.ui_loop);
	g_idle_add( (GSourceFunc)ui_msg_handler,g_modules.ui_loop);
}

gboolean ui_thd_start(E15_Dispatch * dispatch)
{
	g_ui_handler = new UI_Handler;
	unsigned long gtk_thd_id = E15_SystemApi::CurrentThreadId();
	printf("gtk_thd_id = %lu\n",gtk_thd_id);
	g_modules.ui_loop->Start(g_ui_handler,  gtk_thd_id ,"gtk_main");
	ui_loop_ok = 1;
	return FALSE;
}

void E15_UI_Start()
{
	g_main_context_invoke(NULL,( GSourceFunc)ui_thd_start,0);
}

void E15_UI_Stop()
{
	ui_loop_ok = 0;
	g_modules.ui_loop->Stop();
	delete g_ui_handler;
	g_ui_handler = 0;
}
