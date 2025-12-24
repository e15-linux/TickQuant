#include <string.h>

#include "draw_depth.h"
#include "depth_header.h"
#include "draw_obj.h"


int Cols_Pad = 20;
int Rows_Pad = 16;
int Icons_Pad = 20;

DiaDrawDepth::DiaDrawDepth()
{
	view = 0;
	m_group_list = new E15_Queue(0,0);
	m_cols = new E15_Queue(0,0);
	ref_list = new E15_Queue(0,0);
	group = 0;

	InitDiaHeadFunc(&m_header);
	m_rows_page = 0;
	m_row_h = 20;
	Icons_Pad = m_row_h;
	info.font = 16;

	//第一列永远是合约
	E15_TreeItem * ti = m_header.PeekItem(0,"合约");
	header_ins_id = new DiaDepth_HeaderItem;
	DiaDepth_HeaderItem * item = header_ins_id;
	m_cols->PutTail(item);
	item->info = (header_func_map*)ti->user_obj;
	item->width = 0;//v->GetInt();
	item->max_chars = 0;//item->info->max_chars;
	item->max_width = 0;
	item->sort_type = 0;

	group_width = 0;

	font_adjust = 0;
}

DiaDrawDepth::~DiaDrawDepth()
{
	tree.Remove();
	delete m_cols;
	delete ref_list;
	delete m_group_list;
}

int DiaDrawDepth::GetType()
{
	return 1;//depth
}

int DiaDrawDepth::CheckDraw(DrawShareData * ds)
{
	if( view->hide )
		return 0;//当前隐藏
	if( !group )
		return 0; //未关联数据
	if( !group->rows_first)
		return 0;

	return 1;
}


void DiaDrawDepth::Reset()
{
	tree.Remove();
	m_group_list->RemoveAll();
	group = 0;
	view->info.w = 0;
	view->info.h = 0;
	view->info.scale = 1;
	view->update = 0;
	image = 0;
	group_width = 0;
	font_adjust = 0;
}

void DiaDrawDepth::Init(DrawShareData * ds)
{
	info.font = ds->font.depth.Size + font_adjust;
	if( info.font < 2 )
		info.font = 2;
	if( info.font > 1024 )
		info.font = 1024;

	int pad = info.font/4;
	if( pad > 20 )
		pad = 20;

	Rows_Pad = pad;
	Cols_Pad = pad;
	Icons_Pad = info.font ;

	m_row_h = info.font + Rows_Pad;
}

void DiaDrawDepth::SetDepthHeader(DrawShareData * ds,E15_Value * headers)
{
	E15_TreeItem * ti;
	int cols = headers->Count();
	//保证合约id作为第一列
	header_ins_id->Remove();
	m_cols->RemoveAll();
	m_cols->PutTail(header_ins_id);

	E15_Key * k;
	E15_Value * v;
	bind.cols_cnt = 0;
	int cols_index = 0;
	for(int i=0; i < cols;i++)
	{
		v = headers->At(i, &k);
		if( v->GetInt() == 0 )
			continue;

		ti = m_header.PeekItem(0,k->GetS());
		if( !ti )
			continue;

		if( header_ins_id->info == ti->user_obj)
			continue;//已经有合约id了，只保留1份

		bind.cols_width_auto[cols_index] = 0;
		cols_index++;
		DiaDepth_HeaderItem * item = new DiaDepth_HeaderItem;
		m_cols->PutTail(item);
		item->info = (header_func_map*)ti->user_obj;
		item->width = 0;//v->GetInt();
		item->max_chars = 0;//item->info->max_chars;
		item->max_width = 0;
		item->sort_type = 0;
	}

	bind.cols_cnt = m_cols->Count();
	view->force = 1;
}

void DiaDrawDepth::RelinkRef()
{
	E15_DepthDrawItem * row = 0;
	if( group && group->rows_first)
		row = group->rows_first;
	int index = 0;
	DiaDrawRef2 * ref = (DiaDrawRef2 * )ref_list->Head(0);

	while( ref )
	{
		if( row )
		{
			ref->ref->SetRow(row);
			row->ins->user_obj->depth_notify->PutTail(row->ref);
		}
		else
			ref->ref->Remove();

		index++;
		if( index < m_rows_page )
		{
			if( group )
				row = group->NextRow(row);
		}
		else
			row = 0;
		ref = (DiaDrawRef2 * )ref->Next();
	}
}

