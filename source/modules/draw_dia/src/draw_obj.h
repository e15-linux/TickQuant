#ifndef __Draw_Obj_H
#define __Draw_Obj_H

#include "E15_queue.h"
#include "draw_control.h"

class DiaImageHelper;
class DiaDataFactory;
class DiaGraph_Helper;



class InstrumentUserInfo : public E15_Object
{
public:
	InstrumentUserInfo();
	virtual ~InstrumentUserInfo();

	DiaDataFactory * dia_data;	//数据
	short tick_update;	//tick更新标志
	short dia_update;	//数据更新标志

	E15_Queue * depth_notify; 		//在该合约下的关联数据视图
	E15_Queue * dia_notify;
};

class DiaDataBindHelper;
class DiaDrawDepth;
class DiaDrawRef;

class DiaDrawObjContainer : public DiaDrawHelper
{
public:
	DiaDrawObjContainer();
	virtual ~DiaDrawObjContainer();
public:
	virtual int GetType();
	void SetType(int type);
	virtual void Reset();

	virtual void ReDraw(DrawShareData * ds);

	virtual int ReSize(DrawShareData * ds,int w,int h,int scale);
	virtual int FontAdjust(DrawShareData * ds,int);
	virtual int Zoom(DrawShareData * ds,int ) ;
	virtual int MouseMove(DrawShareData * ds,int x,int y,unsigned long seq) ;
	virtual int MouseClick(DrawShareData * ds,int x,int y,MousePressEvt_Button button,MousePressEvt_Type type);
	virtual int PageUp(DrawShareData * ds,int) ;
	virtual int PageDown(DrawShareData * ds,int );

	virtual int Left(DrawShareData * ds,int ctrl) ;
	virtual int Right(DrawShareData * ds,int ctrl);
	virtual int Up(DrawShareData * ds) ;
	virtual int Down(DrawShareData * ds);
	virtual int CheckDraw(DrawShareData * ds);
	virtual void ForceReDraw(DrawShareData * ds);

	virtual int Home(DrawShareData * ds);
	virtual int End(DrawShareData * ds);

public:
	union
	{
		DiaDrawHelper * draw;
		DiaDataBindHelper * data;
		DiaDrawDepth * depth;
		DiaImageHelper * dia;

	};
	int obj_type ;//depth,data,control
	E15_Id obj_id;

	DiaView m_view;

	DiaDrawRef * ref; //进入显示队列来确定当前是否绘制
	DiaDrawRef * data_ref; //与哪个数据对象关联
};



class E15_DepthDrawItem : public E15_QueueItem
{
public:
	E15_QIF_Instrument * ins;	//作为独立合约
	E15_QIF_Product * product;	//作为product加入
	E15_Queue * sub_items; //折叠模式
	short  expand;//0,折叠，1展开

	E15_DepthDrawItem * parent;
	E15_DepthDrawItem * master; //主力合约

	E15_StockDataUUID tick_uuid; //当前已绘制过的tick_id;
	DiaDrawRef * ref; //与合约关联，方便行情通知
public:
	E15_DepthDrawItem();
	virtual ~E15_DepthDrawItem();
};

class DiaDrawRef : public E15_QueueItem
{
public:
	DiaDrawHelper * draw;
	E15_DepthDrawItem * row;

	void SetRow(E15_DepthDrawItem *r)
	{
		if( row )
			row->ref =0;
		row = r;
		r->ref = this;
	}
public:
	DiaDrawRef()
	{
		draw = 0;
		row = 0;
	};
	virtual ~DiaDrawRef()
	{
		draw = 0;
		if( row )
			row->ref = 0;
		row = 0;
	}
};

class DiaDrawRef2 : public E15_QueueItem
{
public:
	DiaDrawRef * ref;

public:
	DiaDrawRef2(){ref = 0;};
	virtual ~DiaDrawRef2(){ delete ref;ref = 0;};
};

int do_update_depth_flag(DiaDrawRef * ref,void * param);
int do_update_dia_flag(DiaDrawRef * ref,void * param);

#endif
