#include <string.h>

#include "E15_queue.h"
#include "E15_debug.h"

#include "draw_control.h"
#include "data_mgr.h"
#include "dia_cairo.h"

#include "depth_header.h"

void do_draw_title(long long draw_type,DiaType * dt,DiaDrawControl * dc,DrawShareData * ds,int & offset_x1,int &offset_x2)
{
	//显示名称(左上角)
	DiaEngine_Cairo * graph = (DiaEngine_Cairo*)dc->image->engine;
	if( !graph->cr )
		return;
	DiaItem * node = 0;
	if( dc->data )
		node = (DiaItem *)dc->data->At(dc->ddc->focus,0);

	if( draw_type & Dia_Type_Dia )
	{
		cairo_set_source_rgba(graph->cr, ds->font.id.Color.red,ds->font.id.Color.green,ds->font.id.Color.blue,ds->font.id.Color.alpha);
		cairo_move_to(graph->cr, 2, ds->font.id.Size);
		cairo_show_text(graph->cr, dc->bind->ins->nick_id); //合约ID
		cairo_show_text(graph->cr, ":");
		cairo_show_text(graph->cr, dc->bind->ins->info->product->name); //合约名称
		cairo_show_text(graph->cr, ":");


		ds->tempstr.Sprintf("zoom(%d)", dc->ddc->zoom_in - dc->ddc->zoom_out); //放大缩小倍数
		cairo_show_text(graph->cr, ds->tempstr.c_str());
		cairo_show_text(graph->cr, dc->ddc->text->title.c_str());

		double yy = 0;
		double offset = 0;

		cairo_get_current_point(graph->cr,&offset,&yy);
		offset_x1 = offset;
		//显示图样名称（右上角）
		if( dc->bind->dt )
		{
			ds->tempstr.Sprintf("%s:%s:%ld", dc->bind->dt->class_name, dc->bind->dt->name, dc->bind->dt->param);
			cairo_set_font_size(graph->cr, ds->font.tip.Size);
			offset_x2 = dc->image->buffer->info.w - ds->font.tip.Size * ds->tempstr.Length() / 2;
			cairo_move_to(graph->cr, offset_x2, ds->font.tip.Size);
			cairo_show_text(graph->cr, ds->tempstr.c_str());
		}

		if( node )
		{
			cairo_set_source_rgba(graph->cr, ds->font.tip.Color.red,ds->font.tip.Color.green,ds->font.tip.Color.blue,ds->font.tip.Color.alpha);
			DiaKline * kdata = (DiaKline*) node->ext;
			ds->tempstr.Sprintf("[%u:%u]开盘:",node->data->_date,node->data->_seq);
			ds->tempstr.AppendPrice(kdata->open_item.price,dc->bind->ins->info->product->magnification,dc->bind->ins->info->product->rounded);
			ds->tempstr.Append("  最高:");
			ds->tempstr.AppendPrice(kdata->max_item.price,dc->bind->ins->info->product->magnification,dc->bind->ins->info->product->rounded);
			ds->tempstr.Append("  最低:");
			ds->tempstr.AppendPrice(kdata->min_item.price,dc->bind->ins->info->product->magnification,dc->bind->ins->info->product->rounded);
			ds->tempstr.Append("  收盘:");
			ds->tempstr.AppendPrice(kdata->close_item.price,dc->bind->ins->info->product->magnification,dc->bind->ins->info->product->rounded);

			cairo_move_to(graph->cr, offset_x1, ds->font.tip.Size);
			cairo_show_text(graph->cr, ds->tempstr.c_str());
		}
		//显示鼠标当前指向元素的信息
		return ;
	}
	cairo_move_to(graph->cr, 2, ds->font.tip.Size);
	if( draw_type & Dia_Type_Volume )
	{
		cairo_set_source_rgba(graph->cr, ds->font.tip.Color.red,ds->font.tip.Color.green,ds->font.tip.Color.blue,ds->font.tip.Color.alpha);
		cairo_show_text(graph->cr, "Volume");
		if( node )
		{
			ds->tempstr.Sprintf("  [%u:%u] 总成交:%lld",node->data->_date,node->data->_seq,node->data->_volume_total);
			cairo_show_text(graph->cr, ds->tempstr.c_str());

			cairo_set_source_rgba(graph->cr, ds->macd.bar_r.red,ds->macd.bar_r.green,ds->macd.bar_r.blue,ds->macd.bar_r.alpha);
			ds->tempstr.Sprintf("  成交量:%u",node->data->_volume_tick);
			cairo_show_text(graph->cr, ds->tempstr.c_str());

			cairo_set_source_rgba(graph->cr, ds->macd.diff.red,ds->macd.diff.green,ds->macd.diff.blue,ds->macd.diff.alpha);
			ds->tempstr.Sprintf("  持仓量:%u",node->data->OpenInterest);
			cairo_show_text(graph->cr, ds->tempstr.c_str());
		}
		return ;
	}
	if( draw_type & Dia_Type_MACD )
	{
		cairo_set_source_rgba(graph->cr, ds->font.tip.Color.red,ds->font.tip.Color.green,ds->font.tip.Color.blue,ds->font.tip.Color.alpha);
		ds->tempstr.Sprintf("MACD ");
		if( node)
			ds->tempstr.Append("[%u:%u]",node->data->_date,node->data->_seq);
		cairo_show_text(graph->cr, ds->tempstr.c_str() );
		if( node )
		{
			DiaKline * kdata = (DiaKline*) node->ext;

			cairo_set_source_rgba(graph->cr, ds->macd.diff.red,ds->macd.diff.green,ds->macd.diff.blue,ds->macd.diff.alpha);
			ds->tempstr.Sprintf("  DIFF:%.3f",kdata->diff/10000.0);
			cairo_show_text(graph->cr, ds->tempstr.c_str());

			cairo_set_source_rgba(graph->cr, ds->macd.dea.red,ds->macd.dea.green,ds->macd.dea.blue,ds->macd.dea.alpha);
			ds->tempstr.Sprintf("  DEA:%.3f",kdata->dea/10000.0);
			cairo_show_text(graph->cr, ds->tempstr.c_str());

			if( kdata->bar >= 0 )
				cairo_set_source_rgba(graph->cr, ds->macd.bar_r.red,ds->macd.bar_r.green,ds->macd.bar_r.blue,ds->macd.bar_r.alpha);
			else
				cairo_set_source_rgba(graph->cr, ds->macd.bar_g.red,ds->macd.bar_g.green,ds->macd.bar_g.blue,ds->macd.bar_g.alpha);
			ds->tempstr.Sprintf("  STICK:%.3f",kdata->bar/10000.0);
			cairo_show_text(graph->cr, ds->tempstr.c_str());

		}
		return ;
	}
	if( !dt )
		return ;
	cairo_set_source_rgba(graph->cr, ds->font.tip.Color.red,ds->font.tip.Color.green,ds->font.tip.Color.blue,ds->font.tip.Color.alpha);
	cairo_show_text(graph->cr, dt->name);
	if( !node )
		return ;
	node = node->PeekTag(dt->type_index);
	if( !node )
		return ;

	E15_TreeCodeInfo ti_info[2];
	ti_info[0].code_len = strlen(dt->name);
	ti_info[0].ccode = dt->name;
	ti_info[1].code_len = sizeof(dt->param);
	ti_info[1].code = &dt->param;

	E15_TreeItem * ti =  ds->hash_map.PeekItemArrayKey(1,ti_info,2);
	DiaDraw_Config * tag_conf =  0;
	if( ti )
		tag_conf = (DiaDraw_Config * )ti->user_obj;

	ds->tempstr.Sprintf(" [%u:%u] ",node->tag->_date,node->tag->_seq,dt->name);
	for(int i=0; i< dt->value_cnt; i++)
	{
		if( tag_conf )
			ds->tempstr.Append(" %s:%lld",tag_conf->values_info[i].name.c_str(),node->tag->_value_arr[i]);
		else
			ds->tempstr.Append(" %s%ld:%lld",dt->name,dt->param,node->tag->_value_arr[i]);
	}

	cairo_show_text(graph->cr, ds->tempstr.c_str() );

}

