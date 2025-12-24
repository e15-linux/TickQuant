#include "E15_debug.h"
#include "draw_callback.h"
#include "callback_obj.h"
#include "gtk_draw.h"
#include "modules.h"
#include "ui.h"

void DrawCallbackHelper::OnMouseInfo(void * cbdata,const E15_String * price,const E15_String * focus,long x,long y)
{
	MouseInfoCallbackData *data = new MouseInfoCallbackData;
	data->cbdata = cbdata;
	data->price = *price;
//	data->focus = *focus;
	data->x = x;
	data->y = y;

	g_modules.ui_loop->Push(0,0,E15_UI_Message_MouseInfo,0,data,1);
}

DiaImageBase * DrawCallbackHelper::OnDrawOk(void * cbdata,const E15_Id * id,DiaImageBase * img,DepthDataBind * bind)//返回下一张可用的绘制对象
{
	DiaDrawReturn * evt = new DiaDrawReturn;
	evt->cbdata = cbdata;
	evt->img = img;
	evt->bind = bind;

	g_modules.ui_loop->Push(0,id,E15_UI_Message_DepthDrawOk,0,evt,1);
	return 0;
}

DiaImageBase * DrawCallbackHelper::OnDrawOk(void * cbdata,const E15_Id * id,DiaImageBase * img,DiaDataBind * bind) //返回下一张可用的绘制对象
{
	DiaDrawReturn * evt = new DiaDrawReturn;
	evt->cbdata = cbdata;
	evt->img = img;
	evt->bind = bind;
	g_modules.ui_loop->Push(0,id,E15_UI_Message_DiaDrawOk,0,evt,1);
	return 0;
}

void DrawCallbackHelper::LoadHistory(void * cbdata,const E15_Id * id,E15_QIF_Instrument * ins,DiaType * dt,unsigned long long uuid,int cnt,void * loader)//向前翻页不够了，需要加载更多历史数据
{

}

void DrawCallbackHelper::OnStop() //绘图模块退出
{

}

DrawCallbackHelper::DrawCallbackHelper()
{

}

DrawCallbackHelper::~DrawCallbackHelper()
{

}
