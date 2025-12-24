#include <string.h>

#include "E15_ini.h"
#include "E15_debug.h"
#include "E15_finder.h"
#include "E15_file.h"

#include "E15_string_array.h"

#include "draw_config.h"


void ReadColor(E15_Ini * ini, DrawRGBA * color, const char * key,unsigned int def)
{
	unsigned int c = def ;
	ini->Read(key,c);

	color->red = ((double)((c >> 24) & 0xff)) / 255;
	color->green = ((double)((c >> 16) & 0xff))/255;
	color->blue = ((double)((c >> 8) & 0xff))/255;
	color->alpha = ((double)((c ) & 0xff))/255;
}

void InitFonts(E15_Ini * ini,DrawFontConf * fc)
{
	unsigned int color = 0xff00ffff;
	unsigned int Size = 16;
	ini->SetSection("font");
	ini->Read("color",color);
	ini->Read("size",Size);

	fc->id.Size = Size;
	ini->SetSection("font.ID");
	ini->Read("size", fc->id.Size);
	ReadColor(ini, &fc->id.Color, "color", color);

	fc->price.Size = Size;
	ini->SetSection("font.price");
	ini->Read("size", fc->price.Size);
	ReadColor(ini, &fc->price.Color, "color", color);

	fc->tip.Size = Size;
	ini->SetSection("font.tip");
	ini->Read("size", fc->tip.Size);
	ReadColor(ini, &fc->tip.Color, "color", color);

	fc->open_buy.Size = Size;
	ini->SetSection("font.open_buy");
	ini->Read("size", fc->open_buy.Size);
	ReadColor(ini, &fc->open_buy.Color, "color", color);

	fc->open_sale.Size = Size;
	ini->SetSection("font.open_sale");
	ini->Read("size", fc->open_sale.Size);
	ReadColor(ini, &fc->open_sale.Color, "color", color);

	fc->close_buy.Size = Size;
	ini->SetSection("font.close_buy");
	ini->Read("size", fc->close_buy.Size);
	ReadColor(ini, &fc->close_buy.Color, "color", color);

	fc->close_sale.Size = Size;
	ini->SetSection("font.close_sale");
	ini->Read("size", fc->close_sale.Size);
	ReadColor(ini, &fc->close_sale.Color, "color", color);

	fc->depth.Size = Size;
	ini->SetSection("font.depth");
	ini->Read("size", fc->depth.Size);
	ReadColor(ini, &fc->close_sale.Color, "color", color);
}


void InitColor(E15_Ini * ini,DrawShareData * ds)
{
	ini->SetSection("color.dia");
	ReadColor(ini, &ds->dia.r, "r", 0xf00000ff);
	ReadColor(ini, &ds->dia.g, "g", 0x007800ff);
	ReadColor(ini, &ds->dia.w, "w", 0x000000ff);
	ReadColor(ini, &ds->dia.bg, "bg", 0xffffecff);

	ini->SetSection("color.macd");
	ReadColor(ini, &ds->macd.diff,  "diff",  0x9eb9d4ff);
	ReadColor(ini, &ds->macd.dea,   "dea",   0xff8000ff);
	ReadColor(ini, &ds->macd.bar_r, "bar_r", 0xf00000ff);
	ReadColor(ini, &ds->macd.bar_g, "bar_g", 0x007800ff);

	ini->SetSection("color.tag");

	int i;
	E15_String s;
	for( i=0; i< 20; i++)
	{
		s.Sprintf("%d",i+1);
		ReadColor(ini, &ds->tag_color[i], s.c_str() ,  0x000000ff);
	}

	ini->SetSection("color.depth");
	ReadColor(ini, &ds->depth.r, "r", 0xf00000ff);
	ReadColor(ini, &ds->depth.g, "g", 0x007800ff);
	ReadColor(ini, &ds->depth.w, "w", 0x000000ff);
	ReadColor(ini, &ds->depth.bg_no, "bg_no", 0xffffecff);
	ReadColor(ini, &ds->depth.bg_hi, "bg_hi", 0xffffecff);
	ReadColor(ini, &ds->depth.bg_child, "bg_child", 0xffffecff);

	ini->SetSection("color.info");
	ReadColor(ini, &ds->info.bg, "bg", 0xffffecff);
}