void DiaDrawDepth::AddGroup(DrawShareData * ds,const char * gn)
{
	E15_TreeItem * ti = tree.GetItem(0, gn );
	if( !ti )
		return ;
	if( ti->user_obj)
		return ;

	DepthDrawGroup  * g = new DepthDrawGroup;
	g->name = ti->Path();
	m_group_list->PutTail(g);
	ti->user_obj = g;
	if( group )
		return ;
	group = g;
	view->force = 1;

	if( image )
	{
		do_draw_set_font(ds,image->engine,info.font);
		int w = do_text_width_calc(image->engine, ds,gn) + Cols_Pad;
		if( w > group_width )
			group_width = w;//
	}
}

void DiaDrawDepth::DelGroup(const char * gn)
{
	E15_TreeItem * ti = tree.PeekItem(0, gn );
	if( !ti )
		return ;
	if( !ti->user_obj)
		return ;

	DepthDrawGroup  * g = (DepthDrawGroup  *)ti->user_obj;
	if( group == g )
	{
		group = 0;
		RelinkRef();
		view->force = 1;
	}

	tree.Remove(2, gn);
	delete g;
}

DepthDrawGroup * DiaDrawDepth::FindGroup(const char * gn)
{
	E15_TreeItem * ti = tree.PeekItem(0, gn );
	if( !ti )
		return 0;
	return (DepthDrawGroup  *)ti->user_obj;
}

void DiaDrawDepth::doChangeGroup(DepthDrawGroup *g)
{
	if( !g )
		return ;
	if( g == group )
		return ;

	if( group && group->sort_cols)
		group->sort_cols->sort_type = 0;

	if( g->sort_cols)
	{
		g->sort_cols->sort_type = g->sort_type;
	}
	group = g;
	view->force = 1;

	RelinkRef();

	bind.cols_width_auto[0] = 0;
	header_ins_id->max_width = 0;
	header_ins_id->max_chars = 0;
}

void DiaDrawDepth::SelectGroup(const char * gn)
{
	DepthDrawGroup * g = FindGroup(gn);
	if( !g )
		return ;
	doChangeGroup(g);

}

void DiaDrawDepth::AddIns(E15_InstrumentCache * cache,const char * gn,const char * ins_id)
{
	DepthDrawGroup * g = FindGroup(gn);
	if( !g )
		return ;
	if( !g->AddIns(cache, ins_id) )
		return ;
	if( g != group )
		return ;
	RelinkRef();
	view->force = 1;
}

void DiaDrawDepth::RemoveIns(E15_InstrumentCache * cache,const char * gn,const char * ins_id)
{
	DepthDrawGroup * g = FindGroup(gn);
	if( !g )
		return ;

	if( !g->RemoveIns(cache, ins_id) )
		return ;

	RelinkRef();
	view->force = 1;
}

void DiaDrawDepth::OnDominantChange(E15_QIF_Product * p)
{
	DepthDrawGroup * g = (DepthDrawGroup * )m_group_list->Head(0);
	while( g )
	{
		g->OnDominantChange(p);
		g = (DepthDrawGroup * )g->Next();
	}
}

void DiaDrawDepth::AddProduct(E15_InstrumentCache * cache,const char * gn,const char * product)
{
	DepthDrawGroup * g = FindGroup(gn);
	if( !g )
		return ;
	g->AddProduct(cache, product);
	if( g != group )
		return ;
	RelinkRef();
	view->force = 1;
}

void DiaDrawDepth::AddAllProduct(E15_InstrumentCache * cache,const char * gn)
{
	DepthDrawGroup * g = FindGroup(gn);
	if( !g )
		return ;
	g->AddAllProduct(cache);
	if( g != group )
		return ;
	RelinkRef();
	view->force = 1;
}

void DiaDrawDepth::AddExchangeProduct(E15_InstrumentCache * cache,const char * gn,const char * exchange)
{
	DepthDrawGroup * g = FindGroup(gn);
	if( !g )
		return ;
	g->AddExchangeProduct(cache, exchange);
	if( g != group )
		return ;
	RelinkRef();
	view->force = 1;
}

void DiaDrawDepth::AddArbitrage(E15_InstrumentCache * cache,const char * gn)
{
	DepthDrawGroup * g = FindGroup(gn);
	if( !g )
		return ;
	g->AddArbitrage(cache);
	if( g != group )
		return ;
	RelinkRef();
	view->force = 1;
}

