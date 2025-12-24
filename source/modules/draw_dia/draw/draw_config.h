#ifndef __draw_config_H
#define __draw_config_H

#include "E15_queue.h"
#include "E15_string.h"
#include "E15_map.h"
#include "E15_tree.h"

struct DrawRGBA
{
	double red;
	double green;
	double blue;
	double alpha;
};

struct FontConf
{
    const char * Name;
    int         Size;
    DrawRGBA     Color;
};

struct DrawFontConf
{
    FontConf  id; //合约ID的字体
    FontConf  price; //价格
    FontConf  tip;  //动态提示

    FontConf  open_buy;//开仓买入提示
    FontConf  open_sale;//开仓卖出提示

    FontConf  close_buy;//平仓买入提示
    FontConf  close_sale;//开仓卖出提示
    FontConf  depth;
};

typedef struct ItemBaseInfo_Config
{
	short dash;
	union 
	{
		float line;
		float  line_width;
	};
	DrawRGBA color;
	E15_String name;
}ItemBaseInfo_Config;

class DiaDraw_Config : public E15_QueueItem
{
public:
	DiaDraw_Config();
	virtual ~DiaDraw_Config();

	short	show_hide;
	short	mode;
	short	line;
	short	value;

	short  diameter;

	short   tag_view_attach;
	DrawRGBA color_fill;
	DrawRGBA color_point;
	DrawRGBA color_line;

	ItemBaseInfo_Config values_info[10];//最大10个数值

	DiaDraw_Config & operator = (const DiaDraw_Config & data);

	struct
	{
		short enable;
		long long top;
		long long bottom;
		E15_String ref;
		long long *ref_val;
		int ref_cnt;
	}range;

};

class DrawDiaCallback;

struct DrawShareData
{
	DrawDiaCallback * callback;

	E15_Queue * config_list;
	void * font_face;
	DrawFontConf font;
	struct
	{
		DrawRGBA r;//红盘
		DrawRGBA g;//绿盘
		DrawRGBA w;//白盘
		DrawRGBA bg;//背景色
	}dia;//主图颜色

	DrawRGBA	tag_color[20] ;// 一共配置20个颜色方案，按顺序分配即可
	struct
	{
		DrawRGBA dea;//
		DrawRGBA diff;//
		DrawRGBA bar_r;//
		DrawRGBA bar_g;//
	}macd;//MACD颜色方案
	struct
	{
		DrawRGBA r;//红盘
		DrawRGBA g;//绿盘
		DrawRGBA w;//白盘
		DrawRGBA bg_no;//普通背景色
		DrawRGBA bg_hi;//高亮选中背景色
		DrawRGBA bg_child;
	}depth;
	struct
	{
		DrawRGBA bg;//背景色
	}info;

	int 		item_width; //界面元素占用屏幕像素的宽度(原始)
	int 		item_space; //界面元素间距离

	E15_String  tempstr;

	int     show_trade_price;

	E15_Queue * draw_helper_list;

	E15_Tree  hash_map;

	E15_Tree * tick_headers;
};

class E15_Ini;

void InitFonts(E15_Ini * ini,DrawFontConf * fc);
void InitColor(E15_Ini * ini,DrawShareData * ds);
void InitDefaultDrawConfig(E15_Ini * ini,E15_Queue * q,E15_Tree * tree,int type);
void InitDrawConfig(E15_Queue * q,E15_Tree * tree,int type);

void * Find_Draw_Helper(DrawShareData * share,const char * cls_name);
void * Find_MarkInfo_DrawFunc(DrawShareData * share,const char * type);


#endif
