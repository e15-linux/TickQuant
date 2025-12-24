#ifndef __Draw_Msg_H
#define __Draw_Msg_H

#include "E15_object.h"
#include "instrument_mgr.h"
#include "dia_draw.h"

class DrawMsgMapIns : public E15_Object
{
public:
	E15_QIF_Instrument * src;
	E15_QIF_Instrument * ret;
};


class DrawMsgTickEvt : public E15_Object
{
public:
	E15_QIF_Instrument * ins;
	E15_String tick;
	E15_String *zip_buf;
public:
	DrawMsgTickEvt()
	{
		zip_buf = 0;
	}
	virtual ~DrawMsgTickEvt()
	{
		delete zip_buf;
	}
};

class DrawMsgDiaGroupEvt : public E15_Object
{
public:
	E15_QIF_Instrument * ins;
	DiaItem * dia;
	int mode;
	int history_flag;
	void * loader;
	short bLast;
	virtual ~DrawMsgDiaGroupEvt(){delete dia;dia=0;}
};

class DrawMsgTradeEvt : public E15_Object
{
public:
	E15_QIF_Instrument * ins;
	DiaTradeItem * trade;

public:
	DrawMsgTradeEvt()
	{
		trade = 0;
	}
	~DrawMsgTradeEvt()
	{
		delete trade;
	}
};


class DrawMsgDiaEvt : public E15_Object
{
public:
	E15_QIF_Instrument * ins;
	DiaType * dt;
	DiaType * tt;
	E15_String dia;
	int mode;
	int history_flag;
};

class DrawMsgMarkInfoEvt : public E15_Object
{
public:
	E15_QIF_Instrument * ins;
	DiaMarkInfo info;
	E15_Value * json;
	DrawMsgMarkInfoEvt(){json = 0;}
	virtual ~DrawMsgMarkInfoEvt(){delete json;}
};

class DrawMsgCreateDepthEvt : public E15_Object
{
public:
	DiaImageBase * image;
	E15_Value * headers;
	void * cbdata;
};


class DrawMsgCreateDataControlEvt : public E15_Object
{
public:
	E15_QIF_Instrument * ins;
	DiaType * dt;
	void * cbdata;
};

class DrawMsgCreateImgEvt : public E15_Object
{
public:
	void * cbdata;
	E15_Id * id;
	DiaImageBase * image;
	const E15_Id * data_id;
	long type;
};

class DrawMsgMouseMoveEvt : public E15_Object
{
public:
	unsigned long seq;
	long x;
	long y;
};

class DrawMsgMouseClickEvt : public E15_Object
{
public:
	MousePressEvt_Button button;
	MousePressEvt_Type type;
	long x;
	long y;
};


enum DiaRawMessage
{
	DiaDrawMsg_Nothing = 0,

	DiaDrawMsg_InsMap,		//合约映射
	DiaDrawMsg_ResetData,	//旧数据清除（用于重新显示）

	DiaDrawMsg_Depth,		//行情驱动，用于绘制行情列表
	DiaDrawMsg_DepthZip,
	DiaDrawMsg_DepthMinCache,
	DiaDrawMsg_TradePoint,
	DiaDrawMsg_Dia,
	DiaDrawMsg_MarkInfo,
	DiaDrawMsg_HistoryLoad,

	DiaDrawMsg_TimerRefresh, //定时刷新
	DiaDrawMsg_ShowHide,	//显示or隐藏
	DiaDrawMsg_ReSize,		//更改画布大小

	DiaDrawMsg_CreateDepth,
	DiaDrawMsg_SetDepthHeader,
	DiaDrawMsg_SetDepthOffset,
	DiaDrawMsg_DepthGroup,
	DiaDrawMsg_DepthInsAdd,
	DiaDrawMsg_DepthInsRemove,
	DiaDrawMsg_SetDepthStatus,
	DiaDrawMsg_SetDepthInsPos,

	//视图
	DiaDrawMsg_CreateDataControl,	//创建视图
	DiaDrawMsg_BindIns,		//关联合约
	DiaDrawMsg_BindData,	//设置数据类型


	//Dia绘制
	DiaDrawMsg_ImageCreate,	//创建绘制器
	DiaDrawMsg_ImageDel,	//删除绘制器
	DiaDrawMsg_ImageReady,	//把用完的绘图还给系统

	DiaDrawMsg_SetImageType,	//设置类型

	DiaDrawMsg_BindControl,	//关联视图数据
	DiaDrawMsg_DiaType,		//关联图表指标类型

	DiaDrawMsg_FontAdjust,	//字体缩放
	DiaDrawMsg_Zoom,		//缩放

	DiaDrawMsg_MouseMove,	//鼠标移动
	DiaDrawMsg_MouseClick,	//鼠标按键

	DiaDrawMsg_PageUp,		//翻页
	DiaDrawMsg_PageDown,
	DiaDrawMsg_Left,		//光标焦点移动
	DiaDrawMsg_Right,
	DiaDrawMsg_Up,		//光标焦点移动
	DiaDrawMsg_Down,
	DiaDrawMsg_Refresh,
	DiaDrawMsg_Home,		//光标焦点移动
	DiaDrawMsg_End,	

};

#endif