void DiaDrawDepth::RemoveProduct(E15_InstrumentCache * cache,const char * gn,const char * id)
{
	DepthDrawGroup * g = FindGroup(gn);
	if( !g )
		return ;
	if( !g->RemoveProduct(cache, id) )
		return ;
	RelinkRef();
	view->force = 1;
}

void DiaDrawDepth::RemoveAll(E15_InstrumentCache * cache,const char * gn)
{
	DepthDrawGroup * g = FindGroup(gn);
	if( !g )
		return ;
	g->RemoveAll(cache);
}

void DiaDrawDepth::prepare_header(DrawShareData * ds,int redo)
{
	int i = 0;
	DiaDepth_HeaderItem * cols = (DiaDepth_HeaderItem *)m_cols->Head(0);
	if( !image )
		return ;

	int w = do_text_width_calc(image->engine, ds,"序号") ;
	if( group )
		group->m_index_width = w;
	E15_String str;
	////↑↓⇑⇓⇧⇩⇅⇈⇉⇊
	while( cols )
	{
		//cols->max_chars = strlen(cols->info->name);
		if( !cols->info->fsort )
		{
			cols->name = cols->info->name;
		}
		else if( cols->sort_type > 0 )
		{
			cols->name.Sprintf("%s↓",cols->info->name);
		}
		else if( cols->sort_type < 0 )
			cols->name.Sprintf("%s↑",cols->info->name);
		else
			cols->name.Sprintf("%s⇅",cols->info->name);

		w = do_text_width_calc(image->engine, ds,cols->name.c_str() ) + Cols_Pad;

		if ( redo || w > cols->max_width )
		{
			if( redo )
				cols->max_chars = 0;
			cols->max_width = w;
			bind.cols_width_auto[i] = w;
		}
		cols = (DiaDepth_HeaderItem *)cols->Next();
		i++;
	}
}

int DiaDrawDepth::prepare_row(DrawShareData * ds,E15_DepthDrawItem * row,int index,int force)
{
	int i = 0;
	DiaDepth_HeaderItem * cols = (DiaDepth_HeaderItem *)m_cols->Head(0);

	int w ;
	E15_String * s;
	int ret = 0;
	while( cols )
	{
		if ( (int)cols->data.Size() < (index+1) )
			s = cols->data.Add("");
		else
			s = cols->data.At(index);
		if( !s )
			break;
		if( force || cols->info->fix == 0 )
		{
			cols->info->pfunc(s,row->ins,0);
			if(  s->Length() > cols->max_chars )
			{
				cols->max_chars = s->Length();
				w = do_text_width_calc(image->engine, ds,s->c_str())  + Cols_Pad;
				if ( w > cols->max_width )
				{
					cols->max_width = w;
					bind.cols_width_auto[i] = w;
					ret = 1;
				}
			}
		}

		cols = (DiaDepth_HeaderItem *)cols->Next();
		i++;
	}
	return ret;
}