int do_draw_dia(DiaDrawControl * control,DrawShareData * ds)
{
	//用底色清除绘图区
	DiaEngine_Cairo * graph = (DiaEngine_Cairo*)control->image->engine;
	if( !graph->cr )
		return 0;

	cairo_set_source_rgba(graph->cr, ds->dia.bg.red,ds->dia.bg.green,ds->dia.bg.blue,ds->dia.bg.alpha);
	cairo_rectangle(graph->cr, 0, control->title_h, control->image->buffer->info.w * graph->buffer.info.scale, control->image->buffer->info.h * graph->buffer.info.scale);
	cairo_fill(graph->cr);

	if (control->ddc->auto_scroller)
	{
		unsigned long cnt = control->data->Count();
		int focus = control->ddc->focus - control->ddc->offset;

		// if ((control->ddc->max_items + control->ddc->offset) < (long) cnt )
		// {
		// 	control->ddc->offset = cnt - control->ddc->max_items + 2;
		// 	control->ddc->focus = control->ddc->offset + focus;
		// }
		// else 
		do
		{
			if( cnt < control->ddc->max_items )
			{
				int focus = control->ddc->focus - control->ddc->offset;
				control->ddc->offset = 0;
				control->ddc->focus = control->ddc->offset + focus;
				break;
			}
			control->ddc->offset = cnt - control->ddc->max_items + 2;
			control->ddc->focus = control->ddc->offset + focus;
		} while (0);

/*		else
		{
			control->ddc->offset = 0;
		}*/
	}
		//真正的绘制数据
	int zoom_out = control->ddc->zoom_out <= 2 ? control->ddc->zoom_out : 2;
	cairo_set_line_width(graph->cr, 1.0 / (1 << zoom_out));

	if( control->ddc->draw )
		control->ddc->draw->draw_callback(control,ds);

	cairo_surface_flush(graph->surface);

	return 0;
}

