#include <gtk/gtk.h>
#include <string.h>

#include "E15_system.h"
#include "E15_ini.h"
#include "E15_debug.h"

#include "modules.h"
#include "gtk_draw.h"
#include "callback_obj.h"

void do_ins_change(DiaCallbackGroup * cbdata,const char * id);
// int do_add_tags(DiaType * dt,DiaType * parent,void * p);

int reinit_dia(E15_Object * obj,void * p)
{
	((DiaGroupMgr*)obj)->ReInitDia((E15_QIF_Instrument*)p);
	// //do_ins_change(&g_modules.GrpInfo->grp ,ins->nick_id);
	// do_ins_change(&((DiaGroupMgr*)obj)->GrpInfo->grp,((E15_QIF_Instrument *)p)->nick_id);
	// if( ((DiaGroupMgr*)obj)->GrpInfo->grp.dt )
	// 	g_modules.dia_conf.Each(((DiaGroupMgr*)obj)->GrpInfo->grp.dt->type_index,do_add_tags,&g_modules.GrpInfo->grp);
	return 0;
}

DiaGroupMgr::DiaGroupMgr()
{
	int i;
	focus_index = 0;

	GrpInfo = 0;
	grp_cnt = 0;

	memset(&info_widget,0,sizeof(DiaWidgetInfo));
	info_widget.mouse.info = new E15_String;
	info_widget.image = new E15_DrawImage;
	info_widget.view.scale = 1;

	info_cbdata = new DiaWndCallbackData;
	info_cbdata->widget = &info_widget;

	view = 0;
}

DiaGroupMgr::~DiaGroupMgr()
{
	int i;
	delete info_widget.image;
	delete info_cbdata;

	for (i = 0; i < grp_cnt; i++)
	{
		Delete_DiaWndCallbackData(GrpInfo[i].grp.main_view);
		delete GrpInfo[i].grp.sub_view;
		delete GrpInfo[i].widget.image;
		delete GrpInfo[i].widget.mouse.info ;
		g_modules.draw->DeleteItem(&GrpInfo[i].grp.data_id);
	}
}

void DiaGroupMgr::Init(int cnt)
{
	if( grp_cnt > 0 )
		return ;
	grp_cnt = cnt;
	GrpInfo = new DiaGroupInfo[cnt];

	int i;
	for (i = 0; i < cnt; i++)
	{
		memset(&GrpInfo[i].widget,0,sizeof(DiaWidgetInfo));

		GrpInfo[i].widget.mouse.info = new E15_String;
		GrpInfo[i].widget.image = new E15_DrawImage;
		GrpInfo[i].widget.view.scale = 1;
		GrpInfo[i].grp.ins = 0;
		GrpInfo[i].grp.owner = this;
		GrpInfo[i].grp.dt = 0;
		GrpInfo[i].grp.index = i;
		GrpInfo[i].grp.zoom_in_out = 0;

		GrpInfo[i].grp.mouse_view = 0;
		GrpInfo[i].grp.widget = &GrpInfo[i].widget;
		GrpInfo[i].grp.main_view = 0;
		GrpInfo[i].grp.sub_view = new E15_Queue(0,0);
	}
	doInit();
}

GtkWidget * CreateDiaView( DiaCallbackGroup * grp) ;

int do_add_tags(DiaType * dt,DiaType * parent,void * p);

void DiaGroupMgr::ReInitDia(E15_QIF_Instrument * ins)
{
	int i;
	for (i = 0; i < grp_cnt; i++)
	{
		GrpInfo[i].grp.dt = g_modules.dia_conf.Peek(i+1, 0);
		g_modules.draw->SetData(&GrpInfo[i].grp.data_id,GrpInfo[i].grp.dt);

		if( GrpInfo[i].grp.dt )
		{
			g_modules.dia_conf.Each(GrpInfo[i].grp.dt->type_index,do_add_tags,&GrpInfo[i].grp);
		}
		if (ins )
			do_ins_change(&GrpInfo[i].grp ,ins->nick_id);
		else
			do_ins_change(&GrpInfo[i].grp ,"");
	}
}


gboolean  draw_callback_info(GtkWidget *widget, cairo_t *cr, DiaWndCallbackData * cbdata);

GtkWidget * Create_Info_tips(GtkWidget * draw_info);

void DiaGroupMgr::doInit()
{
	int i;
	GtkWidget * frm;
	GtkWidget * grid;

	GtkWidget * draw_info = gtk_drawing_area_new();
	info_widget.draw = draw_info;
	g_signal_connect(G_OBJECT(info_widget.draw), "draw", G_CALLBACK(draw_callback_info), info_cbdata);
	g_modules.draw->CreateDia(info_cbdata,&info_cbdata->draw_id, info_cbdata->drawing, 0,Dia_Type_Focus);
	gtk_widget_set_size_request (draw_info,300,600);

	GtkWidget * info_wnd = Create_Info_tips( draw_info);

	grid = gtk_grid_new();
	view = grid;

	gtk_grid_set_row_homogeneous((GtkGrid *)grid,true);
	gtk_grid_set_column_homogeneous((GtkGrid *)grid,true);

	for( i=0; i<= grp_cnt/3 ;i++ )
	{
		gtk_grid_insert_row ((GtkGrid *)grid,i);
	}
	
	for( i=0; i< grp_cnt/3; i++ )
	{
		gtk_grid_insert_column ((GtkGrid *)grid,i);
	}

	for (i = 0; i < grp_cnt; i++)
	{
		frm = CreateDiaView( &GrpInfo[i].grp);
		int row = i / 3;
		int col = i % 3;
		gtk_grid_attach( (GtkGrid *)grid,frm,row,col,1,1);	
	}
	g_modules.draw->SetData(&info_cbdata->draw_id,&GrpInfo[0].grp.data_id);
}



void Delete_DiaGroupMgr( DiaGroupMgr * gr )
{
	delete gr;
}

DiaGroupMgr * g_grp = 0;

DiaGroupMgr * Create_Diagram_ListView(int cnt)
{
	DiaGroupMgr * gr = new DiaGroupMgr;
	gr->Init(cnt);
	g_object_set_data_full(G_OBJECT(gr->view), "dia_grp", gr, (void (*)(void *))Delete_DiaGroupMgr);
	g_modules.ui_draw->PutTail(gr);

	g_grp = gr;
	return gr;
}

void replace_view_data_index(const char * id,int index,int data_type,int data_level,int zoom)
{
	if( !g_grp )
		return ;
	if( index > 8 )
		return;

	E15_QIF_Instrument * ins = g_modules.cache->PeekInstrument(id);
	if( !ins )
		return;

	DiaCallbackGroup * focus = &g_grp->GrpInfo[index].grp;
	do_ins_change(focus,ins->nick_id);
}


void DiagramMaxMin(DiaCallbackGroup *cbdata)
{
	int i;
	if (cbdata->zoom_in_out) //放大
	{
		for (i = 0; i < cbdata->owner->grp_cnt; i++)
		{
			if (i == cbdata->index)
				continue;
			g_modules.draw->ShowHide(&cbdata->owner->GrpInfo[i].grp.data_id,0);
			gtk_widget_hide((GtkWidget*)cbdata->owner->GrpInfo[i].grp.widget->frame);
		}
		return;
	}

	for (i = 0; i < cbdata->owner->grp_cnt; i++)
	{
		if (i == cbdata->index)
			continue;
		g_modules.draw->ShowHide(&cbdata->owner->GrpInfo[i].grp.data_id,1);
		gtk_widget_show( (GtkWidget*)cbdata->owner->GrpInfo[i].grp.widget->frame);
	}
}