void DiaDrawDepth::do_redraw_header(DrawShareData * ds)
{
	info.bg = &ds->depth.bg_no;
	DiaDepth_HeaderItem * cols = (DiaDepth_HeaderItem *)m_cols->Head(0);
	int index_width = 0;
	if( group )
		index_width = group->m_index_width;
	int x = index_width + group_width;
	int i = 0;

	info.height = m_row_h ;
	info.y = 0;
	//把标题栏底色置为灰色
	DrawRGBA color;
	color.red = 0.9;
	color.green = 0.9;
	color.blue = 0.9;
	color.alpha = 1.0;
	do_draw_clear_bg(image->engine,ds,group_width,0,image->buffer->info.w - group_width,m_row_h,&color);

	do_draw_set_color(image->engine,&ds->depth.w);

	info.x = group_width;
	info.width = index_width;
	info.align = -1;
	info.max_width = index_width;
	info.text = &ds->depth.w;
	info.bg = &color;

	//do_draw_depth_text(image->engine , ds,"序号" ,&info,offset);
	do_draw_depth_text(image->engine , ds,"序号" ,&info,0);

	//合约ID
	x = index_width + Icons_Pad + group_width;
	info.align = 0;
	info.x = x;
	info.width = bind.cols_width_auto[0];
	if( cols->sort_type > 0 )
	{
		do_draw_set_color(image->engine,&ds->depth.g);
	}
	else if( cols->sort_type < 0 )
		do_draw_set_color(image->engine,&ds->depth.r);

	do_draw_depth_text(image->engine , ds,cols->name.c_str() ,&info,0);
	x += info.width +3;

	if( group )
		i = group->cols_offset;
	else
		i = 1;
	if( i < 1 )
		i = 1;

	//其他
	cols = (DiaDepth_HeaderItem *)m_cols->At(i, 0);
	while( cols )
	{
		info.x = x;
		info.width = bind.cols_width_auto[i];

		if( cols->sort_type > 0 )
		{
			do_draw_set_color(image->engine,&ds->depth.g);
		}
		else if( cols->sort_type < 0 )
			do_draw_set_color(image->engine,&ds->depth.r);
		else
			do_draw_set_color(image->engine,&ds->depth.w);
		do_draw_depth_text(image->engine , ds,cols->name.c_str() ,&info,0);

		x += info.width +3;

		if( x > view->info.w )
			break;
		cols = (DiaDepth_HeaderItem *)cols->Next();
		i++;
	}


	cols = (DiaDepth_HeaderItem *)m_cols->Head(0);
	x = index_width + Icons_Pad + group_width;
	color.red = ds->depth.w.red;
	color.green = ds->depth.w.green;
	color.blue = ds->depth.w.blue;
	color.alpha = 0.3;

	do_draw_set_color(image->engine,&color);
	do_draw_line(image->engine,x,0,x,m_row_h);

	if( group )
		i = group->cols_offset;
	else
		i = 1;
	if( i < 1 )
		i = 1;
	x += bind.cols_width_auto[0]+3;

	do_draw_line(image->engine,x,0,x,m_row_h);

	//↑↓⇑⇓⇧⇩⇅
	cols = (DiaDepth_HeaderItem *)m_cols->At(i, 0);
	while( cols )
	{
		x += bind.cols_width_auto[i]+1;
		do_draw_line(image->engine,x,0,x,m_row_h);
		x += 2;
		if( x > view->info.w )
			break;
		cols = (DiaDepth_HeaderItem *)cols->Next();
		i++;
	}
	do_draw_set_color(image->engine,&ds->depth.w);
}

void DiaDrawDepth::do_redraw_cols(DrawShareData * ds,DiaDepth_HeaderItem * cols,E15_DepthDrawItem * row,int force,int index)
{
	int color;
	E15_String * s = cols->data.At(index);
	if( !s )
		return ;

	if( !force )//force的情况下，已经清理过背景了
		do_draw_clear_bg(image->engine,ds,info.x,info.y,info.width+3 ,m_row_h,info.bg);
	color = cols->info->fcolor(row->ins,0);
	if( color > 0 )
	{
		info.text = &ds->depth.r;
		do_draw_set_color(image->engine,&ds->depth.r);
	}
	else if( color < 0 )
	{
		info.text = &ds->depth.g;
		do_draw_set_color(image->engine,&ds->depth.g);
	}
	else
	{
		info.text = &ds->depth.w;
		do_draw_set_color(image->engine,&ds->depth.w);
	}
	do_draw_depth_text(image->engine , ds,s->c_str() ,&info,0);
}