DrawRGBA * get_price_color(DrawShareData * ds,long long price,long long price_ref)
{
	if( price == price_ref )
		return &ds->depth.w;
	if( price > price_ref)
		return &ds->depth.r;
	return &ds->depth.g;
}

DrawRGBA * get_price_color(DrawShareData * ds,header_func_map * hf,E15_QIF_Instrument * ins)
{
	int c = hf->fcolor(ins,ins->depth);

	if( c == 0 )
		return &ds->depth.w;
	if( c > 0 )
		return &ds->depth.r;
	return &ds->depth.g;
}

header_func_map * get_header_func(E15_Tree * tree,const char * header)
{
	E15_TreeItem * ti = tree->PeekItem(0,header);
	if( !ti )
		return 0;
	return (header_func_map*)ti->user_obj;
}

const char * depth_delta [] =
{
	"涨跌幅",
	"涨跌值",
	"成交量",
	"持仓量",
	"最高价",
	"最低价",
	"涨停价",
	"跌停价",
	"阶梯价",
	"乘数",

	"现手",
	"仓差",
	"主买",
	"主卖",
	"换手",
	"双开",
	"买撤",
	"卖撤"
};

void do_draw_tick(DiaDrawControl * dc,DrawShareData * ds,E15_Tree * tree,DiaEngine_Cairo * graph,TickDrawInfo * tick)
{
	ds->tempstr.Sprintf("%u-%02u-%02u %02d:%02d:%02d.%03d",
			tick->depth->base.nActionDay/10000,(tick->depth->base.nActionDay/100)%100,tick->depth->base.nActionDay%100,
			tick->depth->base.nTime /10000000,
			(tick->depth->base.nTime /100000) % 100,
			(tick->depth->base.nTime /1000) % 100,
			(tick->depth->base.nTime %1000)
	);
	cairo_set_font_size(graph->cr, ds->font.tip.Size);
	cairo_set_source_rgba(graph->cr,ds->font.tip.Color.red,ds->font.tip.Color.green,ds->font.tip.Color.blue,ds->font.tip.Color.alpha);
	cairo_show_text(graph->cr, ds->tempstr.c_str() );


	tick->y += ds->font.id.Size*2 + 5;
	//最新价
	DrawRGBA * color = 	get_price_color(ds,tick->depth->base.nPrice,tick->depth->fix.PreSettlementPrice);
	cairo_set_source_rgba(graph->cr, color->red,color->green,color->blue,color->alpha);

	cairo_move_to(graph->cr, 0, tick->y);
	ds->tempstr.FormatPrice(tick->depth->base.nPrice,dc->bind->ins->info->product->magnification,dc->bind->ins->info->product->rounded);
	cairo_set_font_size(graph->cr, ds->font.id.Size * 2);

	cairo_text_extents_t text;
	cairo_text_extents(graph->cr,ds->tempstr.c_str(),&text);
	cairo_show_text(graph->cr, ds->tempstr.c_str() );

	int x = text.width + 10;
	//买1卖1
	cairo_set_font_size(graph->cr, ds->font.tip.Size);
	//卖1
	ds->tempstr = "卖:";
	color = &ds->depth.g;
	cairo_set_source_rgba(graph->cr, color->red,color->green,color->blue,color->alpha);

	cairo_move_to(graph->cr, x, tick->y - ds->font.id.Size );
	ds->tempstr.AppendPrice(tick->depth->base.bid_ask.Ask,dc->bind->ins->info->product->magnification,dc->bind->ins->info->product->rounded);
	cairo_show_text(graph->cr, ds->tempstr.c_str() );

	color = &ds->depth.w;
	cairo_set_source_rgba(graph->cr, color->red,color->green,color->blue,color->alpha);
	ds->tempstr.Sprintf("  %u",tick->depth->base.bid_ask.AskVolume);
	cairo_show_text(graph->cr, ds->tempstr.c_str() );

	//买1
	cairo_move_to(graph->cr, x, tick->y  );
	color = &ds->depth.r;
	cairo_set_source_rgba(graph->cr, color->red,color->green,color->blue,color->alpha);
	ds->tempstr = "买:";
	ds->tempstr.AppendPrice(tick->depth->base.bid_ask.Bid,dc->bind->ins->info->product->magnification,dc->bind->ins->info->product->rounded);
	cairo_show_text(graph->cr, ds->tempstr.c_str() );

	color = &ds->depth.w;
	cairo_set_source_rgba(graph->cr, color->red,color->green,color->blue,color->alpha);
	ds->tempstr.Sprintf("  %u",tick->depth->base.bid_ask.BidVolume);
	cairo_show_text(graph->cr, ds->tempstr.c_str() );

	if( !tree )
		return;
	tick->y += ds->font.id.Size;
	int i;
	for( i=0; i< sizeof(depth_delta)/ sizeof(const char *); i++)
	{
		if( (i % 2) == 0 )
		{
			x = 0;
			tick->y += (ds->font.tip.Size  + 8 );
		}
		else
		{
			x = dc->image->buffer->info.w / 2;
		}
		cairo_move_to(graph->cr, x, tick->y  );
		cairo_set_source_rgba(graph->cr,ds->font.tip.Color.red,ds->font.tip.Color.green,ds->font.tip.Color.blue,ds->font.tip.Color.alpha);
		cairo_show_text(graph->cr, depth_delta[i] );
		cairo_show_text(graph->cr, " : " );
		header_func_map * hf = get_header_func(tree,depth_delta[i]);
		hf->pfunc(& ds->tempstr,dc->bind->ins,tick->depth);
		if( i == 0 )
		{
			ds->tempstr.Append(" %%");
		}
		color = get_price_color(ds, hf,dc->bind->ins);
		cairo_set_source_rgba(graph->cr, color->red,color->green,color->blue,color->alpha);
		cairo_show_text(graph->cr, ds->tempstr.c_str() );
	}
}

