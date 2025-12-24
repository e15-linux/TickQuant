#ifndef __Draw_Handler_H
#define __Draw_Handler_H

#include "E15_dispatch.h"
#include "E15_pool.h"
#include "E15_zip.h"
#include "instrument_mgr.h"

#include "draw_config.h"
#include "draw_control.h"

#include "draw_font.h"

class DiaTypeMap;
class DiaImageHelper;
class DiaDataBindHelper ;
class DiaDrawDepth;

class DrawHandler : public E15_DispatchHandler
{
public:
	DrawHandler();
	virtual ~DrawHandler();

	void Init(DrawDiaCallback * cb,const char * ini);
public:
    virtual long OnMessage(E15_Msg * msg);

private:

	void do_InsMap(E15_Msg * msg);
	void do_ResetData(E15_Msg * msg);

	void do_Depth(E15_Msg * msg);
	void do_DepthZip(E15_Msg * msg);
	void do_DepthMinCache(E15_Msg * msg);

	void do_TradePoint(E15_Msg * msg);
	void do_Dia(E15_Msg * msg);
	void do_MarkInfo(E15_Msg * msg);
	void do_HistoryLoad(E15_Msg * msg);
	void do_ReFresh();
	void do_ShowHide(E15_Msg * msg);
	void do_ReSize(E15_Msg * msg);

	int  do_CreateDepth(E15_Msg * msg);
	int  do_SetDepthHeader(E15_Msg * msg);
	void do_SetDepthOffset(E15_Msg * msg);

	void do_DepthGroupOp(E15_Msg * msg);

	void do_DepthInsAdd(E15_Msg * msg);
	void do_DepthInsRemove(E15_Msg * msg);

	void do_SetDepthStatus(E15_Msg * msg);

	void do_CreateData(E15_Msg * msg);
	void do_BindIns(E15_Msg * msg);
	void do_BindData(E15_Msg * msg);

	void do_ImageCreate(E15_Msg * msg);
	void do_ImageDel(E15_Msg * msg);

	void do_SetImage(E15_Msg * msg);

	void do_DiaType(E15_Msg * msg);

	void do_BindControl(E15_Msg * msg);
	void do_SetImageType(E15_Msg * msg);

	void do_FontAdjust(E15_Msg * msg);
	void do_Zoom(E15_Msg * msg);
	void do_MouseMove(E15_Msg * msg);
	void do_MouseClick(E15_Msg * msg);
	void do_PageUp(E15_Msg * msg);
	void do_PageDown(E15_Msg * msg);


	void do_Left(E15_Msg * msg);
	void do_Right(E15_Msg * msg);
	void do_Up(E15_Msg * msg);
	void do_Down(E15_Msg * msg);
	
	void do_Home(E15_Msg * msg);
	void do_End(E15_Msg * msg);

	void do_Refresh(E15_Msg * msg);

private:

	E15_InstrumentCache * m_cache;
	E15_Pool * m_draw_objs;


	E15_Queue * show_objs; //当前需要显示的视图对象。
private:

	DrawShareData m_share;

	DiaImageHelper * image_by_id(const E15_Id * id);
	DiaDataBindHelper * control_by_id(const E15_Id * id);
	DiaDrawDepth * depth_by_id(const E15_Id * id);

private:

	DrawFontObj m_font;

	E15_StockDataUUID dominant_update;
	E15_StockDataUUID depth_update;	//行情的最新时间
	unsigned int update_dominat_timer;

	E15_Zip m_zip;
};

#endif