DiaDraw_Config::DiaDraw_Config()
{
	show_hide = 1;
	mode = 0;
	line = 1;
	diameter = 3;
	value = 0;

	color_fill.red = 0;
	color_fill.green = 0;
	color_fill.blue = 0;
	color_fill.alpha = 0;

	color_point.red = 1.0;
	color_point.green = 1.0;
	color_point.blue = 1.0;
	color_point.alpha = 1.0;

	color_line.red = 1.0;
	color_line.green = 1.0;
	color_line.blue = 1.0;
	color_line.alpha = 1.0;

	tag_view_attach = 0;

	range.enable = 0;
	range.top = 0;
	range.bottom = 0;
	range.ref_val = 0;
	range.ref_cnt = 0;

	for( int i=0; i< 10; i++ )
	{
		values_info[i].line = 0;
		values_info[i].dash = 0;
		values_info[i].color.red = 0;
		values_info[i].color.green = 0;
		values_info[i].color.blue = 0;
		values_info[i].color.alpha = 0;
	}

}

DiaDraw_Config::~DiaDraw_Config()
{

}

DiaDraw_Config & DiaDraw_Config::operator =(
		const DiaDraw_Config & conf)
{
	if (this == &conf)
		return *this;

	show_hide = conf.show_hide;
	mode = conf.mode;
	line = conf.line;
	diameter = conf.diameter;

	color_fill = conf.color_fill;
	color_point = conf.color_point;
	color_line = conf.color_line;
	value = conf.value;

	for( int i=0; i< 10; i++ )
	{
		values_info[i].line = conf.values_info[i].line;
		values_info[i].dash = conf.values_info[i].dash;
		values_info[i].color = conf.values_info[i].color;
		values_info[i].name = conf.values_info[i].name;
	}

	return *this;
}

////////////////////////////////////////////

int ReadCnfColor(E15_Ini * ini, const char * key, DrawRGBA * color)
{
	unsigned int c = 0;
	if (!ini->Read(key, c))
		return 0;

	color->red = (float) ((c >> 24) & 0xff) / 0xff;
	color->green = (float) ((c >> 16) & 0xff) / 0xff;
	color->blue = (float) ((c >> 8) & 0xff) / 0xff;
	color->alpha = (float) ((c) & 0xff) / 0xff;

	return 1;
}

void LoadDrawConfig(E15_Ini * ini, DiaDraw_Config * info)
{
	ini->Read("show", info->show_hide);
	ini->Read("mode", info->mode);
	ini->Read("value",info->value);
	info->line = 0;

	ini->Read("diameter", info->diameter);

	int i;
	int ret = 0;
	int c = ini->GetChildSectionCount("vals");
	do
	{
		if( c < 1  )
		{
			info->values_info[0].line_width = 0;
			ret = ini->Read("line", info->values_info[0].line_width);
			if (ret && info->values_info[0].line_width > 0 )
				info->line = 1;

			ini->Read("dash", info->values_info[0].dash);
			if (ReadCnfColor(ini, "color", &info->values_info[0].color))
			{
				info->color_point = info->values_info[0].color;
				info->color_line = info->values_info[0].color;
			}
			break;
		}
		if( c > 10 )
			c = 10;
	
		
		for( i=0; i< c; i++ )
		{
			ini->ToChildSection("vals",i);
			ret = ini->Read("line", info->values_info[i].line);
			do
			{
				if( !ret )
					break;
				if( i > 0 )
					break;
				if( info->values_info[0].line_width > 0 )
					info->line = 1;
			} while (0);

			ini->Read("dash", info->values_info[i].dash);
			ReadCnfColor(ini, "color", &info->values_info[i].color);
			info->values_info[i].name = ini->ReadString("name","");
			ini->ToParentSection();
		}
	} while (0);

	if( c < 1 )
		c = 1;
	for( i=c; i< 10; i++ )
	{
		info->values_info[i] = info->values_info[0];
	}
	ReadCnfColor(ini, "color_point", &info->color_point);
	ReadCnfColor(ini, "color_line", &info->color_line);
	ReadCnfColor(ini, "color_fill", &info->color_fill);
	
}