//持仓量，成交量，开盘价，收盘价，最高价格，最低价，涨停价/跌停价，乘数/最小报价
void do_draw_focus(DiaDrawControl * dc,DrawShareData * ds,E15_Tree * tree)
{
	DiaEngine_Cairo * graph = (DiaEngine_Cairo*)dc->image->engine;
	if( !graph->cr )
		return;
	//cairo_set_source_rgba(graph->cr, ds->dia.bg.red,ds->dia.bg.green,ds->dia.bg.blue,ds->dia.bg.alpha);
	cairo_set_source_rgba(graph->cr, ds->info.bg.red,ds->info.bg.green,ds->info.bg.blue,ds->info.bg.alpha);
	cairo_rectangle(graph->cr, 0, 0, dc->image->buffer->info.w * graph->buffer.info.scale, dc->image->buffer->info.h * graph->buffer.info.scale);
	cairo_fill(graph->cr);

	//title
	cairo_set_source_rgba(graph->cr, ds->font.id.Color.red,ds->font.id.Color.green,ds->font.id.Color.blue,ds->font.id.Color.alpha);
	cairo_set_font_size(graph->cr, ds->font.id.Size);
	int y = ds->font.id.Size + 2;
	cairo_move_to(graph->cr, 0, y);

	ds->tempstr.Sprintf("%s (%s)",dc->bind->ins->nick_id,dc->bind->ins->info->product->name);
	cairo_show_text(graph->cr, ds->tempstr.c_str() );

	y += (ds->font.id.Size  + 10 );

	cairo_move_to(graph->cr, 0, y  );

	TickDrawInfo tick_info;
	tick_info.ask_bid_cnt = 0;
	tick_info.ask_bid = 0;
	tick_info.depth = dc->bind->ins->depth;
	tick_info.y = y;

	do_draw_tick(dc,ds,tree,graph,&tick_info);
	y = tick_info.y;

	//focus item and tag
	DiaItem * node = (DiaItem *)dc->data->At(dc->ddc->focus,0);
	if( !node )
		return ;

	//cairo_set_source_rgba(graph->cr,ds->font.tip.Color.red,ds->font.tip.Color.green,ds->font.tip.Color.blue,ds->font.tip.Color.alpha);
	//cairo_set_source_rgba(graph->cr,1 - ds->dia.bg.red,1 - ds->dia.bg.green,1 - ds->dia.bg.blue,ds->font.tip.Color.alpha);
	cairo_set_source_rgba(graph->cr, 1 - ds->info.bg.red,1 - ds->info.bg.green,1 - ds->info.bg.blue,ds->info.bg.alpha);
	//cairo_set_source_rgba(graph->cr,ds->macd.dea.red,ds->macd.dea.green,ds->macd.dea.blue,ds->macd.dea.alpha);
	y += (ds->font.id.Size*2  + 8 );
	int x = dc->image->buffer->info.w / 2;

	cairo_move_to(graph->cr,0, y  );

	if( dc->bind->dt->bar_type == BarType_Tick )
	{
		DiaTick * tick = (DiaTick*)node->ext;
		tick_info.depth = &tick->depth;
		tick_info.y = y;
		tick_info.ask_bid_cnt = tick->ask_bid_cnt;
		tick_info.ask_bid = tick->ask_bid;

		do_draw_tick(dc,ds,tree,graph,&tick_info);
		y = tick_info.y +(ds->font.id.Size  + 10 );
	}
	else
	{
		//序号
		//开盘时间，收盘时间，
		//开盘价，收盘价
		//最高价，最低价
		ds->tempstr.Sprintf("UUID [%u:%u]",node->data->_date,node->data->_seq);
		cairo_show_text(graph->cr, ds->tempstr.c_str() );
		y += (ds->font.tip.Size  + 8 );

		DiaKline * kdata = (DiaKline*) node->ext;

		cairo_move_to(graph->cr,0, y );
		ds->tempstr.Sprintf("开盘: %u-%02u-%02u %02d:%02d:%02d.%03d",
				kdata->open_item.date/10000,(kdata->open_item.date/100)%100,kdata->open_item.date%100,
				kdata->open_item.time /10000000,
				(kdata->open_item.time /100000) % 100,
				(kdata->open_item.time /1000) % 100,
				(kdata->open_item.time %1000)
		);
		cairo_show_text(graph->cr, ds->tempstr.c_str() );
		y += (ds->font.tip.Size  + 8 );

		cairo_move_to(graph->cr,0, y );
		ds->tempstr.Sprintf("收盘: %u-%02u-%02u %02d:%02d:%02d.%03d",
				kdata->close_item.date/10000,(kdata->close_item.date/100)%100,kdata->close_item.date%100,
				kdata->close_item.time /10000000,
				(kdata->close_item.time /100000) % 100,
				(kdata->close_item.time /1000) % 100,
				(kdata->close_item.time %1000)
		);
		cairo_show_text(graph->cr, ds->tempstr.c_str() );
		y += (ds->font.tip.Size  + 8 );

		cairo_move_to(graph->cr,0, y );
		ds->tempstr.Sprintf("开盘价: ");
		ds->tempstr.AppendPrice(kdata->open_item.price,dc->bind->ins->info->product->magnification,dc->bind->ins->info->product->rounded);
		cairo_show_text(graph->cr, ds->tempstr.c_str() );
	//	y += (ds->font.tip.Size  + 8 );

		cairo_move_to(graph->cr,x, y );
		ds->tempstr.Sprintf("收盘价: ");
		ds->tempstr.AppendPrice(kdata->close_item.price,dc->bind->ins->info->product->magnification,dc->bind->ins->info->product->rounded);
		cairo_show_text(graph->cr, ds->tempstr.c_str() );
		y += (ds->font.tip.Size  + 8 );

		cairo_move_to(graph->cr,0, y );
		ds->tempstr.Sprintf("最高价: ");
		ds->tempstr.AppendPrice(kdata->max_item.price,dc->bind->ins->info->product->magnification,dc->bind->ins->info->product->rounded);
		cairo_show_text(graph->cr, ds->tempstr.c_str() );
	//	y += (ds->font.tip.Size  + 8 );

		cairo_move_to(graph->cr,x, y );
		ds->tempstr.Sprintf("最低价: ");
		ds->tempstr.AppendPrice(kdata->min_item.price,dc->bind->ins->info->product->magnification,dc->bind->ins->info->product->rounded);
		cairo_show_text(graph->cr, ds->tempstr.c_str() );
		y += (ds->font.tip.Size  + 8 );
	}

	unsigned long ukey1;
	unsigned long ukey2;
	unsigned long ukey3;
	void * pos = 0;
	//tag信息
	DiaType * dt = (DiaType *)dc->bind->tags->Next(&ukey1,&ukey2,&ukey3, &pos);
	DiaDraw_Config * tag_conf_def = (DiaDraw_Config *) ds->config_list->Head(0);

	E15_TreeCodeInfo ti_info[2];
	E15_TreeItem * ti;
	DrawRGBA * color = 0;
	while( dt )
	{
		int rounded = dc->bind->ins->info->product->rounded;
		if( dt->rounded > rounded )
			rounded = dt->rounded;
		
		ti_info[0].code_len = strlen(dt->name);
		ti_info[0].ccode = dt->name;
		ti_info[1].code_len = sizeof(dt->param);
		ti_info[1].code = &dt->param;
		
		ti = ds->hash_map.PeekItemArrayKey(1,ti_info,2);

		DiaDraw_Config * tag_conf = ti ? (DiaDraw_Config *)ti->user_obj : 0;
		DiaItem * tag = node->PeekTag(dt->type_index);

		if( tag )
		{
			int cnt = dt->value_cnt;
			if( cnt < 1 )
				cnt = 1;
			if( cnt > DiaTagBase_ValueMax )
				cnt = DiaTagBase_ValueMax;
			else if( cnt < 1 )
				cnt = 1;
			
			const char * sub_name;
			for( int i=0; i< cnt; i++ )
			{
				if( tag_conf )
				{
					color = &tag_conf->values_info[i].color;// &ds->tag_color[dt->type_index % 20];
					sub_name = tag_conf->values_info[i].name.c_str();
				}
				else
				{
					color = &ds->tag_color[dt->type_index % 20];
					sub_name = 0;
				}
				cairo_set_source_rgba(graph->cr,color->red,color->green,color->blue,color->alpha);
				cairo_move_to(graph->cr,0, y );
				if( sub_name && sub_name[0] )
					ds->tempstr.Sprintf("%s: ",sub_name);
				else
					ds->tempstr.Sprintf("%s(%d): ",dt->name,dt->param,sub_name);
				ds->tempstr.AppendPrice(tag->tag->_value_arr[i],dc->bind->ins->info->product->magnification,rounded);
				cairo_show_text(graph->cr, ds->tempstr.c_str() );
				y += (ds->font.tip.Size  + 8 );
			}
		}

		if( pos == 0 )
			break;
		dt = (DiaType *)dc->bind->tags->Next(&ukey1,&ukey2,&ukey3, &pos);
	}
	//成交信息
	do
	{
		if( !node->trade )
			break;
		DiaTradeItem * ti = (DiaTradeItem * )node->trade->Head(0);
		if( !ti )
			break;

		//cairo_set_font_size(graph->cr, ds->font.tip.Size);
		while( ti )
		{
			if( ti->info.direct > 0 )
				color = &ds->dia.r;
			else
				color = &ds->dia.g;

			cairo_set_source_rgba(graph->cr,color->red,color->green,color->blue,color->alpha);
			cairo_move_to(graph->cr,0, y );

			cairo_show_text(graph->cr, ti->tips->c_str() );
			y += (ds->font.tip.Size  + 8 );

			ti = (DiaTradeItem * )ti->Next();
		}

	} while (0);

	//标记信息
	do
	{
		if( !node->mark )
			break;
		DiaMarkInfoItem * ti = (DiaMarkInfoItem * )node->mark->Head(0);
		if( !ti )
			break;
		
		while( ti )
		{
			do
			{
				if( !ti->info_text )
					break;
				if( ti->color == 0 )
				{
					cairo_set_source_rgba(graph->cr, 1 - ds->info.bg.red,1 - ds->info.bg.green,1 - ds->info.bg.blue,ds->info.bg.alpha);
				}
				else
				{
					DrawRGBA color;
					color.red = ((double)((ti->color >> 24) & 0xff)) / 255;
					color.green = ((double)((ti->color >> 16) & 0xff))/255;
					color.blue = ((double)((ti->color >> 8) & 0xff))/255;
					color.alpha = ((double)((ti->color ) & 0xff))/255;
					cairo_set_source_rgba(graph->cr,color.red,color.green,color.blue,color.alpha);
				}
				cairo_move_to(graph->cr,0, y );

				cairo_show_text(graph->cr, ti->info_text);
				y += (ds->font.tip.Size  + 8 );
			} while (0);

			ti = (DiaMarkInfoItem * )ti->Next();
		}
	} while (0);
	
	cairo_stroke(graph->cr);
}

