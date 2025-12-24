#ifndef __Draw_Control_H
#define __Draw_Control_H

#include "dia_draw.h"
#include "draw_config.h"

struct DiaDataTextInfo
{
	E15_String info;	//焦点信息
	E15_String title;	//标题信息
	E15_String mouse_price;
};


struct DiaDrawControl;
//每种数据特有的配置
struct DiaDraw_Helper: public E15_QueueItem
{
	void (*draw_callback)(DiaDrawControl * dc,DrawShareData * ds);		//绘制主图
//	void (*draw_focus)(DiaDrawControl * dc,DrawShareData * ds);		//绘制鼠标所在位置的元素信息
};

struct DiaDataControl
{
	unsigned int item_begin; //起始元素的编号 YYYYMMDDHHMISS
	unsigned int item_end;   //结束
	unsigned int item_focus; //鼠标选中

	long offset;    //视图第一个元素在存储队列中位置
	long focus;     //选中的元素位置

	union
	{
		struct
		{
			short zoom_in; //放大倍数
			short zoom_out; //缩小倍数
		};
		int zoom;
	};

	int auto_scroller;  		  //当数据超出显示范围后是否自动卷动屏幕
	int max_items;				 //当前可显示的最大元素个数
	DiaDataTextInfo * text;
	DiaDraw_Helper * draw;
};




struct DiaMouseInfo
{
	int x;
	int y;
	unsigned long seq;
	short update;
	short is_in;
	int focus_x;
	long focus_item;
};

struct DiaDrawControl
{
	DiaDataBind * bind;
	E15_Queue * data;		//行情数据的存储对象
	E15_Queue * history;	//历史数据
	DiaDataControl * ddc;	//数据的控制部分

	DiaDraw_Helper * draw;		//当前数据绘制器
	//图像控制
	DiaImageBase * image;
	DiaMouseInfo * mouse;

	long long value_max;
	long long value_min;
	int 		item_width;
	long long draw_type;
	DiaType * dt_attach;
	int title_h;
};

struct DiaView
{
	int visible;
	union
	{
		struct
		{
			char hide; //隐藏整个Image
			char delay;
			char force;
			char header;
			char font;//字体改变
			char mouse;//鼠标移动
		};
		long flags;
	};

	DiaImageInfo info;
	unsigned int update;
	unsigned int update_dia;
};

class DiaDrawHelper : public E15_Object
{
public:
	const E15_Id * id;
	virtual void Init(DrawShareData * ds){};
	virtual int  GetType(){return -1;};
	virtual void ReDraw(DrawShareData * ds){};
	virtual void OnDominantChange(E15_QIF_Product *){};

	//以下函数，当返回非0时，表示图形需要更新重绘
	virtual int ReSize(DrawShareData * ds,int w,int h,int scale){return 0;};
	virtual int FontAdjust(DrawShareData * ds,int){return 0;};
	virtual int Zoom(DrawShareData * ds,int ){return 0;};
	virtual int MouseMove(DrawShareData * ds,int x,int y,unsigned long seq){return 0;};
	virtual int MouseClick(DrawShareData * ds,int x,int y,MousePressEvt_Button button,MousePressEvt_Type type){return 0;};
	virtual int PageUp(DrawShareData * ds,int){return 0;};
	virtual int PageDown(DrawShareData * ds,int ){return 0;};

	virtual int Left(DrawShareData * ds,int ctrl){return 0;};
	virtual int Right(DrawShareData * ds,int ctrl){return 0;};
	virtual int Up(DrawShareData * ds) {return 0;} ;
	virtual int Down(DrawShareData * ds){return 0;};
	virtual int CheckDraw(DrawShareData * ds){return 0;};
	virtual void ForceReDraw(DrawShareData * ds){};

	virtual int Home(DrawShareData * ds){return 0;};
	virtual int End(DrawShareData * ds){return 0;};

	DiaView * view;
	DiaImageBase * image;
	void * cbdata;
	DiaDrawHelper(){view = 0;image = 0;cbdata = 0;}
	virtual ~DiaDrawHelper(){}
};


struct DepthItemDrawInfo
{
	int x;
	int y;
	int width;
	int height;
	int align;
	DrawRGBA *bg;
	DrawRGBA *text;
	int font;
	int max_width; //需要的宽度
};

struct DepthDrawUpdate
{
	long offset;//起始位置,左右移动
	int m_index_width;
	int m_index_width2;
	int m_row_h;
	int first_ins; //第一个合约对应的位置
	int selected_ins;//选中的序号
	int ins_update;
};

int do_draw_dia(DiaDrawControl * control,DrawShareData * ds);
void do_draw_title(long long draw_type,DiaType * dt,DiaDrawControl * control,DrawShareData * ds,int & offset_x1,int &offset_x2);
void do_draw_focus(DiaDrawControl * control,DrawShareData * ds,E15_Tree * tree);

int do_draw_tag(DiaDrawControl * control,DrawShareData * ds,DiaType * dt);

void do_draw_clear_bg(DiaDrawEngine * graph,DrawShareData * ds,int x,int y,int widht,int height,DrawRGBA * color);
void do_draw_depth_icon(DiaDrawEngine * graph,DrawShareData * ds,int x,int y,int status ,int row_w,int row_h,int font_size);
void do_draw_depth_text(DiaDrawEngine * graph_helper,DrawShareData * ds,const char * data ,DepthItemDrawInfo * info,int offset);
int  do_text_width_calc(DiaDrawEngine * graph_helper,DrawShareData * ds,const char * data);
void do_draw_set_font(DrawShareData * ds,DiaDrawEngine * graph_helper,int Size);
void do_draw_set_color(DiaDrawEngine * graph_helper,DrawRGBA * color);

void do_draw_line(DiaDrawEngine * graph_helper,int x,int y,int x1,int y1);
void do_draw_rect(DiaDrawEngine * graph_helper,int x,int y,int w,int h);


void draw_callback_kline(DiaDrawControl * dc,DrawShareData * ds);		//绘制主图
void draw_callback_Tick(DiaDrawControl * dc,DrawShareData * ds);		//绘制tick
void kline_draw_focus_info(DiaDrawControl * dc,DrawShareData * ds);		//绘制鼠标所在位置的元素信息

int do_draw_volume(DiaDrawControl * control,DrawShareData * ds);
int do_draw_macd(DiaDrawControl * control,DrawShareData * ds);

enum Bar_Curve_Type
{
	Bar_Curve_TypeK = 0,	//bar

	Bar_Curve_TypeMACD_Bar,	//bar
	Bar_Curve_TypeMACD_Diff,
	Bar_Curve_TypeMACD_Dea,
	Bar_Curve_TypeTick,
	Bar_Curve_TypeV,	//成交量	//bar
	Bar_Curve_TypeV_Avg,//平均成交量(vol/tick) curve/bar
	Bar_Curve_TypeV_Pos,//持仓量	//curse
	Bar_Curve_TypeD_Pos,//持仓量增减	//bar
	Bar_Curve_TypeTag,
};

double get_bar_curve_value(DiaItem * node,Bar_Curve_Type type );
void draw_bar(DiaDrawControl * dc,DrawShareData * ds, DiaItem * node_k, double value_max,double value_min,Bar_Curve_Type type,DrawRGBA & r,DrawRGBA & g,int middle);
void draw_curve(DiaDrawControl * dc,DrawShareData * ds,DiaItem * node_k, double value_max,double value_min,Bar_Curve_Type type,DrawRGBA & color,int middle);


#endif