void DiaDrawDepth::do_redraw_row(DrawShareData * ds,E15_DepthDrawItem * row,int force,int index,int seq)
{
	int id_only = 0;
	do
	{
		if( row->ins->depth->base.uuid != row->tick_uuid.uuid )
		{
			force = 1;
			break;
		}
		if( force )
			break ;
		//只绘制合约id
		id_only = 1;
	}while(0);

	row->tick_uuid.uuid = row->ins->depth->base.uuid;
	if( group->selected_index == index )//row->selected )
	{
		info.bg = &ds->depth.bg_hi;
	}
	else
	{
		if( !row->parent )
			info.bg = &ds->depth.bg_no;
		else
			info.bg = &ds->depth.bg_child;
	}
	//背景色清理
	int y = (index+1) * m_row_h ;
	if( force )
	{
		do_draw_clear_bg(image->engine,ds,group_width,y,view->info.w ,m_row_h,info.bg);
	}
	info.height = m_row_h;
	info.y = y;

	if( force )
	{
		int status = 1;
		if( row->sub_items )
		{
			if( row->expand )
				status =3;
			else
				status = 2;
		}
		else
		{
			if( row->parent )
			{
				status = 0;
				if( row->Next() )
					status = -1;
			}

		}
		do_draw_depth_icon(image->engine,ds, group_width,y+ m_row_h/2 , status , Icons_Pad , m_row_h,Icons_Pad);
	//首先绘制序号
		str.Sprintf("%d",seq);
		info.x = group_width + Icons_Pad;
		info.width = group->m_index_width2 ;
		info.align = 1;

		//info.max_width = m_index_width2;
		DrawRGBA r;
		r.red = 1;
		r.green = 0;
		r.blue = 0;
		r.alpha = 1;
		info.text = &r;
		do_draw_depth_text(image->engine , ds,str.c_str() ,&info,0);
		//E15_Debug::Printf(0,"绘制序号%d @[%d:%d] m_index_width2 = %d\n",seq,info.x,info.y,m_index_width2);
	}

	//真正绘制行情部分
	int x = group->m_index_width + Icons_Pad + group_width;
	DiaDepth_HeaderItem * cols = (DiaDepth_HeaderItem *)m_cols->Head(0);
	if( force )
	{
		//合约ID
		info.align = 1;
		info.x = x;
		info.width = bind.cols_width_auto[0];
		do_redraw_cols(ds,cols,row,force,index);
	}
	if( id_only )
		return;
	x  += bind.cols_width_auto[0] + 3;
	int i = group->cols_offset;
	if( i < 1 )
		i = 1;

	//其他
	cols = (DiaDepth_HeaderItem *)m_cols->At(i, 0);
	while( cols )
	{
		info.x = x;
		if( force || !cols->info->fix )
		{
			info.width = bind.cols_width_auto[i];
			info.align = cols->info->algin;
			do_redraw_cols(ds,cols,row,force,index);
		}

		x += bind.cols_width_auto[i]+3 ;
		if( x > view->info.w )
			break;
		cols = (DiaDepth_HeaderItem *)cols->Next();
		i++;
	}
}

int DiaDrawDepth::ReSize(DrawShareData * ds,int w,int h,int scale)
{
	if( !view->info.is_change(w, h, scale) )
		return 0;
	view->info.w = w;
	view->info.h = h;
	view->info.scale = scale;

	m_rows_page = (view->info.h - m_row_h) / m_row_h;
	while( (int)ref_list->Count() < m_rows_page )
	{
		DiaDrawRef2 * ref = new DiaDrawRef2;
		ref->ref = new DiaDrawRef;
		ref->ref->draw = this;
		ref_list->PutTail(ref);
	}
	view->force = 1;
	E15_Debug::Printf(0, "DiaDrawDepth::ReSize(%dx%d) rows = %d\n",w,h,m_rows_page);
	//重新关联合约
	RelinkRef();
	return 1;
}



void DiaDrawDepth::doSort(DiaDepth_HeaderItem * cols)
{
	if( !group )
		return ;
	if( !cols )
		return;
	if( !cols->sort_type )
		return;
	if( !cols->info->fsort )
		return;
	group->Sort(cols);
	RelinkRef();
}

void DiaDrawDepth::doDrawGroup(DrawShareData * ds)
{
	do_draw_set_font(ds,image->engine,info.font);
	//重新计算宽度
	DepthDrawGroup * g = (DepthDrawGroup *)m_group_list->Head(0);
	while( g )
	{
		int w = do_text_width_calc(image->engine, ds,g->name) + Cols_Pad;
		if( w > group_width )
			group_width = w;//
		g = (DepthDrawGroup *)g->Next();
	}

	DrawRGBA color;
	color.red = 0.9;
	color.green = 0.9;
	color.blue = 0.9;
	color.alpha = 1.0;
	//绘制组列表
	info.y = 0;
	info.x = 0;
	info.width = group_width;
	info.align = 0;
	info.max_width = group_width;
	info.text = &ds->depth.w;
	info.bg = &color;
	//把标题栏底色置为灰色
	do_draw_clear_bg(image->engine,ds,0,0,group_width-1,m_row_h,&color);
	do_draw_set_color(image->engine,&ds->depth.w);
	do_draw_depth_text(image->engine , ds,"分组" ,&info,0);

	info.x = 0;
	info.y = m_row_h;
	info.height = m_row_h;
	info.width = group_width;
	info.max_width = group_width;

	info.bg = &ds->depth.bg_no;
	info.text = &ds->depth.w;
	info.align = 0;

	g = (DepthDrawGroup *)m_group_list->Head(0);
	while( g )
	{
		if( g == group )
		{
			info.bg = &ds->depth.bg_hi;
		}
		else
			info.bg = &ds->depth.bg_no;

		do_draw_clear_bg(image->engine,ds,0,info.y,group_width - 1,m_row_h,info.bg);

		do_draw_set_color(image->engine,&ds->depth.r);
		//E15_Debug::Printf(0,"draw group name %s\n",g->name);
		do_draw_depth_text(image->engine,ds,g->name ,&info,0);
		info.y += m_row_h;
		g = (DepthDrawGroup *)g->Next();
	}

	//边框
	do_draw_set_color(image->engine,&ds->depth.w);
	do_draw_rect(image->engine,0,0,group_width-1,view->info.h);
	do_draw_set_color(image->engine,&ds->depth.w);
}