int do_draw_volume(DiaDrawControl * dc,DrawShareData * ds)
{
	if( !dc->data )
		return 0;
	if( !((DiaEngine_Cairo*)dc->image->engine)->cr )
		return 0;		
	DiaItem * node = (DiaItem *)dc->data->At(dc->ddc->offset,0);
	if (!node)
		return 0;
	//获取最大值
	double pos_max = get_bar_curve_value(node,Bar_Curve_TypeV_Pos );
	double pos_min = pos_max - (pos_max / 1000);
	double value_max = get_bar_curve_value(node,Bar_Curve_TypeV );
	double value_min = value_max - (value_max / 1000);

	DiaItem * next = (DiaItem *)node->Next();
	int cnt = 0;
	while( next )
	{
		double v = get_bar_curve_value(next,Bar_Curve_TypeV );
		if( v > value_max )
			value_max = v;
		else if( v < value_min )
			value_min = v;

		v = get_bar_curve_value(next,Bar_Curve_TypeV_Pos );
		if( v > pos_max )
			pos_max = v;
		else if( v < pos_min )
			pos_min = v;
		cnt++;
		if( cnt > dc->ddc->max_items )
			break;
		next = (DiaItem *)next->Next();
	}

	dc->value_max = value_max;
	dc->value_min = value_min;
	draw_bar  (dc,ds,node, value_max,value_min,Bar_Curve_TypeV,ds->macd.bar_r,ds->macd.bar_g,0);
	draw_curve(dc,ds,node, pos_max,pos_min,Bar_Curve_TypeV_Pos,ds->macd.diff,0);
	return 1;
}