void InitDefaultDrawConfig(E15_Ini * ini,E15_Queue * q,E15_Tree * tree,int hash_index)
{
	DiaDraw_Config * info = new DiaDraw_Config;
	q->PutTail(info);

	E15_TreeCodeInfo ti_info[2];
	long type = 0;
	const char * name = "::default";
	ti_info[0].code_len = strlen(name);
	ti_info[0].ccode = name;
	ti_info[1].code_len = sizeof(long);
	ti_info[1].code = &type;

	tree->GetItemArrayKey(hash_index,ti_info,2)->user_obj = info;

	ini->SetSection("draw_config");
	LoadDrawConfig(ini, info);
}

void InitDrawConfig(E15_Queue * q,E15_Tree * tree,int hash_index)
{
	E15_Finder flist;
	E15_File * draw_file;

	E15_Ini ini_file;
	flist.Find("../ini/draw/*.ini");
	draw_file = flist.First();

	E15_Ini * ini = &ini_file;
	int i;
	const char * name;
	long type = 0;
	DiaDraw_Config * conf;

    long long range_max = 100;
    long long range_min = 0;
    E15_StringArray range_ref ;
    int range_ref_cnt = 0;
    int range_enable = 0;

	DiaDraw_Config * def = (DiaDraw_Config*) q->Head(0);

	E15_TreeItem * ti = 0;
	E15_TreeCodeInfo ti_info[2];
	while (draw_file)
	{
		if (draw_file->IsDir())
		{
			draw_file = flist.Next();
			continue;
		}

		range_enable = 0;
		range_ref_cnt = 0;
		range_ref.Reset();
		ini->Read(draw_file->FullName());
		if (!ini->SetSection("draw_config"))
		{
			draw_file = flist.Next();
			continue;
		}

		const char * view = ini->ReadString("view","main");
		int tag_view_attach = 0;
		if( strcmp(view,"main") != 0 )
		{
			tag_view_attach = 1;
		}

		do
		{
			if( !ini->SetSection("draw_config.range") )
				break;
			ini->Read("max",range_max);
			ini->Read("min",range_min);
			if( range_max <= range_min )
				break;

			range_enable = 1;
			const char * ref = ini->ReadString("ref",0);
			if( !ref )
				break;
			range_ref.Split(ref, ',',1);
			range_ref_cnt = range_ref.Size();
		}while(0);

		ini->SetSection("draw_config");
		int c = ini->GetChildSectionCount("item");

		for (i = 0; i < c; i++)
		{
			ini->ToChildSection("item", i);

			do
			{
				name = ini->ReadString("name", 0);
				if (!name)
					break;

				if (!ini->Read("type", type))
					break;

				ti_info[0].code_len = strlen(name);
				ti_info[0].ccode = name;
				ti_info[1].code_len = sizeof(type);
				ti_info[1].code = &type;


				ti = tree->GetItemArrayKey(hash_index,ti_info,2);
				if( ti->user_obj )
					break;

				conf = new DiaDraw_Config;
				ti->user_obj = conf;

				q->PutTail(conf);

				*conf = *def;
				conf->tag_view_attach = tag_view_attach;
				LoadDrawConfig(ini, conf);
				E15_Debug::Printf(0,"draw config %s={type:%d,mode:%d}\n",name,type,conf->mode);

				if( !range_enable )
					break;
				conf->range.enable = 1;
				conf->range.top = range_max;
				conf->range.bottom = range_min;
				conf->range.ref_cnt = range_ref_cnt;

				if( range_ref_cnt < 1 )
					break;
				for( int i=0; i< range_ref_cnt; i++ )
				{
					long long ref_v = range_ref.At(i)->ToInt();
					conf->range.ref.Memcat((char *)&ref_v, sizeof(long long) );
				}

				conf->range.ref_val = (long long *)conf->range.ref.c_str();

				
			} while (0);

			ini->ToParentSection();
		}

		draw_file = flist.Next();
	}
}

void * Find_Draw_Helper(DrawShareData * share,const char * cls_name)
{
	E15_TreeItem * ti = share->hash_map.PeekItem(0,cls_name);
	if( !ti )
		return 0;
	return ti->user_obj;
}