void DiaDrawDepth::ReDraw(DrawShareData * ds)
{
	if( !doDraw(ds))
		return ;
	image->DrawBegin();
	image->DrawFinish();
	ds->callback->OnDrawOk(cbdata,id, image, &bind);
	image = 0;
}

void DiaDrawDepth::ForceReDraw(DrawShareData * ds)
{
	do
	{
		if( view->force)
			break;
		if( view->font)
			break;
		if( image->buffer->info != view->info )
			break;
		if( !image->engine->ClearIndex())
			break;
		return ;
	}while(0);
	ReDraw(ds);
}

int DiaDrawDepth::doDraw(DrawShareData * ds)
{
	if( view->hide )
		return 0;
	if( !image )
		return 0;

	int ret = view->force ;
	redraw_flag.update = 0;
	redraw_flag.font = view->font;
	view->font = 0;
	do
	{
		if( image->buffer->info != view->info )
		{
			redraw_flag.force = 1;
			image->ReSize(view->info.w, view->info.h, view->info.scale);
			redraw_flag.resize = 1;
			redraw_flag.clear_bg = 1;
			ret = 1;
			break;
		}
		if( !image->engine->ClearIndex())
		{
			redraw_flag.force = 1;
			redraw_flag.clear_bg = 1;
			ret = 1;
			break;
		}
		if( ret )
			break;
		if( redraw_flag.font )
			break;
		if (view->update )
			break;
		if( view->flags )
			break;
		if( !group )
			return 0;
		if( group->ins_update )
			break;
		return 0;
	}while(0);

	if( view->header )
	{
		redraw_flag.header = 1;
		view->header = 0;
	}
	if( redraw_flag.font )
		redraw_flag.clear_bg = 1;

	if( view->force )
	{
		view->force = 0;
		redraw_flag.resize = 1;
		redraw_flag.force = 1;
		redraw_flag.clear_bg = 1;
	}
	do_draw_set_font(ds,image->engine,info.font);

	if( redraw_flag.font || redraw_flag.resize )
		prepare_header(ds,1);//获得最佳宽度

	if( view->update )
	{//数据有变化，重新排序
		doSort(group->sort_cols);
	}

	if( redraw_flag.clear_bg )
		image->engine->ClearBackground(ds->depth.bg_no.red,ds->depth.bg_no.green,ds->depth.bg_no.blue,ds->depth.bg_no.alpha);
	view->update = 0;

	int cnt = 0;
	E15_DepthDrawItem * row = 0;
	if( group )
	{
		row = group->rows_first;
		if( redraw_flag.clear_bg )
			doDrawGroup(ds);
		if( group->ins_update )
		{
			redraw_flag.force = 1;
			group->ins_update = 0;
		}
		cnt = group->m_rows_max;
		if( cnt > m_rows_page )
			cnt = m_rows_page ;

		//计算序号占用宽度
		if( redraw_flag.update )
		{
			E15_String x;
			x.Sprintf("%d",cnt);

			int w = do_text_width_calc(image->engine, ds,x.c_str()) + 5;
			if( w > group->m_index_width2 )
				group->m_index_width2 = w;
			if( group->m_index_width2 > group->m_index_width )
				group->m_index_width = group->m_index_width2;
		}
	}

	int index = 0;
	int redraw_h = 0;

	while( row )
	{
		if(redraw_flag.update || row->ins->depth->base.uuid != row->tick_uuid.uuid )
		{
			redraw_h |= prepare_row(ds,row,index,redraw_flag.update);
		}
		row = (E15_DepthDrawItem * )group->NextRow(row);
		//初始化显示数据，并计算每列最佳宽度
		index++;
		if( index >= cnt )
			break;
	}

	if( redraw_flag.update || redraw_h )
		do_redraw_header(ds);
	//真正的显示
	index = 0;
	row = 0;
	if( group )
		row = group->rows_first;

	while( row )
	{
		do_redraw_row(ds,row,redraw_flag.update,index,index+group->first_index+1);

		row = (E15_DepthDrawItem * )group->NextRow(row);
		index++;
		if( index >= cnt )
			break;
	}

	do
	{
		if( redraw_flag.clear_bg )
			break;
		if( !redraw_flag.update )
			break;
		if( index >= cnt )
			break;
		do_draw_clear_bg(image->engine,ds,group_width,(index+1) * m_row_h,view->info.w - group_width ,view->info.h,info.bg);
	}while(0);

	return 1;


}

