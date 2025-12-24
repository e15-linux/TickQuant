#ifndef __Callback_Obj_H
#define __Callback_Obj_H

#include "E15_queue.h"
#include "E15_string.h"

#include "dia_base.h"
#include "E15_strategy_module.h"
#include "E15_quote_api.h"

#define UserMax_Cnt 128

class E15_DiaMapItem
{
public:
	E15_Queue * data;		//即时图表数据
	E15_Queue * old;		//延迟生成的图表数据(三角形，缠论的分型等等)
	int history_flag;
public:
	E15_DiaMapItem();
	virtual ~E15_DiaMapItem();

	void OnData(DiaType * dt,const DiaData * data,int mode,int history_flag);
	void OnTag(DiaType * dt,DiaType * tt,const DiaTag * tag,int mode,int history_flag);

	void OnData(DiaType * dt,unsigned long long uuid,E15_String * data,int mode,int history_flag);
	void OnTag(DiaType * dt,DiaType * tt,unsigned long long uuid,E15_String * data,int mode,int history_flag);

	void  Clear();

private:

	DiaItem * GetItem(DiaType * dt,unsigned long long uuid);
	DiaItem * PeekItem(DiaType * dt,unsigned long long uuid);
	DiaItem * cur;
};

class InstrumentUserInfo;

class E15_DiaCallback
{
public:
	InstrumentUserInfo * si;
	E15_DiaMapItem * strategy;  //策略回调
	E15_DiaMapItem * draw;		//绘图回调
	int history_flag;			//是否历史数据(策略根据此标记决定是否真正开仓)
public:
	E15_DiaCallback();
	virtual ~E15_DiaCallback();

	void  Clear();
};

class E15_StrategyCallback
{
public:
	E15_StrategyCallback(){si = 0;depth=0;};
	~E15_StrategyCallback(){};

public:
	InstrumentUserInfo * si;
	MarketDepthData2 * depth;
};

class StrategyCallbackInfo
{
public:
	E15_StrategyBundle	* bundle;
	E15_StrategyCallback * cb;

public:
	StrategyCallbackInfo();
	virtual ~StrategyCallbackInfo();
};

class InstrumentUserInfo
{
public:
	struct
	{
		E15_DiaBundle	* bundle;
		E15_DiaCallback cb;
	}dia;

	struct
	{
		E15_StrategyBundle * bundle;
		E15_StrategyCallback * cb;
	}strategy;

	long long price;
	E15_QIF_Instrument * dia_ins;
	unsigned long subcribe_ref;
	E15_Value m_vt;

	int is_in_treeview;
	unsigned int update_date;
public:
	InstrumentUserInfo();
	virtual ~InstrumentUserInfo();

};

void Delete_InstrumentUserInfo(void * );


class InstrumentInitEvt : public E15_Object
{
public:
	const E15_QIF_Instrument * trade_ins;
	const E15_QIF_DepthData * depth;
	E15_QIF_Instrument * ins;
public:
	InstrumentInitEvt();
	virtual ~InstrumentInitEvt();
};

class DepthEvt : public E15_Object
{
public:
	E15_QIF_Instrument * ins;
	E15_String * depth;
public:
	DepthEvt();
	virtual ~DepthEvt();
};


class E15_DrawImage_DoubleBuffer;
struct DiaWndCallbackData;
class DiaGroupMgr;
class E15_DrawImage;

struct DiaWidgetInfo
{
	E15_DrawImage * image;	//当前视图缓冲区
	void * frame;			//视图的父窗口
	void * draw;			//绘图区域
	void * event_box;
	struct
	{//当前视图信息
		int width;
		int height;
		int scale;
	}view;
	struct
	{
		int in;
		long x;
		long y;
		long focus_x;
		long focus_y;
		unsigned long seq;
		E15_String *info;
	}mouse;
};

struct DiaCallbackGroup
{
	E15_QIF_Instrument * ins ; //当前使用的合约
	DiaWidgetInfo *widget;
	DiaGroupMgr * owner;
	E15_Id data_id;	//绑定的数据id
	int zoom_in_out;		//放大缩小
	int index;				//该数据对应的显示视图编号

	E15_Id * mouse_view;	//鼠标当前所在的view
	DiaType * dt;			//当前数据类型
	DiaWndCallbackData		* main_view; //主图区域
	E15_Queue *				sub_view;//副图列表(可以有多个)//默认2个

};

struct DiaGroupInfo
{
	DiaCallbackGroup grp;//九宫格
	DiaWidgetInfo	 widget;
};

class DiaGroupMgr : public E15_QueueItem
{
public:
	DiaGroupMgr();
	~DiaGroupMgr();

	void ReInitDia(E15_QIF_Instrument * ins);

	void Init(int cnt);
public:
	DiaGroupInfo *GrpInfo;
	int grp_cnt;

	void * 			view; //组视图
	int 				focus_index;

	DiaWidgetInfo	info_widget;
	DiaWndCallbackData		* info_cbdata;

private:
	void doInit();
};

// DiaWidgetInfo	info_widget;
// DiaWndCallbackData		* info_cbdata;

class DiaWndCallbackData : public E15_QueueItem
{
public:
	E15_Id draw_id;
	E15_DrawImage * drawing;
	DiaWidgetInfo *widget;
	DiaCallbackGroup * dia; //视图信息

	int h_pos;//视图中的位置
	int height;//占用空间大小
	int dia_index;				//子图序号

public:
	DiaWndCallbackData();
	virtual ~DiaWndCallbackData();

};

DiaWndCallbackData *Create_DiaWndCallbackData(DiaCallbackGroup * dia);
void Delete_DiaWndCallbackData(DiaWndCallbackData*cbdata);

class MouseInfoCallbackData : public E15_Object
{
public:
	void * cbdata;
	E15_String price;
	E15_String focus;
	long x;
	long y;
};

class DiaImageBase;
class DepthDataBind;
class DiaDataBind;

class DiaDrawReturn : public E15_Object
{
public:
	void * cbdata;
	DiaImageBase * img;
	union
	{
		void * bind;
		DepthDataBind * depth_bind;
		DiaDataBind   * dia_bind;
	};
};


#endif
