#ifndef __Draw_Depth_H
#define __Draw_Depth_H

#include "E15_queue.h"
#include "E15_debug.h"
#include "dia_draw.h"
#include "draw_control.h"

#include "depth_header.h"
#include "draw_obj.h"

#include "ins_group.h"


class  DiaDrawDepth : public DiaDrawHelper
{
public:
	DiaDrawDepth();
	virtual ~DiaDrawDepth();

public:
	void SetDepthHeader(DrawShareData * ds,E15_Value * headers);

	void AddGroup(DrawShareData * ds,const char * group);
	void DelGroup(const char * group);
	void SelectGroup(const char * group);

	void AddIns(E15_InstrumentCache * cache,const char * group,const char * ins);
	void RemoveIns(E15_InstrumentCache * cache,const char * group,const char * ins);

	void OnDominantChange(E15_QIF_Product *);

	void AddProduct(E15_InstrumentCache * cache,const char * group,const char * product);
	void AddAllProduct(E15_InstrumentCache * cache,const char * group);
	void AddExchangeProduct(E15_InstrumentCache * cache,const char * group,const char * exchange);
	void AddArbitrage(E15_InstrumentCache * cache,const char * group);
	void RemoveProduct(E15_InstrumentCache * cache,const char * group,const char * id);
	void RemoveAll(E15_InstrumentCache * cache,const char * group);

	virtual void Init(DrawShareData * ds);

	virtual void Reset();
	virtual int GetType();

	virtual void ReDraw(DrawShareData * ds) ;

	virtual int ReSize(DrawShareData * ds,int w,int h,int scale);
	virtual int FontAdjust(DrawShareData * ds,int);

	virtual int MouseClick(DrawShareData * ds,int x,int y,MousePressEvt_Button button,MousePressEvt_Type type) ;
	virtual int PageUp(DrawShareData * ds,int) ;
	virtual int PageDown(DrawShareData * ds,int );

	virtual int Left(DrawShareData * ds,int ctrl) ;
	virtual int Right(DrawShareData * ds,int ctrl);
	virtual int Up(DrawShareData * ds) ;
	virtual int Down(DrawShareData * ds);
	virtual int CheckDraw(DrawShareData * ds);
	virtual void ForceReDraw(DrawShareData * ds);

public:
	DepthDrawGroup * group;//当前合约列表
	E15_Tree m_header;

	int m_rows_page;//可以绘制的最大行数
	int m_row_h;
private:
	E15_Queue * m_cols;
	DepthItemDrawInfo info;
	E15_String str;
	DepthDataBind bind;
	void do_redraw_header(DrawShareData * ds);
	void do_redraw_row(DrawShareData * ds,E15_DepthDrawItem * row,int force,int index,int seq);
	int prepare_row(DrawShareData * ds,E15_DepthDrawItem * row,int index,int force);
	void prepare_header(DrawShareData * ds,int redo = 0);
	void do_redraw_cols(DrawShareData * ds,DiaDepth_HeaderItem * cols,E15_DepthDrawItem * row,int force,int index);
	E15_Queue * ref_list;

	void RelinkRef();

	union
	{
		struct
		{
			char force;
			char clear_bg;
			char resize;
			char header;
			char font;
		};
		long update;
	}redraw_flag;


	void doSort(DiaDepth_HeaderItem * cols);

	DiaDepth_HeaderItem * header_ins_id;
	E15_Queue * m_group_list;
	DepthDrawGroup * FindGroup(const char * gn);
	void doChangeGroup(DepthDrawGroup *);
	void doDrawGroup(DrawShareData * ds);
	E15_Tree tree; //查找group

	int group_width;

	int font_adjust;

	int doDraw(DrawShareData * ds);

};




#endif