int DiaDrawDepth::FontAdjust(DrawShareData * ds,int p)
{
	if( p == 0 )
		font_adjust = 0;
	else if( p > 0 )
		font_adjust++;
	else
		font_adjust--;

	group_width = 0;
	DepthDrawGroup * g = (DepthDrawGroup *)m_group_list->Head(0);
	while( g )
	{
		g->m_index_width = 0;
		g->m_index_width2 = 0;
		g = (DepthDrawGroup *)g->Next();
	}

	view->font = 1;
	Init(ds);
	m_rows_page = (view->info.h - m_row_h) / m_row_h;
	return 1;
}


int DiaDrawDepth::MouseClick(DrawShareData * ds,int x,int y,MousePressEvt_Button button,MousePressEvt_Type type)
{
	int pos = y / m_row_h - 1;
	do
	{
		if( x > group_width)
			break;
		if( pos < 0 )
			return 0;
		if( pos >= (int)m_group_list->Count() )
			return 0;
		DepthDrawGroup * g = (DepthDrawGroup *)m_group_list->At(pos, 0);
		doChangeGroup(g);
		return 1;
	}while(0);

	if( !group )
		return 0;

	if( pos < 0 )
	{
		//检查排序
		if( x < (group_width + group->m_index_width+Icons_Pad ) )
			return 0;
		int cols_x = group_width + group->m_index_width+Icons_Pad;
		int i = 0;
		DiaDepth_HeaderItem *cols = (DiaDepth_HeaderItem *)m_cols->Head(0);
		do
		{
			if( x < (cols_x + bind.cols_width_auto[0] + 3 ) )
				break;
			cols_x += bind.cols_width_auto[0] + 3;
			i = group->cols_offset;
			if( i < 1 )
				i = 1;
			//其他
			cols = (DiaDepth_HeaderItem *)m_cols->At(i, 0);
			while(cols )
			{
				if( x < (cols_x + bind.cols_width_auto[i] + 3) )
					break;
				cols_x += bind.cols_width_auto[i] + 3;
				if( cols_x > view->info.w )
					return 0;
				cols = (DiaDepth_HeaderItem *)cols->Next();
				i++;
			}
		}while(0);
		if( !cols )
			return 0;
		if( !cols->info->fsort )
			return 0;
		if( cols->sort_type )
			cols->sort_type = -cols->sort_type;
		else
		{
			if( i < 1 )
				cols->sort_type = 1;
			else
				cols->sort_type = -1;
		}
		view->force = 1;//重新排序了，所以这里强制重绘
		if( cols->sort_type > 0 )
		{
			cols->name.Sprintf("%s↓",cols->info->name);
		}
		else if( cols->sort_type < 0 )
			cols->name.Sprintf("%s↑",cols->info->name);
		else
			cols->name.Sprintf("%s⇅",cols->info->name);

		DiaDepth_HeaderItem * cols_0 = (DiaDepth_HeaderItem *)m_cols->Head(0);
		if( cols != cols_0 )
		{
			cols_0->sort_type = 0;
			cols_0->name.Sprintf("%s⇅",cols_0->info->name);
		}

		view->update = 1;
		group->first_index = 0;
		group->rows_first = (E15_DepthDrawItem *)group->ins_list->Head(0);
		view->header = 1;

		if( group->sort_cols == cols )
		{
			group->sort_type = cols->sort_type;
			return 1;
		}
		if( group->sort_cols )
		{
			group->sort_cols->sort_type = 0;
			group->sort_cols->name.Sprintf("%s⇅",group->sort_cols->info->name);
		}

		if( cols->info->fix )
		{//固定内容
			doSort(cols); //只要排序一次
			return 1;
		}
		group->sort_cols = cols;
		group->sort_type = cols->sort_type;

		return 1;
	}
	int ret = 0;
	//检查折叠
	if( (group->first_index + pos) >= group->m_rows_max )
		return 0;
	if( group->selected_index != pos  )
	{
		group->selected_index = pos;
		group->ins_update = 1;
		ret =1;
	}

	x -= group_width;
	int r = Icons_Pad / 4;

	if( x > (Icons_Pad/2 + r ) )
		return ret;
	if( x < Icons_Pad/2 - r )
		return ret;
	if( y > ((pos+1)* m_row_h + m_row_h/2 + r ) )
		return 0;
	if( y < ( (pos+1)* m_row_h + m_row_h/2 - r ) )
		return ret;

	int i;
	E15_DepthDrawItem * row = group->rows_first;
	for( i=0; i< pos ;i++)
	{
		row = group->NextRow(row);
		if( !row )
			break ;
	}
	if( !row )
		return ret;
	if( !row->sub_items )
		return ret;
	row->expand = !row->expand;
	if( row->expand )
		group->m_rows_max += row->sub_items->Count();
	else
		group->m_rows_max -= row->sub_items->Count();
	view->force = 1;
	return ret;
}