int do_draw_macd(DiaDrawControl * dc,DrawShareData * ds)
{
	//首先绘制参考线
	//绘制中线
	if( !((DiaEngine_Cairo*)dc->image->engine)->cr )
		return 0;
	int h = (dc->image->buffer->info.h + dc->title_h)>> 1;
	cairo_set_line_width(((DiaEngine_Cairo*)dc->image->engine)->cr, 0.3);
	cairo_set_source_rgba(((DiaEngine_Cairo*)dc->image->engine)->cr, 1-ds->dia.bg.red, 1-ds->dia.bg.green, 1-ds->dia.bg.blue, 0.5);
	cairo_move_to( ((DiaEngine_Cairo*)dc->image->engine)->cr, 0, h);
	cairo_line_to( ((DiaEngine_Cairo*)dc->image->engine)->cr, dc->image->buffer->info.width,h);
	cairo_stroke( ((DiaEngine_Cairo*)dc->image->engine)->cr);

	if( !dc->data )
		return 0;
	DiaItem * node = (DiaItem *)dc->data->At(dc->ddc->offset,0);
	if (!node)
		return 0;

	double diff = get_bar_curve_value(node,Bar_Curve_TypeMACD_Diff );
	double bar  = get_bar_curve_value(node,Bar_Curve_TypeMACD_Bar );



	if( diff < 0 )
		diff = -diff;
	if( bar < 0 )
		bar = -bar;
	double v;
	DiaItem * next = (DiaItem *)node->Next();
	int cnt = 0;
	while (next)
	{
		v = get_bar_curve_value(next,Bar_Curve_TypeMACD_Diff );
		if( v > diff )
			diff = v;
		else if( -v > diff )
			diff = -v;

		v = get_bar_curve_value(next,Bar_Curve_TypeMACD_Bar );
		if( v > bar )
			bar = v;
		else if( -v > bar )
			bar = -v;
		cnt++;
		if( cnt > dc->ddc->max_items )
			break;
		next = (DiaItem *)next->Next();
	}

	dc->value_max = diff;
	dc->value_min = bar;

	draw_bar(dc, ds,node,bar,0,Bar_Curve_TypeMACD_Bar,ds->macd.bar_r,ds->macd.bar_g,1);
	draw_curve(dc, ds,node,diff,0,Bar_Curve_TypeMACD_Diff,ds->macd.diff,1);
	draw_curve(dc, ds,node,diff,0,Bar_Curve_TypeMACD_Dea,ds->macd.dea,1);

	return 1;
}