int DiaDrawDepth::Left(DrawShareData * ds,int ctrl)
{
	if( !group )
		return 0;
	if( group->cols_offset <= 1 )
		return 0;
	group->cols_offset--;
	view->force = 1;
	return 1;
}

int DiaDrawDepth::Right(DrawShareData * ds,int ctrl)
{
	if( !group )
		return 0;
	if( group->cols_offset >= (int)m_cols->Count() - 4 )
		return 0;
	group->cols_offset++;
	view->force = 1;
	return 1;
}

int DiaDrawDepth::PageUp(DrawShareData * ds,int)
{
	if( !group )
		return 0;
	int index = group->first_index - m_rows_page;
	if( index < 0 )
		index = 0;
	if( group->first_index == index )
		return 0;

	int offset = group->first_index - index;
	for( int i=0; i< offset ; i++)
	{
		group->rows_first = group->PreRow(group->rows_first);
	}
	group->selected_index = 0;
	group->first_index = index;
	group->ins_update = 1;
	return 1;
}

int DiaDrawDepth::PageDown(DrawShareData * ds,int )
{
	if( !group )
		return 0;
	int index = group->first_index + m_rows_page;
	if( index > (group->m_rows_max - m_rows_page ) )
		index = group->m_rows_max - m_rows_page;
	if( group->first_index == index )
		return 0;

	int offset = index - group->first_index ;
	for( int i=0; i< offset ; i++)
	{
		group->rows_first = group->NextRow(group->rows_first);
	}

	group->selected_index = 0;
	group->first_index = index;
	group->ins_update = 1;
	return 1;
}

int DiaDrawDepth::Up(DrawShareData * ds)
{
	if( !group )
		return 0;
	if( group->selected_index > 0 )
	{
		group->selected_index --;
		group->ins_update = 1;
		return 1;
	}

	E15_DepthDrawItem * row = group->PreRow(group->rows_first);
	if( !row )
		return 0;
	group->first_index--;
	//E15_Debug::Printf(0, "first_index = %d\n",first_index);
	group->rows_first = row;
	group->ins_update = 1;
	//重新关联合约
	RelinkRef();
	return 1;
}

int DiaDrawDepth::Down(DrawShareData * ds)
{
	if( !group )
		return 0;
	if( group->selected_index < ( m_rows_page -1 ) )
	{
		if( (group->first_index + group->selected_index + 1) >= group->m_rows_max )
			return 0;
		group->selected_index++;
		group->ins_update = 1;
		return 1;
	}

	if( (group->first_index + m_rows_page) >= group->m_rows_max )
		return 0;

	E15_DepthDrawItem * row = group->NextRow(group->rows_first);
	if( !row )
		return 0;
	group->first_index++;
	group->rows_first = row;
	group->ins_update = 1;
	//重新关联合约
	RelinkRef();

	return 1;
	//E15_Debug::Printf(0, "first_index = %d\n",first_index);
}
